// Fill out your copyright notice in the Description page of Project Settings.


#include "RealProjectile.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "../Math/Utils.h"
#include "../Math/RealSolver.h"
#include "../Scenery/RealTargetInterface.h"
#include "Damageable.h"

bool ARealProjectile::bDrawLine = false;

ARealProjectile::ARealProjectile()
{
	CsvData = TEXT("Speed;Vel.X;Vel.Y;Vel.Z\n");
	
	if (ProjectileMovement)
		ProjectileMovement->ProjectileGravityScale = 1.f;
}

void ARealProjectile::BeginPlay()
{
	Super::BeginPlay();
	
	if (Profile)
	{
		Length = Profile->EffectiveLength;
		SetCollisionRadius(Profile->Caliber * 0.5 * 1e2); // m -> cm
	}
	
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
	if (!Profile || !Material || !ProjectileMovement)
		return;
	
	const double Mass = GetMass();
	if (Mass <= 0.0)
		return;
	
	ProjectileMovement->Velocity += Math::CalcDragAccelerationCm(GetProjVelocity(), Profile->AerodynamicCoefficient, Profile->CrossArea, Mass) * DeltaTime;
	
	CsvData += FString::Printf(TEXT("%.2f;%.2f;%.2f;%.2f\n"),
		ProjectileMovement->Velocity.Size(),
		ProjectileMovement->Velocity.X,
		ProjectileMovement->Velocity.Y,
		ProjectileMovement->Velocity.Z
	);
}

void ARealProjectile::ResolveOverlaps()
{
	if ((OverlapResults.IsEmpty() && DamageableOverlaps.IsEmpty()) || !ProjectileMovement)
		return;
	
	const FVector ProjLocation = GetActorLocation();
	const FVector ProjDir = ProjectileMovement->Velocity.GetSafeNormal();
	const auto DistanceAlongPath = [&](const FHitResult& Hit)
	{
		return FVector::DotProduct(Hit.ImpactPoint - ProjLocation, ProjDir);
	};
	
	double ClosestTargetDistance = TNumericLimits<double>::Max();
	for (const auto& [Target, Hit] : OverlapResults)
	{
		if (Target.IsValid())
			ClosestTargetDistance = FMath::Min(ClosestTargetDistance, DistanceAlongPath(Hit));
	}
	
	TMap<AActor*, TPair<double, FName>> HitsBeforeTarget;
	for (const auto& [Actor, Hit] : DamageableOverlaps)
	{
		if (!Actor.IsValid() || DamagedActors.Contains(Actor))
			continue;
		
		const double Distance = DistanceAlongPath(Hit);
		if (Distance >= ClosestTargetDistance)
			continue;
		
		const TPair<double, FName>* Existing = HitsBeforeTarget.Find(Actor.Get());
		if (!Existing || Distance < Existing->Key)
			HitsBeforeTarget.Add(Actor.Get(), { Distance, Hit.BoneName });
	}
	
	DamageableOverlaps.Empty();
	
	for (const auto& [Actor, DistanceAndBone] : HitsBeforeTarget)
	{
		if (DamageActor(Actor, DistanceAndBone.Value))
			DamagedActors.Add(Actor);
	}
	
	UpdatePenetrationPotential();
}

