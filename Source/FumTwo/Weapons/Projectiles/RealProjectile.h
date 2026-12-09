// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Projectile.h"
#include "../../Interfaces/RealProjectileInterface.h"
#include "RealProjectile.generated.h"

class IRealTargetInterface;
class UProjectileMovementComponent;
class UStaticMeshComponent;
class UProjectileProfileDataAsset;

UCLASS()
class FUMTWO_API ARealProjectile : public AProjectile, public IRealProjectileInterface
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Projectile Properties")
	const TObjectPtr<UProjectileProfileDataAsset> Profile{};
	
	UPROPERTY(EditAnywhere, Category = "Projectile Properties")
	const TObjectPtr<URealMaterialDataAsset> Material{};
	
	double Length{};
	
	TArray<TPair<TWeakInterfacePtr<IRealTargetInterface>, FHitResult>> OverlapResults{};

	UPROPERTY(EditAnywhere, Category = "Debug Options")
	bool bDrawPath = false;

	FVector LastPosition{};
	FString CsvData{};

public:	
	ARealProjectile();

protected:
	virtual void BeginPlay() override;

public:
	virtual void Tick(float DeltaTime) override;
	
	virtual void OnOverlapBegin(
		UPrimitiveComponent* OverlappedComp,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& OverlapResult
	) override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual const UProjectileProfileDataAsset* GetProfile() const override;
	virtual const URealMaterialDataAsset* GetMaterial() const override;
	virtual const FVector GetProjVelocity() const override;
	virtual void SetVelocity(const FVector& NewVelocity) const override;
	virtual double GetLength() const override;
	virtual FVector GetLocation() const override;
	
private:
	void UpdateProjectile(float DeltaTime);
	void UpdatePenetrationPotential();
	void DrawPath();
	double GetMass() const;
	
	static bool IsRicochetPossible(FVector ImpactNormal, FVector ProjDir, const double ProjDensity, const double ProjSpeedSquared, const double Resistance, const double PenetrationSpeed = 0.0);
};
