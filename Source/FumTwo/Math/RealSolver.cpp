#include "RealSolver.h"
#include "../Interfaces/RealProjectileInterface.h"
#include "../Interfaces/RealTargetInterface.h"
#include <Math/UnrealMathUtility.h>
#include <Math/MathFwd.h>
#include <Engine/Engine.h>


double FRealSolver::SolveNew(const double ProjKineticEnergy, const FVector& ProjLocation, const FVector& ProjDir, const double ProjRadius,
	const TArray<TPair<TWeakInterfacePtr<IRealTargetInterface>, FHitResult>>& OverlapResults)
{
	if (OverlapResults.IsEmpty() || ProjKineticEnergy <= 0.0)
		return ProjKineticEnergy;
	
	double NewKineticEnergy = ProjKineticEnergy;
	
	for (auto& [Target, OverlapResult] : OverlapResults)
	{
		if (!Target.IsValid())
			continue;
		
		NewKineticEnergy -= Target->ApplyDamageToInstance(NewKineticEnergy, OverlapResult.Item, ProjLocation, ProjDir, ProjRadius);
		if (FMath::IsNearlyZero(NewKineticEnergy))
			break;
	}
	
	return NewKineticEnergy;
}

// Function operates on centimeters
double FRealSolver::CalculateProjAndCubeOverlapCoeff(const FVector& CubeCenter, const FQuat& CubeRotation, const double CubeHalfSize, const FVector& ProjLocation, const FVector& ProjDir, const double ProjRadius)
{
    const FVector DirLocal = CubeRotation.UnrotateVector(ProjDir).GetSafeNormal();
    if (DirLocal.IsNearlyZero() || ProjRadius <= DOUBLE_KINDA_SMALL_NUMBER || CubeHalfSize <= DOUBLE_KINDA_SMALL_NUMBER)
        return 0.0;

    const FVector OriginLocal = CubeRotation.UnrotateVector(ProjLocation - CubeCenter);

    const FVector OffsetPerp = OriginLocal - FVector::DotProduct(OriginLocal, DirLocal) * DirLocal;
	
    FVector U, V;
    DirLocal.FindBestAxisVectors(U, V);

    constexpr int32 NRing = 16;
    constexpr int32 NAngle = 32;
    const double CellArea = PI * FMath::Square(ProjRadius) / (NRing * NAngle);
    const double H = CubeHalfSize;

    double Volume = 0.0;

    for (int32 ir = 0; ir < NRing; ++ir)
    {
        const double r = ProjRadius * FMath::Sqrt((ir + 0.5) / NRing);

        for (int32 ia = 0; ia < NAngle; ++ia)
        {
            const double Angle = 2.0 * PI * (ia + 0.5) / NAngle;
            const FVector Q = OffsetPerp + r * (FMath::Cos(Angle) * U + FMath::Sin(Angle) * V);

            double TEnter = -DOUBLE_BIG_NUMBER;
            double TExit  =  DOUBLE_BIG_NUMBER;
            bool bHit = true;

            for (int32 i = 0; i < 3 && bHit; ++i)
            {
                if (FMath::Abs(DirLocal[i]) < DOUBLE_KINDA_SMALL_NUMBER)
                {
                    if (FMath::Abs(Q[i]) > H) bHit = false;
                }
                else
                {
                    double T1 = (-H - Q[i]) / DirLocal[i];
                    double T2 = ( H - Q[i]) / DirLocal[i];
                    if (T1 > T2) Swap(T1, T2);
                    TEnter = FMath::Max(TEnter, T1);
                    TExit  = FMath::Min(TExit,  T2);
                    if (TEnter > TExit) bHit = false;
                }
            }

            if (bHit)
                Volume += (TExit - TEnter) * CellArea;
        }
    }

    const double CubeVolume = FMath::Pow(2.0 * H, 3.0);
    return FMath::Clamp(Volume / CubeVolume, 0.0, 1.0);
}

