#pragma once

namespace Math
{
	constexpr double AirDensity = 1.293; // kg/m^3 for 0 Celcius
	
	constexpr double InstanceSize = 1e-2; // m
	constexpr double InstanceVol = FMath::Cube(InstanceSize); // m^3
	
	double CalcSpeedFromKinEnergy(const double Mass, const double KineticEnergy);
	double CalcSpeedFromKinEnergy(const double Length, const double Density, const double Radius, const double KineticEnergy);
	double CalcKinEnergy(const double Length, const double Density, const double Radius, const double Speed);
}