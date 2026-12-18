// Fill out your copyright notice in the Description page of Project Settings.


#include "RealProjectile.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/LineBatchComponent.h"
#include "../Math/Utils.h"
#include "../Math/RealSolver.h"
#include "../Scenery/RealTargetInterface.h"
#include "Damageable.h"

bool ARealProjectile::bDrawLine = false;

namespace
{
	bool IsInsideActorBox(const AActor* Actor, const FVector& WorldLocation)
	{
		if (!Actor)
			return false;
		
		const FBox LocalBox = Actor->CalculateComponentsBoundingBoxInLocalSpace();
		return LocalBox.IsInside(Actor->GetActorTransform().InverseTransformPosition(WorldLocation));
	}
}

ARealProjectile::ARealProjectile()
{
	CsvData = TEXT("Speed;Vel.X;Vel.Y;Vel.Z\n");
	
	if (ProjectileMovement)
		ProjectileMovement->ProjectileGravityScale = 1.f;
}

void ARealProjectile::BeginPlay()
{
	Super::BeginPlay();
	
	Length = EffectiveLength;
	SetCollisionRadius(Caliber * 0.5 * 1e2); // m -> cm
	
	LastPosition = GetActorLocation();
}

void ARealProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	UpdateProjectile(DeltaTime);
	ResolveOverlaps();
	DrawPath();
}

void ARealProjectile::OnOverlapBegin(UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	const int32 OtherBodyIndex,
	const bool bFromSweep,
	const FHitResult& OverlapResult)
{
	if (const auto RealTarget = Cast<IRealTargetInterface>(OtherActor))
	{
		OverlapResults.Emplace(RealTarget, OverlapResult);
		return;
	}
	
	if (Cast<IDamageable>(OtherActor))
	{
		FHitResult Hit = OverlapResult;
		if (!bFromSweep)
			Hit.ImpactPoint = GetActorLocation();
		
		DamageableOverlaps.Emplace(OtherActor, Hit);
	}
}

void ARealProjectile::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	const FString Directory = FPaths::ProjectSavedDir() / TEXT("Telemetry");
	const FString FilePath = Directory / FString::Printf(TEXT("%s.csv"), *GetName());
	FFileHelper::SaveStringToFile(CsvData, *FilePath);
}

void ARealProjectile::UpdateProjectile(float DeltaTime)
{
	if (!Material || !ProjectileMovement)
		return;
	
	const double Mass = GetMass();
	if (Mass <= 0.0)
		return;
	
	ProjectileMovement->Velocity += Math::CalcDragAccelerationCm(GetProjVelocity(), AerodynamicCoefficient, GetCrossArea(), Mass) * DeltaTime;
	
	CsvData += FString::Printf(TEXT("%.2f;%.2f;%.2f;%.2f\n"),
		ProjectileMovement->Velocity.Size(),
		ProjectileMovement->Velocity.X,
		ProjectileMovement->Velocity.Y,
		ProjectileMovement->Velocity.Z
	);
}

