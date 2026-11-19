// Fill out your copyright notice in the Description page of Project Settings.


#include "RealProjectile.h"

#include "SceneRenderTargetParameters.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "../../Math/Constants.h"
#include "../../Math/RealSolver.h"
#include "../../Interfaces/RealTargetInterface.h"

ARealProjectile::ARealProjectile()
{
	CsvData = TEXT("Speed;Vel.X;Vel.Y;Vel.Z\n");
}

void ARealProjectile::BeginPlay()
{
	Super::BeginPlay();
	
	if (Profile && Material)
		Mass =  Profile->EffectiveLength * Profile->CrossArea * Material->Density;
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

	FString Directory = FPaths::ProjectSavedDir() / TEXT("Telemetry");
	FString FilePath = Directory / FString::Printf(TEXT("%s.csv"), *GetName());
	FFileHelper::SaveStringToFile(CsvData, *FilePath);
}

void ARealProjectile::UpdateProjectile(float DeltaTime)
{
	if (!Profile || !ProjectileMovement)
		return;
	
	const double SpeedSquared = GetProjVelocity().SquaredLength() * FMath::Square(0.01); // cm^2 -> m^2
	const double DragForce = 0.5f * Profile->AerodynamicCoefficient * Math::AirDensity * Profile->CrossArea * SpeedSquared;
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
	if (OverlapResults.IsEmpty() || !ProjectileMovement || !Profile)
		return;
	
	const FVector ProjLocation = GetActorLocation();
	const FVector Velocity = ProjectileMovement->Velocity;
	const FVector ProjDir = ProjectileMovement->Velocity.GetSafeNormal();
	
	OverlapResults.Sort([&](const auto& A, const auto& B)
	{
		const double DistA = FVector::DotProduct(A.Value.ImpactPoint - ProjLocation, ProjDir);
		const double DistB = FVector::DotProduct(B.Value.ImpactPoint - ProjLocation, ProjDir);
		
		return DistA < DistB;
	});

	double KineticEnergy = Mass * Velocity.SquaredLength() * 1e-6 * 0.5; // cm -> m
	KineticEnergy = FRealSolver::SolveNew(KineticEnergy, GetActorLocation(), ProjDir, Profile->Caliber, OverlapResults);
	const double NewVelocity = FMath::Sqrt(KineticEnergy / Mass * 2.0) * 1e3;
	ProjectileMovement->Velocity = ProjDir * NewVelocity;
	
	OverlapResults.Empty();
}

void ARealProjectile::DrawPath()
{
	if (!bDrawPath)
		return;
	
	const FVector CurrentPosition = GetActorLocation();

	if (LastPosition.Equals(FVector::ZeroVector, 10e-6))
		LastPosition = CurrentPosition;

	DrawDebugSphere(GetWorld(), CurrentPosition, 1.f, 1, FColor::Red, false, 20.f, 0, 1.f);
	DrawDebugLine(GetWorld(), LastPosition, CurrentPosition, FColor::Green, false, 20.f, 0, 0.5f);
	LastPosition = CurrentPosition;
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
