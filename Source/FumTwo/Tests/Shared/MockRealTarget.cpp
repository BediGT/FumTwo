// Test double for IRealTargetInterface used by automation tests (Source/FumTwo/Tests).

#include "MockRealTarget.h"
#include "../../Math/RealMaterialDataAsset.h"
#include "../../Math/RealSolver.h"
#include "../../Math/Utils.h"

void UMockRealTarget::Init(const URealMaterialDataAsset* InMaterial, const TArray<FTransform>& InCellTransforms)
{
	Material = InMaterial;
	CellTransforms = InCellTransforms;

	if (!Material)
		return;

	constexpr double ProjectileShapeFactor = 1.15; // same as ARealTarget (ogive)
	RigidResistance = FRealSolver::CalcRigidResistance(Material->YieldStrength, Material->YoungModulus, ProjectileShapeFactor);
	DeformableResistance = FRealSolver::CalcDeformableResistance(Material->YieldStrength, Material->YoungModulus);
	InitialInstanceHP = RigidResistance * Math::InstanceVol;
	InstanceDestroyThreshold = 0.01 * InitialInstanceHP;

	CellsHP.Init(InitialInstanceHP, CellTransforms.Num());
}

const URealMaterialDataAsset* UMockRealTarget::GetMaterial() const
{
	return Material;
}

const double UMockRealTarget::GetRigidResistance()
{
	return RigidResistance;
}

const double UMockRealTarget::GetDeformableResistance()
{
	return DeformableResistance;
}

const double UMockRealTarget::GetDensity()
{
	return Material ? Material->Density : 0.0;
}

TOptional<double> UMockRealTarget::GetInstanceHP(const int32 Index)
{
	if (!CellsHP.IsValidIndex(Index))
		return NullOpt;

	return CellsHP[Index];
}

double UMockRealTarget::GetInitialInstanceHP() const
{
	return InitialInstanceHP;
}

TOptional<FTransform> UMockRealTarget::GetInstanceTransform(const int32 Index)
{
	if (!CellTransforms.IsValidIndex(Index))
		return NullOpt;

	return CellTransforms[Index];
}

void UMockRealTarget::UpdateInstanceState(const int32 Index, const double NewHP)
{
	if (!CellsHP.IsValidIndex(Index))
		return;

	CellsHP[Index] = (NewHP <= InstanceDestroyThreshold) ? 0.0 : NewHP; // same rule as ARealTarget
}
