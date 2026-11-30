#include "RealSolver.h"
#include "../Interfaces/RealProjectileInterface.h"
#include "../Interfaces/RealTargetInterface.h"
#include "../Math/Constants.h"
#include <Math/UnrealMathUtility.h>
#include <Math/MathFwd.h>
#include <Engine/Engine.h>


double FRealSolver::SolveNew(const FProjectileArgs& ProjArgs, const TArray<TPair<TWeakInterfacePtr<IRealTargetInterface>, FHitResult>>& OverlapResults)
{
	if (OverlapResults.IsEmpty() || ProjArgs.KineticEnergy <= 0.0)
		return ProjArgs.KineticEnergy;
	
	double NewKineticEnergy = ProjArgs.KineticEnergy;
	double Length = ProjArgs.Length;
	
	for (auto& [Target, OverlapResult] : OverlapResults)
	{
		if (!Target.IsValid())
			continue;
		
		auto Transform = Target->GetInstanceTransform(OverlapResult.Item);
		if (!Transform)
			continue;
		
		auto InstanceHP = Target->GetInstanceHP(OverlapResult.Item);
		if (!InstanceHP || FMath::IsNearlyZero(InstanceHP.GetValue()))
			continue;
		
		const double OverlapVolumeCoeff = FRealSolver::CalculateProjAndCubeOverlapCoeff(Transform->GetLocation(), Transform->GetRotation(), Math::InstanceSize * 0.5, ProjArgs.Location, ProjArgs.Direction, ProjArgs.Radius * 100.0 /*to Cm*/);
		
		if (ProjArgs.YieldStrength > Target->GetRigidResistance())
		{
			// NewKineticEnergy -= Target->ApplyDamageToInstance(NewKineticEnergy, OverlapResult.Item, ProjArgs.Location, ProjArgs.Direction, ProjArgs.Radius);
			
			const double EffectiveResistance = InstanceHP.GetValue() * OverlapVolumeCoeff;
			const double AbsorbedEnergy = FMath::Min(NewKineticEnergy, EffectiveResistance);
			const double NewInstanceHP = (NewKineticEnergy > EffectiveResistance) ? 0.0 : (InstanceHP.GetValue() - AbsorbedEnergy);

			Target->UpdateInstanceState(OverlapResult.Item, NewInstanceHP);
			NewKineticEnergy -= AbsorbedEnergy;
		}
		else
		{
			
		}
		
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
