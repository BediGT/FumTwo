#include "ProjectileProfileDataAsset.h"


UProjectileProfileDataAsset::UProjectileProfileDataAsset()
{
	CalculateProperties();
}

void UProjectileProfileDataAsset::PostLoad()
{
	Super::PostLoad();
	CalculateProperties();
}

#if WITH_EDITOR
void UProjectileProfileDataAsset::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	CalculateProperties();
}
#endif

void UProjectileProfileDataAsset::CalculateProperties()
{
	CrossArea = DOUBLE_PI * FMath::Square(Caliber * 0.5);
}
