// Fill out your copyright notice in the Description page of Project Settings.

#pragma once
#include <Engine/HitResult.h>

class IRealProjectileInterface;
class IRealTargetInterface;
class UProjectileProfileDataAsset;
class URealMaterialDataAsset;

struct FResult
{
    FVector ProjectileVelocity{};
    double Penetration{};
};

struct FParametersAT
{
    double ProjectileDensity = 0.0;
    double TargetDensity = 0.0;
    double ProjectileYieldStrength = 0.0;
    double TargetResistance = 0.0;
    double ProjectileLength = 0.0;
    double ProjectileSpeed = 0.0;
    double CriticalSpeed = 0.0;
};

struct FStateAT
{
    double ProjectileSpeed{};
    double ProjectileLength{};
    double PenetrationDepth{};
};

struct FProjectileArgs
{
    double Speed{};
    double Length{};
    double Radius{};
    double KineticEnergy{};
    double YieldStrength{};
    FVector Location{};
    FVector Direction{};
};

class FRealSolver
{ 
public:
    static double SolveNew(const FProjectileArgs& ProjArgs, const TArray<TPair<TWeakInterfacePtr<IRealTargetInterface>, FHitResult>>& OverlapResults);

private:
    static double CalculateProjAndCubeOverlapCoeff(const FVector& CubeCenter, const FQuat& CubeRotation, double CubeHalfSize, const FVector& ProjLocation, const FVector& ProjDir, double ProjRadius);
    
    static FResult SolveDeformable(const IRealProjectileInterface& Projectile, const IRealTargetInterface& Target, const FVector& ImpactNormal);
    static FStateAT CalculateAT(const FParametersAT& Params, double TimeStep = 1e-5);
};
