#include "RealSolver.h"
#include "../Scenery/RealTargetInterface.h"
#include "Utils.h"
#include <Math/UnrealMathUtility.h>
#include <Math/MathFwd.h>
#include <Engine/Engine.h>


TTuple<double, double, FVector> FRealSolver::Solve(const FProjectileArgs& ProjArgs, const TArray<TPair<TWeakInterfacePtr<IRealTargetInterface>, FHitResult>>& OverlapResults)
{
	if (OverlapResults.IsEmpty() || ProjArgs.KineticEnergy <= 0.0 || ProjArgs.Radius <= 0.0 || ProjArgs.Length <= 0.0)
		return { ProjArgs.KineticEnergy, ProjArgs.Length, ProjArgs.Location};
	
	double KineticEnergy = ProjArgs.KineticEnergy;
	double Length = ProjArgs.Length;
	FVector LastImpactLocation = ProjArgs.Location;
	
	for (auto& [Target, OverlapResult] : OverlapResults)
	{
		if (!Target.IsValid())
			continue;
		
		const double CurrentSpeed = Math::CalcSpeedFromKinEnergy(Length, ProjArgs.Density, ProjArgs.Radius, KineticEnergy);
		LastImpactLocation = OverlapResult.Location;
		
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
		
		if (IsRigid(ProjArgs.YieldStrength, CurrentSpeed, Target.Get()))
		{
			const double EffectiveResistance = FMath::Min(InstanceHP.GetValue(), Target->GetInitialInstanceHP() * OverlapVolume / Math::InstanceVol);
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
				.ProjSpeed = CurrentSpeed,
				.TargetDensity = Target->GetDensity(),
				.TargetResistance = Target->GetDeformableResistance(),
			};

			const auto [NewSpeed, NewLength, Penetration] = CalculateAT(Params, MaxPenetration);
			if (Penetration <= 0.0)
			{
				KineticEnergy = 0.0;
				break;
			}

			const double AbsorbedEnergy = FMath::Min(InstanceHP.GetValue(), Target->GetInitialInstanceHP() * (OverlapVolume / Math::InstanceVol) * (Penetration / MaxPenetration));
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
		
		if (KineticEnergy < UE_DOUBLE_KINDA_SMALL_NUMBER || Length < UE_DOUBLE_KINDA_SMALL_NUMBER)
			break;
	}
	
	return { KineticEnergy, Length, LastImpactLocation };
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

	double PenetrationSpeed{};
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

bool FRealSolver::IsRigid(const double ProjYieldStrength, const double ProjSpeed, IRealTargetInterface* Target)
{
	if (!Target || !Target->GetMaterial())
		return false;

	return IsRigid(ProjYieldStrength, ProjSpeed, Target->GetMaterial()->YieldStrength, Target->GetRigidResistance(), Target->GetDeformableResistance(), Target->GetDensity());
}

bool FRealSolver::IsRigid(const double ProjYieldStrength, const double ProjSpeed, const double TargetYieldStrength, const double TargetRigidResistance, const double TargetDeformableResistance, const double TargetDensity)
{
	// AT model (Rosenberg & Dekel 2012, eqs. 5.10-5.15) is applied only for Yp < Rt;
	// for Yp >= Rt the rigid-rod model from Chapter 3 is used (see p. 170-171)
	if (ProjYieldStrength >= TargetDeformableResistance)
		return true;

	const double DeformSpeedSq = CalcDeformationSpeedSq(ProjYieldStrength, TargetYieldStrength, TargetRigidResistance, TargetDensity);

	// Yp <= Delta: projectile deforms at any speed
	return DeformSpeedSq > 0.0 && FMath::Square(ProjSpeed) < DeformSpeedSq;
}

double FRealSolver::CalcRigidResistance(const double TargetYieldStrength, const double TargetYoungModulus, const double NoseShapeFactor)
{
	if (TargetYieldStrength <= 0.0 || TargetYoungModulus <= 0.0)
		return 0.0;

	return TargetYieldStrength * (1.1 * FMath::Loge(TargetYoungModulus / TargetYieldStrength) - NoseShapeFactor);
}

double FRealSolver::CalcDeformableResistance(const double TargetYieldStrength, const double TargetYoungModulus)
{
	if (TargetYieldStrength <= 0.0 || TargetYoungModulus <= 0.0)
		return 0.0;

	return TargetYieldStrength * (2.0 / 3.0 * FMath::Loge(TargetYoungModulus / TargetYieldStrength) + 1.21);
}

double FRealSolver::CalcDeformationSpeedSq(const double ProjYieldStrength, const double TargetYieldStrength, const double TargetRigidResistance, const double TargetDensity)
{
	// Rosenberg & Dekel (2012), eqs. 3.35-3.37b: rigid/deforming threshold velocity for ogive-nosed projectiles
	// Vd = sqrt((Yp - Delta) / (b * rho_t)), Delta = (Rt - 4 * Yt) / 2, b = 0.15
	constexpr double NoseFactorB = 0.15; // ogive nose, consistent with ProjectileShapeFactor = 1.15
	if (TargetDensity <= 0.0)
		return 0.0;

	const double Delta = (TargetRigidResistance - 4.0 * TargetYieldStrength) * 0.5;
	return (ProjYieldStrength - Delta) / (NoseFactorB * TargetDensity);
}

bool FRealSolver::IsRicochetPossible(FVector ImpactNormal, FVector ProjDir, const double ProjDensity, const double ProjSpeedSquared, const double Resistance, const double PenetrationSpeed)
{
	if (!ImpactNormal.Normalize() || !ProjDir.Normalize() || Resistance <= 0.0)
		return false;

	const double Dot = FVector::DotProduct(ProjDir, ImpactNormal);
	if (Dot > 0.0)
		return false;

	if (FMath::IsNearlyZero(Dot))
		return true;

	const double TanSquared = (1.0 - Dot * Dot) / (Dot * Dot);
	double RicochetFactor = ProjDensity * ProjSpeedSquared / Resistance;

	if (PenetrationSpeed > 0.0)
	{
		const double Speed = FMath::Sqrt(ProjSpeedSquared);
		if (Speed <= PenetrationSpeed)
			return false;

		RicochetFactor *= (Speed + PenetrationSpeed) / (Speed - PenetrationSpeed);
	}

	return TanSquared > RicochetFactor;
}

FVector FRealSolver::CalcRicochetVelocity(const FVector& Velocity, const FVector& ImpactNormal, const double ProjYieldStrength, const double ProjDensity, const double ProjYoungModulus)
{
	const FVector Normal = ImpactNormal.GetSafeNormal();
	if (Normal.IsNearlyZero() || ProjDensity <= 0.0 || ProjYoungModulus <= 0.0)
		return Velocity;

	const double SpeedAlongNormal = FVector::DotProduct(Velocity, Normal);
	const FVector TangentVelocity = Velocity - SpeedAlongNormal * Normal;

	// Goldsmith (1999), eq. 10.3: normal rebound speed limited by elastic energy stored in the projectile [m/s -> cm/s]
	const double MaxReboundSpeed = ProjYieldStrength / FMath::Sqrt(ProjDensity * ProjYoungModulus) * 1e2;
	const double ReboundSpeed = FMath::Min(FMath::Abs(SpeedAlongNormal), MaxReboundSpeed);

	return TangentVelocity + ReboundSpeed * Normal;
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