void FRealSolver::Solve(const IRealProjectileInterface* Projectile, IRealTargetInterface* Target, const FHitResult& HitResult)
{
	if (!Projectile || !Target)
		return;

	const UProjectileProfileDataAsset* ProjectileProperties = Projectile->GetProfile();
	if (!ProjectileProperties)
		return;
	
	const URealMaterialDataAsset* ProjectileMaterial = Projectile->GetMaterial();
	if (!ProjectileMaterial)
		return;
	
	const URealMaterialDataAsset* TargetMaterial = Target->GetMaterial();
	if (!TargetMaterial)
		return;
	
	const double RigidTargetResistance =
		TargetMaterial->YieldStrength * (1.1 * FMath::Loge(TargetMaterial->YoungModulus / TargetMaterial->YieldStrength) - ProjectileProperties->ShapeFactor);
		
	const double ProjectileRadius = ProjectileProperties->Caliber * 0.5;
	
	if (ProjectileMaterial->YieldStrength > RigidTargetResistance)
	{
		const auto& [ProjectileVelocity, Penetration] = SolveRigid(RigidTargetResistance, *Projectile, *Target, HitResult.ImpactNormal);
		
		// Target->OnImpact(HitResult.ImpactPoint, ProjectileVelocity, Penetration, ProjectileRadius);
		Projectile->SetVelocity(ProjectileVelocity);
		
		GEngine->AddOnScreenDebugMessage(-1, 8.0f, FColor::Orange, TEXT("Rigid"));
	}
	else
	{
		const auto& [ProjectileVelocity, Penetration] = SolveDeformable(*Projectile, *Target, HitResult.ImpactNormal);
		
		// Target->OnImpact(HitResult.ImpactPoint, ProjectileVelocity, Penetration, ProjectileRadius);
		Projectile->SetVelocity(ProjectileVelocity);
		
		GEngine->AddOnScreenDebugMessage(-1, 8.0f, FColor::Orange, TEXT("Deformable"));
	}
}

FResult FRealSolver::SolveRigid(const double RigidTargetResistance, const IRealProjectileInterface& Projectile, const IRealTargetInterface& Target, const FVector& ImpactNormal)
{
	const auto ProjectileProperties = Projectile.GetProfile();
	const auto ProjectileMaterial = Projectile.GetMaterial();
	const auto TargetMaterial = Target.GetMaterial();
	if (!ProjectileProperties || !ProjectileMaterial || !TargetMaterial)
		return {};
	
	const FVector ProjectileDirection = Projectile.GetProjVelocity().GetSafeNormal();
	const double ProjectileSpeed = Projectile.GetProjVelocity().Length() * 0.01; // cm -> m
	const double ProjectileSpeedSquared = FMath::Square(ProjectileSpeed);
	
	const double RicochetFactor = ProjectileMaterial->Density * ProjectileSpeedSquared / RigidTargetResistance;
	
	const double Dot = FVector::DotProduct(ProjectileDirection, ImpactNormal);
	const double ASq = ProjectileDirection.SquaredLength();
	const double BSq = ImpactNormal.SquaredLength();

	const double TanSquared = (ASq * BSq - Dot * Dot) / (Dot * Dot);
	if (TanSquared > RicochetFactor)
	{
		FVector ProjectileVelocity = Projectile.GetProjVelocity();
		const double ProjectileSpeedAlongImpactNormal = FVector::DotProduct(ProjectileVelocity, ImpactNormal);
		const FVector ProjectileVelocityAlongImpactNormal = ProjectileSpeedAlongImpactNormal * ImpactNormal;
		ProjectileVelocity -= 0.95 * ProjectileVelocityAlongImpactNormal;
			
		return {
			.ProjectileVelocity = ProjectileVelocity,
			.Penetration = 0.0
		};
	}

	const double Penetration = ProjectileMaterial->Density * ProjectileSpeedSquared * ProjectileProperties->EffectiveLength / (2.0 * RigidTargetResistance);
	const double PenetrationInCm = Penetration * 100.0;
	const double ProjectileRadiusInCm = ProjectileProperties->Caliber * 0.5 * 100.0;
		
	// Projectile->SetProjectileVelocity(ProjectileVelocity); V_bl?
	
	return {};
}

