#include "Utils.h"

double Math::CalcSpeedFromKinEnergy(const double Mass, const double KineticEnergy)
{
	if (Mass <= 0.0 || KineticEnergy <= 0.0)
		return 0.0;

	return FMath::Sqrt((2.0 * KineticEnergy) / Mass);
}

double Math::CalcSpeedFromKinEnergy(const double Length, const double Density, const double Radius, const double KineticEnergy)
{
	if (Length <= 0.0 || Density <= 0.0 || Radius <= 0.0 || KineticEnergy <= 0.0)
		return 0.0;

	const double Mass = DOUBLE_PI * Density * FMath::Square(Radius) * Length;
	return CalcSpeedFromKinEnergy(Mass, KineticEnergy);
}

double Math::CalcKinEnergy(const double Length, const double Density, const double Radius, const double Speed)
{
	if (Length <= 0.0 || Density <= 0.0 || Radius <= 0.0 || Speed <= 0.0)
		return 0.0;

	return DOUBLE_PI * Density * FMath::Square(Radius) * Length * FMath::Square(Speed) * 0.5;
}

double Math::CalcKinEnergyFromVelocityCm(const double Mass, const FVector& VelocityCm)
{
	if (Mass <= 0.0)
		return 0.0;

	constexpr double CmToM = 1e-2;
	return 0.5 * Mass * VelocityCm.SquaredLength() * FMath::Square(CmToM);
}

FVector Math::CalcDragAccelerationCm(const FVector& VelocityCm, const double DragCoefficient, const double CrossArea, const double Mass)
{
	if (Mass <= 0.0 || VelocityCm.IsNearlyZero())
		return FVector::ZeroVector;

	constexpr double CmToM = 1e-2;
	constexpr double MToCm = 1e2;
	const double SpeedSquared = VelocityCm.SquaredLength() * FMath::Square(CmToM); // m^2/s^2
	const double DragForce = 0.5 * DragCoefficient * AirDensity * CrossArea * SpeedSquared; // N
	return -VelocityCm.GetSafeNormal() * (DragForce / Mass * MToCm); // cm/s^2
}
