// Test double for IRealTargetInterface used by automation tests (Source/FumTwo/Tests).

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "../Interfaces/RealTargetInterface.h"
#include "MockRealTarget.generated.h"

class URealMaterialDataAsset;

/**
 * Minimal in-memory target: a list of 1 cm cells with HP, using the same resistance formulas
 * and destroy threshold as ARealTarget, but without a world, actors or meshes.
 */
UCLASS(Transient)
class UMockRealTarget : public UObject, public IRealTargetInterface
{
	GENERATED_BODY()

public:
	void Init(const URealMaterialDataAsset* InMaterial, const TArray<FTransform>& InCellTransforms);

	virtual const URealMaterialDataAsset* GetMaterial() const override;
	virtual const double GetRigidResistance() override;
	virtual const double GetDeformableResistance() override;
	virtual const double GetDensity() override;
	virtual TOptional<double> GetInstanceHP(const int32 Index) override;
	virtual double GetInitialInstanceHP() const override;
	virtual TOptional<FTransform> GetInstanceTransform(const int32 Index) override;
	virtual void UpdateInstanceState(const int32 Index, const double NewHP) override;

private:
	UPROPERTY()
	const URealMaterialDataAsset* Material = nullptr;

	TArray<FTransform> CellTransforms;
	TArray<double> CellsHP;
	double RigidResistance = 0.0;
	double DeformableResistance = 0.0;
	double InitialInstanceHP = 0.0;
	double InstanceDestroyThreshold = 0.0;
};
