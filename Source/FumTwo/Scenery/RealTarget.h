#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RealTargetInterface.h"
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
	double InitialInstanceHP{};
	double InstanceDestroyThreshold{};
	
public:	
	ARealTarget();

protected:
	virtual void BeginPlay() override;

public:	
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void Tick(float DeltaTime) override;

	virtual const URealMaterialDataAsset* GetMaterial() const override;
	virtual const double GetRigidResistance() override;
	virtual const double GetDeformableResistance() override;
	virtual const double GetDensity() override;
	virtual TOptional<double> GetInstanceHP(const int32 Index) override;
	virtual double GetInitialInstanceHP() const override;
	virtual TOptional<FTransform> GetInstanceTransform(const int32 Index) override;
	virtual void UpdateInstanceState(const int32 Index, const double NewHP) override;

	// Setup (call before BeginPlay, e.g. between SpawnActorDeferred and FinishSpawning)
	void SetMaterial(const URealMaterialDataAsset* NewMaterial);
	void SetDimensions(const FIntVector& NewDimensions);
	void SetElementStaticMesh(UStaticMesh* NewMesh);

	const FIntVector& GetDimensions() const;
	int32 GetInstanceCount() const;
	int32 GetDestroyedInstanceCount() const;
};
