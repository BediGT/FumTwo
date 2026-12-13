#pragma once

#include "CoreMinimal.h"

namespace Math
{
	constexpr double AirDensity = 1.225; // kg/m^3 for 15 Celcius
	
	constexpr double InstanceSize = 1e-2; // m
	constexpr double InstanceVol = FMath::Cube(InstanceSize); // m^3
	
	double CalcSpeedFromKinEnergy(const double Mass, const double KineticEnergy);
	double CalcSpeedFromKinEnergy(const double Length, const double Density, const double Radius, const double KineticEnergy);
	double CalcKinEnergy(const double Length, const double Density, const double Radius, const double Speed);

	// Kinetic energy [J] of a projectile of mass [kg] moving with velocity given in UE units [cm/s]
	double CalcKinEnergyFromVelocityCm(const double Mass, const FVector& VelocityCm);

	// Aerodynamic drag acceleration [cm/s^2], opposite to velocity given in UE units [cm/s]:
	// a = 0.5 * Cd * rho_air * A * V^2 / m, with CrossArea [m^2] and Mass [kg]
	FVector CalcDragAccelerationCm(const FVector& VelocityCm, const double DragCoefficient, const double CrossArea, const double Mass);
}