void ARealProjectile::UpdatePenetrationPotential()
{
	if (OverlapResults.IsEmpty() || !ProjectileMovement || !Profile || !Material)
		return;
	
	const FVector ProjLocation = GetActorLocation();
	const FVector Velocity = ProjectileMovement->Velocity;
	const FVector ProjDir = Velocity.GetSafeNormal();
	
	auto ClosestPair = OverlapResults[0];
	double MinDistance = FVector::DotProduct(ClosestPair.Value.ImpactPoint - ProjLocation, ProjDir);
	for (const auto& Pair : OverlapResults)
	{
		const double Distance = FVector::DotProduct(Pair.Value.ImpactPoint - ProjLocation, ProjDir);
		if (Distance >= MinDistance)
			continue;
		
		MinDistance = Distance;
		ClosestPair = Pair;
	}
	
	if (!ClosestPair.Key.IsValid())
	{
		OverlapResults.Empty();
		return;
	}

	const double SpeedSqM2 = Velocity.SquaredLength() * 1e-4;
	const bool bIsRigid = FRealSolver::IsRigid(Material->YieldStrength, FMath::Sqrt(SpeedSqM2), ClosestPair.Key.Get());

	double RicochetResistance = ClosestPair.Key->GetRigidResistance();
	double PenetrationSpeed = 0.0;

	if (!bIsRigid)
	{
		RicochetResistance = ClosestPair.Key->GetDeformableResistance();
		PenetrationSpeed = FRealSolver::CalcPenetrationSpeed(
			FMath::Sqrt(SpeedSqM2),
			Material->Density,
			Material->YieldStrength,
			ClosestPair.Key->GetDensity(),
			RicochetResistance
		);
	}

	if (FRealSolver::IsRicochetPossible(ClosestPair.Value.ImpactNormal, ProjDir, Material->Density, SpeedSqM2, RicochetResistance, PenetrationSpeed))
	{
		const FVector ImpactNormal = ClosestPair.Value.ImpactNormal.GetSafeNormal();
		ProjectileMovement->Velocity = FRealSolver::CalcRicochetVelocity(Velocity, ImpactNormal, Material->YieldStrength, Material->Density, Material->YoungModulus);

		SetActorLocation(ClosestPair.Value.Location + Math::InstanceSize * 1e2 * ImpactNormal);
	}
	else
	{
		OverlapResults.Sort([&](const auto& A, const auto& B)
		{
			const double DistA = FVector::DotProduct(A.Value.ImpactPoint - ProjLocation, ProjDir);
			const double DistB = FVector::DotProduct(B.Value.ImpactPoint - ProjLocation, ProjDir);
			
			return DistA < DistB;
		});

		const double KineticEnergy = Math::CalcKinEnergyFromVelocityCm(GetMass(), Velocity);
		
		FProjectileArgs ProjArgs
		{
			.Length = Length,
			.Radius = 0.5 * Profile->Caliber,
			.KineticEnergy = KineticEnergy,
			.Density = Material->Density,
			.YieldStrength = Material->YieldStrength,
			.Speed = Velocity.Length() * 1e-2,
			.Location = GetActorLocation(),
			.Direction = ProjDir
		};
		const auto [NewKineticEnergy, NewLength, NewLocation] = FRealSolver::Solve(ProjArgs, OverlapResults);
		Length = NewLength;
		SetActorLocation(NewLocation);
		const double NewSpeed = Math::CalcSpeedFromKinEnergy(GetMass(), NewKineticEnergy);
		ProjectileMovement->Velocity = ProjDir * NewSpeed * 1e2;
	}
	
	OverlapResults.Empty();
	
	if (ProjectileMovement->Velocity.SquaredLength() <= UE_DOUBLE_KINDA_SMALL_NUMBER)
		Destroy();
}

void ARealProjectile::DrawPath()
{
	if (!bDrawLine)
		return;
	
	const FVector CurrentPosition = GetActorLocation();
	DrawDebugSphere(GetWorld(), CurrentPosition, 1.f, 1, FColor::Red, false, 20.f, 0, 1.f);
	DrawDebugLine(GetWorld(), LastPosition, CurrentPosition, FColor::Green, false, 20.f, 0, 0.5f);
	LastPosition = CurrentPosition;
}

double ARealProjectile::GetMass() const
{
	if (!Profile || !Material)
		return 0.0;
	
	return Length * Profile->CrossArea * Material->Density;
}

const UProjectileProfileDataAsset* ARealProjectile::GetProfile() const
{
	return Profile;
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

void ARealProjectile::SetProfile(UProjectileProfileDataAsset* NewProfile)
{
	Profile = NewProfile;
}

void ARealProjectile::SetMaterial(URealMaterialDataAsset* NewMaterial)
{
	Material = NewMaterial;
}
