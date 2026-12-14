#include "RealTarget.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "../Math/RealMaterialDataAsset.h"
#include "../Math/Utils.h"
#include "../Math/RealSolver.h"

ARealTarget::ARealTarget()
{
	PrimaryActorTick.bCanEverTick = false;

	InstancedStaticMesh = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Instanced Static Mesh"));
	InstancedStaticMesh->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    InstancedStaticMesh->SetCollisionObjectType(ECC_WorldStatic);
    InstancedStaticMesh->SetCollisionResponseToAllChannels(ECR_Ignore);
    InstancedStaticMesh->SetCollisionResponseToChannel(ECC_GameTraceChannel1, ECR_Overlap); // Projectile
	InstancedStaticMesh->SetCanEverAffectNavigation(false);
	InstancedStaticMesh->SetGenerateOverlapEvents(true);
	InstancedStaticMesh->bMultiBodyOverlap = true;
	RootComponent = InstancedStaticMesh;
}

void ARealTarget::BeginPlay()
{
	Super::BeginPlay();
	
	if (Material)
	{
		constexpr double ProjectileShapeFactor = 1.15; // Assume that every projectile has this nose shape (ogive)
		RigidResistance = FRealSolver::CalcRigidResistance(Material->YieldStrength, Material->YoungModulus, ProjectileShapeFactor);
		DeformableResistance = FRealSolver::CalcDeformableResistance(Material->YieldStrength, Material->YoungModulus);
		
		InitialInstanceHP = RigidResistance * Math::InstanceVol; // energy needed to remove the whole cell
		InstanceDestroyThreshold = 0.01 * InitialInstanceHP; // 1% of normal HP
		
		InstancesHP.Init(InitialInstanceHP, Dimensions.X * Dimensions.Y * Dimensions.Z);
	}
}

void ARealTarget::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (Dimensions == LastDimensions && InstancedStaticMesh->GetInstanceCount() > 0)
		return;

	LastDimensions = Dimensions;

	InstancedStaticMesh->ClearInstances();

	if (!ElementStaticMesh)
		return;

	InstancedStaticMesh->SetStaticMesh(ElementStaticMesh);

	for (int32 x = 0; x < Dimensions.X; ++x)
	{
		for (int32 y = 0; y < Dimensions.Y; ++y)
		{
			for (int32 z = 0; z < Dimensions.Z; ++z)
			{
				const FVector RelativeLocation(
					x - (Dimensions.X - 1) * 0.5f,
					y - (Dimensions.Y - 1) * 0.5f,
					z - (Dimensions.Z - 1) * 0.5f
				);

				FTransform InstanceTransform(RelativeLocation);

				InstancedStaticMesh->AddInstance(InstanceTransform);
			}
		}
	}
}

void ARealTarget::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

const URealMaterialDataAsset* ARealTarget::GetMaterial() const
{
	return Material;
}

const double ARealTarget::GetRigidResistance()
{
	return RigidResistance;
}

const double ARealTarget::GetDeformableResistance()
{
	return DeformableResistance;
}

const double ARealTarget::GetDensity()
{
	if (!Material)
		return 0.0;
	
	return Material->Density;
}

TOptional<double> ARealTarget::GetInstanceHP(const int32 Index)
{
	if (!InstancesHP.IsValidIndex(Index))
		return NullOpt;
	
	return InstancesHP[Index];
}

double ARealTarget::GetInitialInstanceHP() const
{
	return InitialInstanceHP;
}

TOptional<FTransform> ARealTarget::GetInstanceTransform(const int32 Index)
{
	if (!InstancedStaticMesh || !InstancedStaticMesh->IsValidInstance(Index))
		return NullOpt;
	
	FTransform Transform{};
	if (InstancedStaticMesh->GetInstanceTransform(Index, Transform, true))
		return Transform;
	
	return NullOpt;
}

void ARealTarget::UpdateInstanceState(const int32 Index, const double NewHP)
{
	if (!InstancesHP.IsValidIndex(Index) || !InstancedStaticMesh || !InstancedStaticMesh->IsValidInstance(Index))
		return;
	
	if (NewHP <= InstanceDestroyThreshold)
	{
		InstancesHP[Index] = 0.0;
		FTransform Transform{};
		InstancedStaticMesh->GetInstanceTransform(Index, Transform);
		Transform.SetScale3D(FVector::Zero());
		InstancedStaticMesh->UpdateInstanceTransform(Index, Transform, false, true, true);
	}
	else
		InstancesHP[Index] = NewHP;
}

void ARealTarget::SetMaterial(const URealMaterialDataAsset* NewMaterial)
{
	Material = NewMaterial;
}

void ARealTarget::SetDimensions(const FIntVector& NewDimensions)
{
	Dimensions = NewDimensions;
}

void ARealTarget::SetElementStaticMesh(UStaticMesh* NewMesh)
{
	ElementStaticMesh = NewMesh;
}

const FIntVector& ARealTarget::GetDimensions() const
{
	return Dimensions;
}

int32 ARealTarget::GetInstanceCount() const
{
	return InstancesHP.Num();
}

int32 ARealTarget::GetDestroyedInstanceCount() const
{
	int32 Count = 0;
	for (const double HP : InstancesHP)
	{
		if (HP <= 0.0)
			++Count;
	}
	return Count;
}
