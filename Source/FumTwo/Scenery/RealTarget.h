#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "../Interfaces/RealTargetInterface.h"
#include "RealTarget.generated.h"

class UStaticMesh;
class UInstancedStaticMeshComponent;
class URealMaterialDataAsset;

UCLASS()
class FUMTWO_API ARealTarget : public AActor, public IRealTargetInterface
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, Category = "Meshes")
	TObjectPtr<UInstancedStaticMeshComponent> InstancedStaticMesh = nullptr;

	UPROPERTY(EditAnywhere, Category = "Meshes")
	TObjectPtr<UStaticMesh> ElementStaticMesh = nullptr;

	UPROPERTY(EditAnywhere, Category = "Meshes")
	FIntVector Dimensions{ 5, 50, 50 };

	UPROPERTY(EditAnywhere, Category = "Physical Properties")
	const URealMaterialDataAsset* Material{};
	
	FIntVector LastDimensions{ 0, 0, 0};
	
	double RigidResistance{};
	double DeformableResistance{};
	TArray<double> InstancesHP{};
	
public:	
	ARealTarget();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

public:	
	virtual void Tick(float DeltaTime) override;

	virtual const URealMaterialDataAsset* GetMaterial() const override;
	virtual const double GetRigidResistance() override;
	virtual const double GetDeformableResistance() override;
	virtual double ApplyDamageToInstance(const double KineticEnergy, const int32 Index, const FVector& ProjLocation, const FVector& ProjDir, const double ProjRadius) override;
	virtual TOptional<double> GetInstanceHP(const int32 Index) override;
	virtual TOptional<FTransform> GetInstanceTransform(const int32 Index) override;
	virtual void UpdateInstanceState(const int32 Index, const double NewHP) override;
};
