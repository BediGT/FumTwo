// Functional tests of the Real ballistics system: whole shots simulated in a standalone world
// with real assets (BP_RealProjectile, material and profile DataAssets).
// Each shot is also saved to Saved/Tests/RealFunctionalShots.csv.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "../Shared/RealTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#define FUMTWO_FUNCTIONAL_TEST_FLAGS (EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace RealBallisticsTests
{
	FRealShotSetup MakeSetup(
		const TCHAR* ProfileName,
		const FRealProjectileShape& Shape,
		const TCHAR* ProjectileMaterial,
		const TCHAR* TargetMaterial,
		const FIntVector& TargetDimensions,
		const double SpeedMs,
		const double AngleDeg = 0.0,
		const double TimeStep = 1.0 / 60.0)
	{
		FRealShotSetup Setup;
		Setup.ProfileName = ProfileName;
		Setup.Shape = Shape;
		Setup.ProjectileMaterialName = ProjectileMaterial;
		Setup.TargetMaterialName = TargetMaterial;
		Setup.TargetDimensions = TargetDimensions;
		Setup.SpeedMs = SpeedMs;
		Setup.AngleDeg = AngleDeg;
		Setup.TimeStep = TimeStep;
		return Setup;
	}

	// Simulates the shot, logs and saves it. Returns false if the world or assets could not be created
	bool RunShot(FAutomationTestBase& Test, const FString& Name, const FRealShotSetup& Setup, FRealShotResult& OutResult)
	{
		OutResult = SimulateRealShot(Setup);
		if (!OutResult.bValid)
		{
			Test.AddError(FString::Printf(TEXT("%s: shot not simulated, %s"), *Name, *OutResult.FailureReason));
			return false;
		}

		Test.AddInfo(FString::Printf(TEXT("%s: %s -> %s"), *Name, *Setup.Describe(), *OutResult.Describe()));
		SaveRealShotResult(Name, Setup, OutResult);
		return true;
	}

	// 7.62x51 with lead core into thick soft steel: has to stop inside
	FRealShotSetup ThickSteelShot(const double TimeStep = 1.0 / 60.0)
	{
		return MakeSetup(TEXT("DA_762x51_NATO"), RealTestProjectiles::Nato762x51, TEXT("DA_Lead"), TEXT("DA_SoftSteel_ASTM_A36"), { 30, 20, 20 }, 840.0, 0.0, TimeStep);
	}
}

// --- Penetration -------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealFunctionalPenetrationThickTarget,
	"FumTwo.Functional.Penetration.StopsInsideThickTarget", FUMTWO_FUNCTIONAL_TEST_FLAGS)

bool FRealFunctionalPenetrationThickTarget::RunTest(const FString& Parameters)
{
	using namespace RealBallisticsTests;
	const FRealShotSetup Setup = ThickSteelShot();
	FRealShotResult Result;
	if (!RunShot(*this, TEXT("ThickTarget"), Setup, Result))
		return false;

	TestTrue(TEXT("Hits the target"), Result.bHitTarget);
	TestTrue(TEXT("Stops inside"), Result.bStoppedInside);
	TestFalse(TEXT("No perforation"), Result.bPerforated);
	TestFalse(TEXT("No ricochet at normal incidence"), Result.bRicocheted);
	TestTrue(TEXT("Depth is positive"), Result.DepthCm > 0.0);
	TestTrue(TEXT("Depth is less than the thickness"), Result.DepthCm < Setup.TargetDimensions.X);
	TestTrue(TEXT("Some cells damaged"), Result.DamagedCells > 0);
	return true;
}

// --- Perforation -------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealFunctionalPerforationThinPlate,
	"FumTwo.Functional.Perforation.ThinPlate", FUMTWO_FUNCTIONAL_TEST_FLAGS)

bool FRealFunctionalPerforationThinPlate::RunTest(const FString& Parameters)
{
	using namespace RealBallisticsTests;
	const FRealShotSetup Setup = MakeSetup(TEXT("DA_50_BMG_AP"), RealTestProjectiles::Bmg50AP, TEXT("DA_Tungsten_WHA"), TEXT("DA_Aluminium_6061-T6"), { 1, 20, 20 }, 880.0);
	FRealShotResult Result;
	if (!RunShot(*this, TEXT("ThinPlate"), Setup, Result))
		return false;

	TestTrue(TEXT("Hits the target"), Result.bHitTarget);
	TestTrue(TEXT("Perforates the plate"), Result.bPerforated);
	TestTrue(TEXT("Exit speed is positive"), Result.ExitSpeedMs > 0.0);
	TestTrue(TEXT("Exit speed is lower than impact speed"), Result.ExitSpeedMs < Result.ImpactSpeedMs);
	TestTrue(TEXT("Some cells damaged"), Result.DamagedCells > 0);
	return true;
}

// --- Ricochet ----------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealFunctionalRicochetGrazingAngle,
	"FumTwo.Functional.Ricochet.GrazingAngle", FUMTWO_FUNCTIONAL_TEST_FLAGS)

bool FRealFunctionalRicochetGrazingAngle::RunTest(const FString& Parameters)
{
	using namespace RealBallisticsTests;
	const FRealShotSetup Setup = MakeSetup(TEXT("DA_9mm_Luger"), RealTestProjectiles::Luger9mm, TEXT("DA_Lead"), TEXT("DA_HardSteel_Armox_500T"), { 5, 40, 40 }, 360.0, 75.0);
	FRealShotResult Result;
	if (!RunShot(*this, TEXT("GrazingRicochet"), Setup, Result))
		return false;

	TestTrue(TEXT("Hits the target"), Result.bHitTarget);
	TestTrue(TEXT("Ricochets"), Result.bRicocheted);
	TestFalse(TEXT("No perforation"), Result.bPerforated);
	TestTrue(TEXT("Keeps some speed after ricochet"), Result.ExitSpeedMs > 0.0);
	return true;
}

