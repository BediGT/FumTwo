// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "../DataAssets/RealMaterialDataAsset.h"
#include "RealTargetInterface.generated.h"

UINTERFACE()
class URealTargetInterface : public UInterface
{
	GENERATED_BODY()
};

class FUMTWO_API IRealTargetInterface
{
	GENERATED_BODY()

public:
	virtual const URealMaterialDataAsset* GetMaterial() const = 0;
	virtual const double GetRigidResistance() = 0;
	virtual const double GetDeformableResistance() = 0;
	virtual double ApplyDamageToInstance(const double PenetrationPotential, const int32 Index, const FVector& ProjLocation, const FVector& ProjDir, const double ProjRadius) = 0;
	virtual TOptional<double> GetInstanceHP(const int32 Index) = 0;
	virtual TOptional<FTransform> GetInstanceTransform(const int32 Index) = 0;
	virtual void UpdateInstanceState(const int32 Index, const double NewHP) = 0;
};