void ARealProjectile::ResolveOverlaps()
{
	if (InsideTarget.IsValid() && !IsInsideActorBox(InsideTarget.Get(), GetActorLocation()))
		InsideTarget.Reset();
	
	if (OverlapResults.IsEmpty() && DamageableOverlaps.IsEmpty())
		return;
	
	if (!ProjectileMovement || !Material)
	{
		OverlapResults.Empty();
		DamageableOverlaps.Empty();
		return;
	}
	
	const FVector ProjLocation = GetActorLocation();
	FVector Velocity = ProjectileMovement->Velocity;
	const FVector ProjDir = Velocity.GetSafeNormal();
	const auto DistanceAlongPath = [&](const FHitResult& Hit)
	{
		return FVector::DotProduct(Hit.ImpactPoint - ProjLocation, ProjDir);
	};
	
	struct FPathHit
	{
		double Distance;
		int32 TargetIndex;
		int32 DamageableIndex;
	};
	
	TArray<FPathHit> PathHits;
	for (int32 i = 0; i < OverlapResults.Num(); ++i)
	{
		if (OverlapResults[i].Key.IsValid())
			PathHits.Add({ DistanceAlongPath(OverlapResults[i].Value), i, INDEX_NONE });
	}
	for (int32 i = 0; i < DamageableOverlaps.Num(); ++i)
	{
		if (DamageableOverlaps[i].Key.IsValid())
			PathHits.Add({ DistanceAlongPath(DamageableOverlaps[i].Value), INDEX_NONE, i });
	}
	PathHits.StableSort([](const FPathHit& A, const FPathHit& B)
	{
		return A.Distance < B.Distance;
	});
	
	double KineticEnergy = Math::CalcKinEnergyFromVelocityCm(GetMass(), Velocity);
	AActor* LastTargetActor = nullptr;
	TSet<const AActor*> EnteredTargets;
	bool bStopped = false;
	bool bRicochet = false;
	FVector NewLocation = ProjLocation;
	
	int32 HitIndex = 0;
	while (HitIndex < PathHits.Num())
	{
		const FPathHit& PathHit = PathHits[HitIndex];
		
		if (PathHit.DamageableIndex != INDEX_NONE)
		{
			const TWeakObjectPtr<AActor> Actor = DamageableOverlaps[PathHit.DamageableIndex].Key;
			const FName BoneName = DamageableOverlaps[PathHit.DamageableIndex].Value.BoneName;
			if (Actor.IsValid() && !DamagedActors.Contains(Actor) && DamageActor(Actor.Get(), BoneName))
				DamagedActors.Add(Actor);
			
			++HitIndex;
			continue;
		}
		
		const TWeakInterfacePtr<IRealTargetInterface> Target = OverlapResults[PathHit.TargetIndex].Key;
		const UObject* TargetObject = Target.GetObject();
		
		TArray<TPair<TWeakInterfacePtr<IRealTargetInterface>, FHitResult>> TargetCells;
		while (HitIndex < PathHits.Num()
			&& PathHits[HitIndex].TargetIndex != INDEX_NONE
			&& OverlapResults[PathHits[HitIndex].TargetIndex].Key.GetObject() == TargetObject)
		{
			TargetCells.Add(OverlapResults[PathHits[HitIndex].TargetIndex]);
			++HitIndex;
		}
		
		if (!Target.IsValid())
			continue;
		
		AActor* TargetActor = Cast<AActor>(Target.GetObject());
		LastTargetActor = TargetActor;
		
		bool bAlreadyEntered = false;
		EnteredTargets.Add(TargetActor, &bAlreadyEntered);
		
		const FHitResult& EntryHit = TargetCells[0].Value;
		if (!bAlreadyEntered && TargetActor != InsideTarget.Get() && IsRicochet(Target.Get(), EntryHit.ImpactNormal, Velocity))
		{
			const FVector ImpactNormal = EntryHit.ImpactNormal.GetSafeNormal();
			Velocity = FRealSolver::CalcRicochetVelocity(Velocity, ImpactNormal, Material->YieldStrength, Material->Density, Material->YoungModulus);
			NewLocation = EntryHit.Location + Math::InstanceSize * 1e2 * ImpactNormal;
			bRicochet = true;
			break;
		}
		
		FProjectileArgs ProjArgs
		{
			.Length = Length,
			.Radius = 0.5 * Caliber,
			.KineticEnergy = KineticEnergy,
			.Density = Material->Density,
			.YieldStrength = Material->YieldStrength,
			.Speed = Velocity.Length() * 1e-2,
			.Location = ProjLocation,
			.Direction = ProjDir
		};
		const auto [NewKineticEnergy, NewLength, StopLocation] = FRealSolver::Solve(ProjArgs, TargetCells);
		Length = NewLength;
		KineticEnergy = NewKineticEnergy;
		
		if (KineticEnergy < UE_DOUBLE_KINDA_SMALL_NUMBER || Length < UE_DOUBLE_KINDA_SMALL_NUMBER)
		{
			NewLocation = StopLocation;
			bStopped = true;
			break;
		}
		
		Velocity = ProjDir * Math::CalcSpeedFromKinEnergy(GetMass(), KineticEnergy) * 1e2;
	}
	
	OverlapResults.Empty();
	DamageableOverlaps.Empty();
	
	if (bStopped)
	{
		ProjectileMovement->Velocity = FVector::ZeroVector;
		SetActorLocation(NewLocation);
		Destroy();
		return;
	}
	
	ProjectileMovement->Velocity = Velocity;
	
	if (bRicochet)
	{
		SetActorLocation(NewLocation);
		InsideTarget.Reset();
		return;
	}
	
	if (IsInsideActorBox(LastTargetActor, ProjLocation))
		InsideTarget = LastTargetActor;
	
	if (Velocity.SquaredLength() <= UE_DOUBLE_KINDA_SMALL_NUMBER)
		Destroy();
}

