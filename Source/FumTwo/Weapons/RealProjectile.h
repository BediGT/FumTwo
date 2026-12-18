// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Projectile.h"
#include "RealProjectileInterface.h"
#include "RealProjectile.generated.h"

class IRealTargetInterface;
class UProjectileMovementComponent;
class UStaticMeshComponent;

UCLASS()
class FUMTWO_API ARealProjectile : public AProjectile, public IRealProjectileInterface
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Projectile Properties")
	double EffectiveLength = 0.0184;
	
	UPROPERTY(EditAnywhere, Category = "Projectile Properties")
	double Caliber = 0.00762;
	
	UPROPERTY(EditAnywhere, Category = "Projectile Properties")
	double AerodynamicCoefficient = 0.3;
	
	UPROPERTY(EditAnywhere, Category = "Projectile Properties")
	TObjectPtr<URealMaterialDataAsset> Material{};
	
	double Length{};
	
	TArray<TPair<TWeakInterfacePtr<IRealTargetInterface>, FHitResult>> OverlapResults{};
	
	TArray<TPair<TWeakObjectPtr<AActor>, FHitResult>> DamageableOverlaps{};
	TSet<TWeakObjectPtr<AActor>> DamagedActors{};
	TWeakObjectPtr<AActor> InsideTarget{};

	FVector LastPosition{};
	FString CsvData{};

public:
	static bool bDrawLine;
	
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

	virtual const URealMaterialDataAsset* GetMaterial() const override;
	virtual const FVector GetProjVelocity() const override;
	virtual void SetVelocity(const FVector& NewVelocity) const override;
	virtual double GetLength() const override;
	virtual FVector GetLocation() const override;

	// Setup (call before BeginPlay, e.g. between SpawnActorDeferred and FinishSpawning)
	void SetProjectileProperties(double NewEffectiveLength, double NewCaliber, double NewAerodynamicCoefficient);
	void SetMaterial(URealMaterialDataAsset* NewMaterial);
	
private:
	void UpdateProjectile(float DeltaTime);
	void ResolveOverlaps();
	bool IsRicochet(IRealTargetInterface* Target, const FVector& ImpactNormal, const FVector& Velocity) const;
	void DrawPath();
	double GetMass() const;
	double GetCrossArea() const;
	
};
