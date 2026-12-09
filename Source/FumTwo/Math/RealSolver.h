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
    static TPair<double, double> Solve(const FProjectileArgs& ProjArgs, const TArray<TPair<TWeakInterfacePtr<IRealTargetInterface>, FHitResult>>& OverlapResults);
    static double CalcPenetrationSpeed(double Speed, double ProjDensity, double ProjYieldStrength, double TargetDensity, double TargetResistance);

private:
    static double CalcCubeOverlapVol(const FVector& CubeCenter, const FQuat& CubeRotation, const double CubeHalfSize, const FVector& ProjLocation, const FVector& ProjDir, const double ProjRadius);
    static TTuple<double, double, double> CalculateAT(const FParametersAT& Params, const double MaxPenetration, const double TimeStep = 1e-5);
};
