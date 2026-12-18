// Helpers for functional tests of the Real ballistics system.
// A standalone game world (no map, no rendering) is ticked manually with a fixed time step,
// so every shot is repeatable and does not depend on the frame rate.
// Materials come from Content, so the tests use the same data as the game; projectile shapes are set in code.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

class UWorld;
class ARealTarget;
class ARealProjectile;
class URealMaterialDataAsset;

// Projectile shape set on ARealProjectile (SI units)
struct FRealProjectileShape
{
	double EffectiveLength = 0.0; // m
	double Caliber = 0.0;         // m
	double AerodynamicCoefficient = 0.0;
};

// Shapes of the game's ammunition presets
namespace RealTestProjectiles
{
	inline const FRealProjectileShape Nato762x51{ 0.0184, 0.00762, 0.3 };
	inline const FRealProjectileShape Bmg50AP{ 0.06, 0.0127, 0.35 };
	inline const FRealProjectileShape Luger9mm{ 0.0111, 0.009, 0.25 };
}

namespace RealTestAssets
{
	// Name of the asset only, e.g. "DA_SoftSteel"
	URealMaterialDataAsset* LoadMaterial(const FString& Name);

	// Cell mesh of the target, loaded before any test world exists
	bool PreloadCommonAssets();
}

class FRealTestWorld
{
public:
	explicit FRealTestWorld(double InTimeStep = 1.0 / 60.0);
	~FRealTestWorld();

	FRealTestWorld(const FRealTestWorld&) = delete;
	FRealTestWorld& operator=(const FRealTestWorld&) = delete;

	bool IsValid() const { return World != nullptr; }
	UWorld* GetWorld() const { return World; }
	double GetTimeStep() const { return TimeStep; }

	// Target made of 1 cm cells, centered at Location, not rotated
	ARealTarget* SpawnTarget(URealMaterialDataAsset* Material, const FIntVector& Dimensions, const FVector& Location);

	// ARealProjectile with the given shape and material, VelocityMs in m/s
	ARealProjectile* SpawnProjectile(const FRealProjectileShape& Shape, URealMaterialDataAsset* Material, const FVector& Location, const FVector& VelocityMs);

	// Advances the world by the given number of time steps
	void Step(int32 Count = 1);

private:
	UWorld* World = nullptr;
	double TimeStep = 1.0 / 60.0;
};

// One shot into a new target. The target is centered at the origin, its front face looks at -X
struct FRealShotSetup
{
	FString ProfileName;
	FRealProjectileShape Shape;
	FString ProjectileMaterialName;
	FString TargetMaterialName;

	// Optional objects created in code (e.g. materials from a paper); when set, used instead of the names above
	URealMaterialDataAsset* ProjectileMaterial = nullptr;
	URealMaterialDataAsset* TargetMaterial = nullptr;

	FIntVector TargetDimensions{ 10, 20, 20 }; // X = thickness along the shot (cm)
	double SpeedMs = 800.0;
	double AngleDeg = 0.0;                     // angle between the shot and the target normal
	double TimeStep = 1.0 / 60.0;              // s
	double MaxTime = 1.0;                      // s

	FString Describe() const;
};

// At game speeds the projectile crosses the whole target within one tick, so the outcome
// is read from the projectile state after each tick and the depth from the damaged cells
struct FRealShotResult
{
	bool bValid = false;          // world and assets were created
	FString FailureReason;        // why the shot could not be simulated (when bValid is false)
	bool bHitTarget = false;      // target damaged or projectile stopped / ricocheted
	bool bStoppedInside = false;
	bool bPerforated = false;
	bool bRicocheted = false;
	bool bTimedOut = false;
	double ImpactSpeedMs = 0.0;   // speed before the tick in which the projectile reached the target
	double DepthCm = 0.0;         // depth of the removed material along the target normal (0..thickness)
	double ExitSpeedMs = 0.0;     // speed after perforation or ricochet
	double RemovedEnergyJ = 0.0;  // sum of HP removed from all cells
	int32 DamagedCells = 0;
	int32 DestroyedCells = 0;
	int32 Steps = 0;

	FString Describe() const;
};

FRealShotResult SimulateRealShot(const FRealShotSetup& Setup);

// Appends one row to Saved/Tests/RealFunctionalShots.csv
void SaveRealShotResult(const FString& TestName, const FRealShotSetup& Setup, const FRealShotResult& Result);

#endif
