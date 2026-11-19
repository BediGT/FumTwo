// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "../DataAssets/ProjectileProfileDataAsset.h"
#include <Math/MathFwd.h>
#include "RealProjectileInterface.generated.h"

UINTERFACE()
class URealProjectileInterface : public UInterface
{
	GENERATED_BODY()
};

class FUMTWO_API IRealProjectileInterface
{
	GENERATED_BODY()

public:
	virtual const UProjectileProfileDataAsset* GetProfile() const = 0;
	virtual const URealMaterialDataAsset* GetMaterial() const = 0;
	virtual const FVector GetProjVelocity() const = 0;
	virtual void SetVelocity(const FVector& NewVelocity) const = 0;
	virtual double GetLength() const = 0;
	virtual FVector GetLocation() const = 0;
};
