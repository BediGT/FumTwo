#include "RealSolver.h"
#include "../Interfaces/RealTargetInterface.h"
#include "../Math/Utils.h"
#include <Math/UnrealMathUtility.h>
#include <Math/MathFwd.h>
#include <Engine/Engine.h>


TPair<double, double> FRealSolver::Solve(const FProjectileArgs& ProjArgs, const TArray<TPair<TWeakInterfacePtr<IRealTargetInterface>, FHitResult>>& OverlapResults)
{
	if (OverlapResults.IsEmpty() || ProjArgs.KineticEnergy <= 0.0 || ProjArgs.Radius <= 0.0 || ProjArgs.Length <= 0.0)
		return { ProjArgs.KineticEnergy, ProjArgs.Length };
	
	double KineticEnergy = ProjArgs.KineticEnergy;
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
		
		const double OverlapVolume = FRealSolver::CalcCubeOverlapVol(
			Transform->GetLocation(), Transform->GetRotation(), Math::InstanceSize * 0.5, ProjArgs.Location, ProjArgs.Direction, ProjArgs.Radius);
		if (OverlapVolume <= 1e-12)
			continue;
		
		if (ProjArgs.YieldStrength > Target->GetRigidResistance())
		{
			const double EffectiveResistance = InstanceHP.GetValue() * OverlapVolume / Math::InstanceVol;
			const double AbsorbedEnergy = FMath::Min(KineticEnergy, EffectiveResistance);
			const double NewInstanceHP = FMath::Max(0.0, InstanceHP.GetValue() - AbsorbedEnergy);

			Target->UpdateInstanceState(OverlapResult.Item, NewInstanceHP);
			KineticEnergy -= AbsorbedEnergy;
		}
		else
		{
			const double MaxPenetration = OverlapVolume / DOUBLE_PI / FMath::Square(ProjArgs.Radius);
			if (MaxPenetration <= 1e-9)
				continue;

			FParametersAT Params
			{
				.ProjDensity = ProjArgs.Density,
				.ProjYieldStrength = ProjArgs.YieldStrength,
				.ProjLength = Length,
				.ProjSpeed = Math::CalcSpeedFromKinEnergy(Length, ProjArgs.Density, ProjArgs.Radius, KineticEnergy),
				.TargetDensity = Target->GetDensity(),
				.TargetResistance = Target->GetDeformableResistance(),
			};

			const auto [NewSpeed, NewLength, Penetration] = CalculateAT(Params, MaxPenetration);
			if (Penetration <= 0.0)
			{
				KineticEnergy = 0.0;
				break;
			}

			const double AbsorbedEnergy = InstanceHP.GetValue() * (OverlapVolume / Math::InstanceVol) * (Penetration / MaxPenetration);
			const double NewInstanceHP = FMath::Max(0.0, InstanceHP.GetValue() - AbsorbedEnergy);
			Target->UpdateInstanceState(OverlapResult.Item, NewInstanceHP);

			Length = NewLength;

			if (Penetration < MaxPenetration * (1.0 - 1e-9))
			{
				KineticEnergy = 0.0;
				break;
			}

			KineticEnergy = Math::CalcKinEnergy(NewLength, ProjArgs.Density, ProjArgs.Radius, NewSpeed);
		}
		
		if (FMath::IsNearlyZero(KineticEnergy) || FMath::IsNearlyZero(Length))
			break;
	}
	
	return { KineticEnergy, Length };
}

double FRealSolver::CalcPenetrationSpeed(const double Speed, const double ProjDensity, const double ProjYieldStrength, const double TargetDensity, const double TargetResistance)
{
	if (Speed <= 0.0 || ProjDensity <= 0.0 || TargetDensity < 0.0)
		return 0.0;

	const double CriticalSpeedSq = 2.0 * FMath::Max(0.0, (TargetResistance - ProjYieldStrength) / ProjDensity);
	if (FMath::Square(Speed) <= CriticalSpeedSq)
		return 0.0;

	const double DensityRatio = TargetDensity / ProjDensity;
	const double OneMinusRatio = 1.0 - DensityRatio;

	double PenetrationSpeed = 0.0;
	if (FMath::IsNearlyZero(OneMinusRatio))
	{
		PenetrationSpeed = 0.5 * (Speed - CriticalSpeedSq / Speed);
	}
	else
	{
		const double Discriminant = DensityRatio * FMath::Square(Speed) + OneMinusRatio * CriticalSpeedSq;
		if (Discriminant < 0.0)
			return 0.0;

		PenetrationSpeed = (Speed - FMath::Sqrt(Discriminant)) / OneMinusRatio;
	}

	return FMath::Max(0.0, PenetrationSpeed);
}