bool ARealProjectile::IsRicochet(IRealTargetInterface* Target, const FVector& ImpactNormal, const FVector& Velocity) const
{
	if (!Target || !Material)
		return false;
	
	const double SpeedSqM2 = Velocity.SquaredLength() * 1e-4;
	const double SpeedMs = FMath::Sqrt(SpeedSqM2);
	
	double Resistance = Target->GetRigidResistance();
	double PenetrationSpeed = 0.0;
	
	if (!FRealSolver::IsRigid(Material->YieldStrength, SpeedMs, Target))
	{
		Resistance = Target->GetDeformableResistance();
		PenetrationSpeed = FRealSolver::CalcPenetrationSpeed(SpeedMs, Material->Density, Material->YieldStrength, Target->GetDensity(), Resistance);
	}
	
	return FRealSolver::IsRicochetPossible(ImpactNormal, Velocity.GetSafeNormal(), Material->Density, SpeedSqM2, Resistance, PenetrationSpeed);
}

void ARealProjectile::DrawPath()
{
	if (!bDrawLine)
		return;
	
	const FVector CurrentPosition = GetActorLocation();
	const UWorld* World = GetWorld();
	if (ULineBatchComponent* LineBatcher = World ? World->PersistentLineBatcher.Get() : nullptr)
	{
		LineBatcher->DrawSphere(CurrentPosition, 1.f, 4, FLinearColor::Red, 20.f, SDPG_World, 1.f);
		LineBatcher->DrawLine(LastPosition, CurrentPosition, FLinearColor::Green, SDPG_World, 0.5f, 20.f);
	}
	LastPosition = CurrentPosition;
}

double ARealProjectile::GetMass() const
{
	if (!Material)
		return 0.0;
	
	return Length * GetCrossArea() * Material->Density;
}

double ARealProjectile::GetCrossArea() const
{
	return DOUBLE_PI * FMath::Square(0.5 * Caliber);
}

const URealMaterialDataAsset* ARealProjectile::GetMaterial() const
{
	return Material;
}

const FVector ARealProjectile::GetProjVelocity() const
{
	return ProjectileMovement->Velocity;
}

void ARealProjectile::SetVelocity(const FVector& NewVelocity) const
{
	ProjectileMovement->Velocity = NewVelocity;
}

double ARealProjectile::GetLength() const
{
	return Length;
}

FVector ARealProjectile::GetLocation() const
{
	return GetActorLocation();
}

void ARealProjectile::SetProjectileProperties(const double NewEffectiveLength, const double NewCaliber, const double NewAerodynamicCoefficient)
{
	EffectiveLength = NewEffectiveLength;
	Caliber = NewCaliber;
	AerodynamicCoefficient = NewAerodynamicCoefficient;
}

void ARealProjectile::SetMaterial(URealMaterialDataAsset* NewMaterial)
{
	Material = NewMaterial;
}
