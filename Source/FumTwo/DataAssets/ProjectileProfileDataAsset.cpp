#include "ProjectileProfileDataAsset.h"

void UProjectileProfileDataAsset::CalculateProperties()
{
	CrossArea = PI * FMath::Square(Caliber * 0.5);
	
	if (Material)
		EffectiveLength = Mass / (CrossArea * Material->Density);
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