double FRealSolver::CalcCubeOverlapVol(const FVector& CubeCenter, const FQuat& CubeRotation, const double CubeHalfSize, const FVector& ProjLocation, const FVector& ProjDir, const double ProjRadius)
{
	constexpr double MetersToCm = 100.0;
	constexpr double Cm3ToM3 = 1e-6;

	const FVector DirLocal = CubeRotation.UnrotateVector(ProjDir).GetSafeNormal();
	const double HalfSizeCm = CubeHalfSize * MetersToCm;
	const double RadiusCm = ProjRadius * MetersToCm;

	if (DirLocal.IsNearlyZero() || RadiusCm <= DOUBLE_KINDA_SMALL_NUMBER || HalfSizeCm <= DOUBLE_KINDA_SMALL_NUMBER)
		return 0.0;

	const FVector OriginLocalCm = CubeRotation.UnrotateVector(ProjLocation - CubeCenter);
	const FVector OffsetPerpCm = OriginLocalCm - FVector::DotProduct(OriginLocalCm, DirLocal) * DirLocal;

	FVector U, V;
	DirLocal.FindBestAxisVectors(U, V);

	constexpr int32 NRing = 16;
	constexpr int32 NAngle = 32;
	const double CellAreaCm2 = PI * FMath::Square(RadiusCm) / (NRing * NAngle);
	const double H = HalfSizeCm;

	double VolumeCm3 = 0.0;

	for (int32 ir = 0; ir < NRing; ++ir)
	{
		const double r = RadiusCm * FMath::Sqrt((ir + 0.5) / NRing);

		for (int32 ia = 0; ia < NAngle; ++ia)
		{
			const double Angle = 2.0 * PI * (ia + 0.5) / NAngle;
			const FVector Q = OffsetPerpCm + r * (FMath::Cos(Angle) * U + FMath::Sin(Angle) * V);

			double TEnter = -DOUBLE_BIG_NUMBER;
			double TExit  =  DOUBLE_BIG_NUMBER;
			bool bHit = true;

			for (int32 i = 0; i < 3 && bHit; ++i)
			{
				if (FMath::Abs(DirLocal[i]) < DOUBLE_KINDA_SMALL_NUMBER)
				{
					if (FMath::Abs(Q[i]) > H)
						bHit = false;
				}
				else
				{
					double T1 = (-H - Q[i]) / DirLocal[i];
					double T2 = ( H - Q[i]) / DirLocal[i];
					if (T1 > T2)
						Swap(T1, T2);
					TEnter = FMath::Max(TEnter, T1);
					TExit  = FMath::Min(TExit,  T2);
					if (TEnter > TExit)
						bHit = false;
				}
			}

			if (bHit)
				VolumeCm3 += (TExit - TEnter) * CellAreaCm2;
		}
	}

	const double MaxCubeVolumeCm3 = FMath::Pow(2.0 * H, 3.0);
	const double ClampedVolumeCm3 = FMath::Clamp(VolumeCm3, 0.0, MaxCubeVolumeCm3);

	return ClampedVolumeCm3 * Cm3ToM3;
}

TTuple<double, double, double> FRealSolver::CalculateAT(const FParametersAT& Params, const double MaxPenetration, const double TimeStep)
{
	double Speed = Params.ProjSpeed;
	double Length = Params.ProjLength;
	double Penetration = 0.0;

	if (TimeStep <= 0.0 || MaxPenetration <= 0.0 || Params.ProjDensity <= 0.0 || Length <= 0.0)
		return { Speed, Length, Penetration };

	const double DensityRatio = Params.TargetDensity / Params.ProjDensity;
	const double OneMinusRatio = 1.0 - DensityRatio;

	const double CriticalSpeedSq = 2.0 * FMath::Max(0.0, (Params.TargetResistance - Params.ProjYieldStrength) / Params.ProjDensity);
	const double CriticalSpeed = FMath::Sqrt(CriticalSpeedSq);
	const double YieldOverDensity = Params.ProjYieldStrength / Params.ProjDensity;
	constexpr double MinLength = 1e-6;

	while (Speed > CriticalSpeed && Length > MinLength && Penetration < MaxPenetration)
	{
		const double PenetrationSpeed = CalcPenetrationSpeed(Speed, Params.ProjDensity, Params.ProjYieldStrength, Params.TargetDensity, Params.TargetResistance);
		if (PenetrationSpeed <= 0.0)
			break;

		const double StepPenetration = PenetrationSpeed * TimeStep;
		const double Remaining = MaxPenetration - Penetration;
		const double Dt = (StepPenetration > Remaining) ? (Remaining / PenetrationSpeed) : TimeStep;

		const double Deceleration = YieldOverDensity / Length;
		const double ErosionSpeed = Speed - PenetrationSpeed;

		Speed = FMath::Max(0.0, Speed - Deceleration * Dt);
		Length = FMath::Max(0.0, Length - ErosionSpeed * Dt);
		Penetration = FMath::Min(MaxPenetration, Penetration + PenetrationSpeed * Dt);

		if (Length <= MinLength || Speed <= CriticalSpeed)
			break;
	}

	return { Speed, Length, Penetration };
}
