// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include <Engine/HitResult.h>

class IRealProjectileInterface;
class IRealTargetInterface;
class UProjectileProfileDataAsset;
class URealMaterialDataAsset;

struct FParametersAT
{
    double ProjDensity = 0.0;
    double ProjYieldStrength = 0.0;
    double ProjLength = 0.0;
    double ProjSpeed = 0.0;
    double TargetDensity = 0.0;
    double TargetResistance = 0.0;
};

struct FProjectileArgs
{
    double Length{};
    double Radius{};
    
    double KineticEnergy{};
    
    double Density{};
    double YieldStrength{};
    
    double Speed{};
    FVector Location{};
    FVector Direction{};
};

class FRealSolver
{ 
public:
    static TTuple<double, double, FVector> Solve(const FProjectileArgs& ProjArgs, const TArray<TPair<TWeakInterfacePtr<IRealTargetInterface>, FHitResult>>& OverlapResults);
    static double CalcPenetrationSpeed(double Speed, double ProjDensity, double ProjYieldStrength, double TargetDensity, double TargetResistance);
    static bool IsRigid(double ProjYieldStrength, double ProjSpeed, IRealTargetInterface* Target);
    static bool IsRigid(double ProjYieldStrength, double ProjSpeed, double TargetYieldStrength, double TargetRigidResistance, double TargetDeformableResistance, double TargetDensity);

    // Target resistance to penetration [Pa], Rosenberg & Dekel (2012): rigid projectile eq. 3.9, eroding projectile eq. 5.16
    static double CalcRigidResistance(double TargetYieldStrength, double TargetYoungModulus, double NoseShapeFactor);
    static double CalcDeformableResistance(double TargetYieldStrength, double TargetYoungModulus);

    // Squared rigid/deforming threshold speed Vd^2 [m^2/s^2], eqs. 3.36-3.37b (ogive); <= 0 means the projectile deforms at any speed
    static double CalcDeformationSpeedSq(double ProjYieldStrength, double TargetYieldStrength, double TargetRigidResistance, double TargetDensity);

    static bool IsRicochetPossible(FVector ImpactNormal, FVector ProjDir, const double ProjDensity, const double ProjSpeedSquared, const double Resistance, const double PenetrationSpeed = 0.0);

    // Velocity after ricochet (same units as Velocity, which is in cm/s), Goldsmith (1999) eqs. 10.3-10.4
    static FVector CalcRicochetVelocity(const FVector& Velocity, const FVector& ImpactNormal, double ProjYieldStrength, double ProjDensity, double ProjYoungModulus);

    static double CalcCubeOverlapVol(const FVector& CubeCenter, const FQuat& CubeRotation, const double CubeHalfSize, const FVector& ProjLocation, const FVector& ProjDir, const double ProjRadius);
    static TTuple<double, double, double> CalculateAT(const FParametersAT& Params, const double MaxPenetration, const double TimeStep = 1e-7);
};
