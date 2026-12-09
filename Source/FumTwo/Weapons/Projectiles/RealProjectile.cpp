// Fill out your copyright notice in the Description page of Project Settings.


#include "RealProjectile.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "../../Math/Utils.h"
#include "../../Math/RealSolver.h"
#include "../../Interfaces/RealTargetInterface.h"

ARealProjectile::ARealProjectile()
{
	CsvData = TEXT("Speed;Vel.X;Vel.Y;Vel.Z\n");
}

void ARealProjectile::BeginPlay()
{
	Super::BeginPlay();
	
	if (Profile)
		Length = Profile->EffectiveLength;
	
	LastPosition = GetActorLocation();
}

void ARealProjectile::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	
	UpdateProjectile(DeltaTime);
	UpdatePenetrationPotential();
	DrawPath();
}

void ARealProjectile::OnOverlapBegin(UPrimitiveComponent* OverlappedComp,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	const int32 OtherBodyIndex,
	const bool bFromSweep,
	const FHitResult& OverlapResult)
{
	Super::OnOverlapBegin(OverlappedComp, OtherActor, OtherComp, OtherBodyIndex, bFromSweep, OverlapResult);

	if (const auto RealTarget = Cast<IRealTargetInterface>(OtherActor))
		OverlapResults.Emplace(RealTarget, OverlapResult);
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
	
	const double SpeedSquared = GetProjVelocity().SquaredLength() * FMath::Square(0.01); // cm^2 -> m^2
	const double DragForce = 0.5f * Profile->AerodynamicCoefficient * Math::AirDensity * Profile->CrossArea * SpeedSquared;
	const double Mass = Length * Profile->CrossArea * Material->Density;
	const double DragDeceleration = DragForce / Mass * 100.0; // -> cm^2
	
	const FVector DragVector = -GetProjVelocity().GetSafeNormal();
	ProjectileMovement->Velocity += DragVector * DragDeceleration * DeltaTime;
	
	CsvData += FString::Printf(TEXT("%.2f;%.2f;%.2f;%.2f\n"),
		ProjectileMovement->Velocity.Size(),
		ProjectileMovement->Velocity.X,
		ProjectileMovement->Velocity.Y,
		ProjectileMovement->Velocity.Z
	);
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
	
	if (IsRicochetPossible(ClosestPair.Value.ImpactNormal, ProjDir, Material->Density, Velocity.SquaredLength() * 1e-4, ClosestPair.Key->GetRigidResistance()))
	{
		const double ProjectileSpeedAlongImpactNormal = FVector::DotProduct(Velocity, ClosestPair.Value.ImpactNormal);
		const FVector ProjectileVelocityAlongImpactNormal = ProjectileSpeedAlongImpactNormal * ClosestPair.Value.ImpactNormal;
		ProjectileMovement->Velocity -= 0.95 * ProjectileVelocityAlongImpactNormal;
		SetActorLocation(ClosestPair.Value.Location + Math::InstanceSize * 1e2 * ClosestPair.Value.ImpactNormal);
	}
	else
	{
		OverlapResults.Sort([&](const auto& A, const auto& B)
		{
			const double DistA = FVector::DotProduct(A.Value.ImpactPoint - ProjLocation, ProjDir);
			const double DistB = FVector::DotProduct(B.Value.ImpactPoint - ProjLocation, ProjDir);
			
			return DistA < DistB;
		});

		const double KineticEnergy = GetMass() * Velocity.SquaredLength() * 0.5 * 1e-4 ; // cm -> m
		
		FProjectileArgs ProjArgs
		{
			.Length = Profile->EffectiveLength,
			.Radius = 0.5 * Profile->Caliber,
			.KineticEnergy = KineticEnergy,
			.Density = Material->Density,
			.YieldStrength = Material->YieldStrength,
			.Speed = Velocity.Length() * 1e-2,
			.Location = GetActorLocation(),
			.Direction = ProjDir
		};
		const auto [NewKineticEnergy, NewLength] = FRealSolver::Solve(ProjArgs, OverlapResults);
		Length = NewLength;
		const double NewSpeed = Math::CalcSpeedFromKinEnergy(GetMass(), NewKineticEnergy);
		ProjectileMovement->Velocity = ProjDir * NewSpeed * 1e2;
	}
	
	OverlapResults.Empty();
	
	if (ProjectileMovement->Velocity.SquaredLength() <= UE_DOUBLE_KINDA_SMALL_NUMBER)
		Destroy();
}

void ARealProjectile::DrawPath()
{
	if (!bDrawPath)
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

bool ARealProjectile::IsRicochetPossible(FVector ImpactNormal, FVector ProjDir, const double ProjDensity, const double ProjSpeedSquared, const double Resistance)
{
	ImpactNormal.Normalize();
	ProjDir.Normalize();
	
	const double Dot = FVector::DotProduct(ProjDir, ImpactNormal);
	if (FMath::IsNearlyZero(Dot))
		return false;
	
	const double TanSquared = (1.0 - Dot * Dot) / (Dot * Dot); // 1.0 == A.LengthSquared * B.LengthSquared
	const double RicochetFactor = ProjDensity * ProjSpeedSquared / Resistance;
	
	return TanSquared > RicochetFactor;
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
	return Profile->EffectiveLength;
}

FVector ARealProjectile::GetLocation() const
{
	return GetActorLocation();
}
