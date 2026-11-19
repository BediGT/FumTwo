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
	
	double Resistance{};
	TArray<double> InstancesResistances{};
	
	static constexpr double InstanceSize = 0.01;
	
public:	
	ARealTarget();

protected:
	virtual void BeginPlay() override;
	virtual void OnConstruction(const FTransform& Transform) override;

public:	
	virtual void Tick(float DeltaTime) override;

	virtual const URealMaterialDataAsset* GetMaterial() const override;
	virtual const void OnImpact(const FVector& ImpactPoint, const FVector& ImpactDirection, double PenetrationDepthInCm, double Radius) override;
	virtual double ApplyDamageToInstance(const double PenetrationPotential, const int32 Index, const FVector& ProjLocation, const FVector& ProjDir, const double ProjRadius) override;
};