// --- Comparisons -------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealFunctionalHarderCoreGoesDeeper,
	"FumTwo.Functional.Comparison.HarderCoreGoesDeeper", FUMTWO_FUNCTIONAL_TEST_FLAGS)

bool FRealFunctionalHarderCoreGoesDeeper::RunTest(const FString& Parameters)
{
	using namespace RealBallisticsTests;
	FRealShotResult Lead, Tungsten;
	if (!RunShot(*this, TEXT("CoreLead"), MakeSetup(TEXT("DA_762x51_NATO"), RealTestProjectiles::Nato762x51, TEXT("DA_Lead"), TEXT("DA_SoftSteel_ASTM_A36"), { 30, 20, 20 }, 840.0), Lead) ||
		!RunShot(*this, TEXT("CoreTungsten"), MakeSetup(TEXT("DA_762x51_NATO"), RealTestProjectiles::Nato762x51, TEXT("DA_Tungsten_WHA"), TEXT("DA_SoftSteel_ASTM_A36"), { 30, 20, 20 }, 840.0), Tungsten))
		return false;

	TestTrue(TEXT("Tungsten core goes deeper than lead core"), Tungsten.DepthCm > Lead.DepthCm);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealFunctionalFasterGoesDeeper,
	"FumTwo.Functional.Comparison.FasterGoesDeeper", FUMTWO_FUNCTIONAL_TEST_FLAGS)

bool FRealFunctionalFasterGoesDeeper::RunTest(const FString& Parameters)
{
	using namespace RealBallisticsTests;
	FRealShotResult Slow, Fast;
	if (!RunShot(*this, TEXT("Speed500"), MakeSetup(TEXT("DA_762x51_NATO"), RealTestProjectiles::Nato762x51, TEXT("DA_Tungsten_WHA"), TEXT("DA_Aluminium_6061-T6"), { 40, 20, 20 }, 500.0), Slow) ||
		!RunShot(*this, TEXT("Speed800"), MakeSetup(TEXT("DA_762x51_NATO"), RealTestProjectiles::Nato762x51, TEXT("DA_Tungsten_WHA"), TEXT("DA_Aluminium_6061-T6"), { 40, 20, 20 }, 800.0), Fast))
		return false;

	TestTrue(TEXT("Both stop inside"), Slow.bStoppedInside && Fast.bStoppedInside);
	TestTrue(TEXT("Faster projectile goes deeper"), Fast.DepthCm > Slow.DepthCm);
	return true;
}

// --- Simulation properties ---------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealFunctionalDeterminism,
	"FumTwo.Functional.Simulation.SameShotSameResult", FUMTWO_FUNCTIONAL_TEST_FLAGS)

bool FRealFunctionalDeterminism::RunTest(const FString& Parameters)
{
	using namespace RealBallisticsTests;
	FRealShotResult First, Second;
	if (!RunShot(*this, TEXT("Determinism1"), ThickSteelShot(), First) ||
		!RunShot(*this, TEXT("Determinism2"), ThickSteelShot(), Second))
		return false;

	TestEqual(TEXT("Same depth"), Second.DepthCm, First.DepthCm);
	TestEqual(TEXT("Same damaged cells"), Second.DamagedCells, First.DamagedCells);
	TestEqual(TEXT("Same removed energy"), Second.RemovedEnergyJ, First.RemovedEnergyJ);
	TestEqual(TEXT("Same number of steps"), Second.Steps, First.Steps);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealFunctionalTimeStepSensitivity,
	"FumTwo.Functional.Simulation.TimeStepSensitivity", FUMTWO_FUNCTIONAL_TEST_FLAGS)

bool FRealFunctionalTimeStepSensitivity::RunTest(const FString& Parameters)
{
	using namespace RealBallisticsTests;
	// Game-like step (60 FPS) against a 10x smaller step; the difference is reported, the limit is only a sanity check
	FRealShotResult Game, Fine;
	if (!RunShot(*this, TEXT("TimeStep60"), MakeSetup(TEXT("DA_762x51_NATO"), RealTestProjectiles::Nato762x51, TEXT("DA_Tungsten_WHA"), TEXT("DA_Aluminium_6061-T6"), { 40, 20, 20 }, 800.0, 0.0, 1.0 / 60.0), Game) ||
		!RunShot(*this, TEXT("TimeStep600"), MakeSetup(TEXT("DA_762x51_NATO"), RealTestProjectiles::Nato762x51, TEXT("DA_Tungsten_WHA"), TEXT("DA_Aluminium_6061-T6"), { 40, 20, 20 }, 800.0, 0.0, 1.0 / 600.0), Fine))
		return false;

	TestTrue(TEXT("Both stop inside"), Game.bStoppedInside && Fine.bStoppedInside);
	if (Fine.DepthCm <= 0.0)
	{
		AddError(TEXT("Depth with the fine time step is zero"));
		return false;
	}

	const double RelativeDifference = FMath::Abs(Game.DepthCm - Fine.DepthCm) / Fine.DepthCm;
	AddInfo(FString::Printf(TEXT("Depth difference between 1/60 s and 1/600 s: %.1f %%"), RelativeDifference * 100.0));
	TestTrue(TEXT("Depth difference below 50 %"), RelativeDifference < 0.5);
	return true;
}

#endif