FResult FRealSolver::SolveDeformable(const IRealProjectileInterface& Projectile, const IRealTargetInterface& Target, const FVector& ImpactNormal)
{
	const auto ProjectileProperties = Projectile.GetProfile();
	const auto ProjectileMaterial = Projectile.GetMaterial();
	const auto TargetMaterial = Target.GetMaterial();
	if (!ProjectileProperties || !ProjectileMaterial || !TargetMaterial)
		return {};
	
	const double TargetResistance =
		TargetMaterial->YieldStrength * (2.0/3.0 * FMath::Loge(TargetMaterial->YoungModulus / TargetMaterial->YieldStrength) + 1.21);

	const FVector ProjectileDirection = Projectile.GetProjVelocity().GetSafeNormal();
	const double ProjectileSpeed = Projectile.GetProjVelocity().Length() * 0.01; // cm -> m
	const double ProjectileSpeedSquared = FMath::Square(ProjectileSpeed);
	
	double RicochetFactor = ProjectileMaterial->Density * ProjectileSpeedSquared / TargetResistance;
	
	const double CriticalSpeedSquared = 2.0 * FMath::Abs((TargetResistance - ProjectileMaterial->YieldStrength) / ProjectileMaterial->Density);
	if (ProjectileSpeedSquared > CriticalSpeedSquared)
	{
		double PenetrationSpeed = 0.0;
		
		if (FMath::IsNearlyEqual(TargetMaterial->Density, ProjectileMaterial->Density))
		{
			PenetrationSpeed = 0.5 * ProjectileSpeed + (ProjectileMaterial->YieldStrength - TargetResistance) / TargetMaterial->Density / ProjectileSpeed;
		}
		else
		{
			const double DensityRatio = TargetMaterial->Density / ProjectileMaterial->Density;
			const double DensityRatioComplement = 1.0 - DensityRatio;
			PenetrationSpeed = 
				(ProjectileSpeed - FMath::Sqrt(DensityRatio * ProjectileSpeedSquared + DensityRatioComplement * CriticalSpeedSquared)) / DensityRatioComplement;
		}
		
		RicochetFactor *= (ProjectileSpeed + PenetrationSpeed) / (ProjectileSpeed - PenetrationSpeed);
	}

	const double Dot = FVector::DotProduct(ProjectileDirection, ImpactNormal);
	const double ASq = ProjectileDirection.SquaredLength();
	const double BSq = ImpactNormal.SquaredLength();

	const double TanSquared = (ASq * BSq - Dot * Dot) / (Dot * Dot);
	if (TanSquared > RicochetFactor)
	{
		FVector ProjectileVelocity = Projectile.GetProjVelocity();
		const double ProjectileSpeedAlongImpactNormal = FVector::DotProduct(ProjectileVelocity, ImpactNormal);
		const FVector ProjectileVelocityAlongImpactNormal = ProjectileSpeedAlongImpactNormal * ImpactNormal;
		ProjectileVelocity -= 0.95 * ProjectileVelocityAlongImpactNormal;
		
		return {
			.ProjectileVelocity = ProjectileVelocity,
			.Penetration = 0.0
		};
	}
	
	const FParametersAT Params{
		.ProjectileDensity = ProjectileMaterial->Density,
		.TargetDensity = TargetMaterial->Density,
		.ProjectileYieldStrength = ProjectileMaterial->YieldStrength,
		.TargetResistance = TargetResistance,
		.ProjectileLength = Projectile.GetLength(),
		.ProjectileSpeed = ProjectileSpeed,
		.CriticalSpeed = FMath::Sqrt(CriticalSpeedSquared)
	};

	const auto Results = CalculateAT(Params); // what about changed length?
		
	const FVector NewProjectileVelocity = ProjectileDirection * Results.ProjectileSpeed;
		
	return {
		.ProjectileVelocity = NewProjectileVelocity,
		.Penetration = Results.PenetrationDepth
	};
}

FStateAT FRealSolver::CalculateAT(const FParametersAT& Params, const double TimeStep)
{
	double Speed = Params.ProjectileSpeed;
	double Length = Params.ProjectileLength;
	double Penetration = 0.0;

	const double DensityRatio = Params.TargetDensity / Params.ProjectileDensity;
	
	while (Speed > Params.CriticalSpeed && !FMath::IsNearlyZero(Length))
	{
		const double PenetrationSpeed =
			(Speed - FMath::Sqrt(DensityRatio * Speed * Speed + (1.0 - DensityRatio) * FMath::Square(Params.CriticalSpeed))) / (1.0 - DensityRatio);

		const double Deceleration = Params.ProjectileYieldStrength / (Params.ProjectileDensity * Length);
		const double LengthDelta = Speed - PenetrationSpeed;
		const double PenetrationDelta = PenetrationSpeed;

		Speed -= Deceleration * TimeStep;
		Length -= LengthDelta * TimeStep;
		Penetration += PenetrationDelta * TimeStep;

		if (Length <= 0.0 || Speed <= 0.0)
		{
			Speed = FMath::Max(Speed, 0.0);
			Length = FMath::Max(Length, 0.0);
			break;
		}
	}

	return FStateAT {
		.ProjectileSpeed = Speed,
		.ProjectileLength = Length,
		.PenetrationDepth = Penetration
	};
}
