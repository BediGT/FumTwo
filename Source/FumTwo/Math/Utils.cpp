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
