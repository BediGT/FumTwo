// Validation against experiments: shots from a published data set are repeated in the simulation
// and compared with the measured penetration depths and with the analytic model.
//
// Data: Piekutowski et al. (1999), as given in Rosenberg & Dekel, "Terminal Ballistics" (2012),
// Table 3.1 (p. 47) and Section 3.2 (pp. 57-58):
//   - L/D = 10 steel rods with 3CRH ogive nose, rigid in the whole velocity range,
//   - thick (semi-infinite) 6061-T651 aluminum targets, Yt = 0.42 GPa, E = 69 GPa,
//   - AerMet 100 rods, Yp = 1.72 GPa (Section 3.9, p. 107; predicted deformation onset 1.98 km/s).
// Effective length Leff = 66 mm follows from the book relation P/Leff = 2.12 V0^2 and from
// "penetration of nearly 7.0 Leff at 1.82 km/s" (p. 66). Table 3.1 gives no rod diameter, so
// D = 7.11 mm is taken from the similar ogive steel rods of Forrestal et al. (1992), p. 86.
// In the rigid model the depth does not depend on D (energy and resistance both scale with D^2),
// D only changes how the rod covers the 1 cm cells.
//
// Results are also saved to Saved/Tests/Validation_Piekutowski1999.csv.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "UObject/StrongObjectPtr.h"
#include "RealTestWorld.h"
#include "../../Math/RealSolver.h"
#include "../../Math/RealMaterialDataAsset.h"
#include "../../Weapons/ProjectileProfileDataAsset.h"

#if WITH_DEV_AUTOMATION_TESTS

#define FUMTWO_VALIDATION_TEST_FLAGS (EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace RosenbergValidationTests
{
	struct FMeasuredShot
	{
		double SpeedMs;
		double DepthMm;
	};

	// Table 3.1: impact velocity and measured penetration depth
	const FMeasuredShot Piekutowski1999[] =
	{
		{  570.0,  55.0 }, {  679.0,  72.0 }, {  821.0, 102.0 }, {  966.0, 140.0 },
		{ 1076.0, 160.0 }, { 1147.0, 190.0 }, { 1255.0, 229.0 }, { 1348.0, 254.0 },
		{ 1538.0, 332.0 }, { 1654.0, 389.0 }, { 1786.0, 452.0 }, { 1817.0, 462.0 },
	};

	// Below this speed the free impact face lowers the resistance ("entrance phase", p. 48),
	// so the constant-resistance model underestimates the depth; these shots are only reported
	constexpr double EntrancePhaseSpeedMs = 800.0;

	constexpr double RodDiameter = 7.11e-3;    // m
	constexpr double RodEffectiveLength = 0.066; // m
	constexpr double OgiveShapeFactor = 1.15;  // 3CRH ogive, eq. 3.9 (same value as in ARealTarget)

	constexpr double ModelTolerance = 0.05;      // simulation vs analytic model (implementation check)
	constexpr double ExperimentTolerance = 0.15; // simulation vs measurement, outside the entrance phase

	TStrongObjectPtr<URealMaterialDataAsset> MakeMaterial(const double YieldStrength, const double YoungModulus, const double Density)
	{
		TStrongObjectPtr<URealMaterialDataAsset> Material(NewObject<URealMaterialDataAsset>());
		Material->YieldStrength = YieldStrength;
		Material->YoungModulus = YoungModulus;
		Material->Density = Density;
		return Material;
	}

	TStrongObjectPtr<UProjectileProfileDataAsset> MakeRodProfile()
	{
		TStrongObjectPtr<UProjectileProfileDataAsset> Profile(NewObject<UProjectileProfileDataAsset>());
		Profile->EffectiveLength = RodEffectiveLength;
		Profile->Caliber = RodDiameter;
		Profile->AerodynamicCoefficient = 0.0; // laboratory shots from a short distance, no drag
		Profile->CrossArea = DOUBLE_PI * FMath::Square(0.5 * RodDiameter);
		return Profile;
	}
}

using namespace RosenbergValidationTests;

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealValidationPiekutowski1999,
	"FumTwo.Functional.Validation.Piekutowski1999_OgiveRods_Al6061", FUMTWO_VALIDATION_TEST_FLAGS)

bool FRealValidationPiekutowski1999::RunTest(const FString& Parameters)
{
	// AerMet 100 rod (E and density: typical values for this steel) and 6061-T651 target (density: typical value)
	const TStrongObjectPtr<URealMaterialDataAsset> RodMaterial = MakeMaterial(1.72e9, 194e9, 7890.0);
	const TStrongObjectPtr<URealMaterialDataAsset> TargetMaterial = MakeMaterial(0.42e9, 69e9, 2700.0);
	const TStrongObjectPtr<UProjectileProfileDataAsset> RodProfile = MakeRodProfile();

	// Analytic rigid-rod model, eq. 3.8a: P = rho_p * Leff * V^2 / (2 * Rt)
	const double Rt = FRealSolver::CalcRigidResistance(TargetMaterial->YieldStrength, TargetMaterial->YoungModulus, OgiveShapeFactor);
	AddInfo(FString::Printf(TEXT("Rt = %.3f GPa (book: 1.87 GPa)"), Rt * 1e-9));

	FString Csv = TEXT("SpeedMs;MeasuredMm;ModelMm;SimulatedMm;SimVsModelPct;SimVsMeasuredPct;ModelVsMeasuredPct;Outcome\n");

	for (const FMeasuredShot& Shot : Piekutowski1999)
	{
		FRealShotSetup Setup;
		Setup.ProfileName = TEXT("Rod_D7.11_Leff66_3CRH");
		Setup.ProjectileMaterialName = TEXT("AerMet100");
		Setup.TargetMaterialName = TEXT("Al6061-T651");
		Setup.Profile = RodProfile.Get();
		Setup.ProjectileMaterial = RodMaterial.Get();
		Setup.TargetMaterial = TargetMaterial.Get();
		Setup.TargetDimensions = { 60, 4, 4 }; // 60 cm is deeper than the deepest shot (46 cm)
		Setup.SpeedMs = Shot.SpeedMs;

		const FRealShotResult Result = SimulateRealShot(Setup);
		const FString Name = FString::Printf(TEXT("Piekutowski1999_%.0f"), Shot.SpeedMs);
		if (!Result.bValid)
		{
			AddError(FString::Printf(TEXT("%s: shot not simulated, %s"), *Name, *Result.FailureReason));
			return false;
		}

		SaveRealShotResult(Name, Setup, Result);

		const double ModelMm = RodMaterial->Density * RodEffectiveLength * FMath::Square(Shot.SpeedMs) / (2.0 * Rt) * 1e3;
		const double SimulatedMm = Result.DepthCm * 10.0;
		const double SimVsModel = (SimulatedMm - ModelMm) / ModelMm;
		const double SimVsMeasured = (SimulatedMm - Shot.DepthMm) / Shot.DepthMm;
		const double ModelVsMeasured = (ModelMm - Shot.DepthMm) / Shot.DepthMm;

		AddInfo(FString::Printf(TEXT("V0 %4.0f m/s: measured %5.1f mm, model %5.1f mm, simulated %5.1f mm (vs model %+.1f %%, vs measured %+.1f %%)"),
			Shot.SpeedMs, Shot.DepthMm, ModelMm, SimulatedMm, SimVsModel * 100.0, SimVsMeasured * 100.0));

		Csv += FString::Printf(TEXT("%.0f;%.1f;%.2f;%.2f;%.2f;%.2f;%.2f;%s\n"),
			Shot.SpeedMs, Shot.DepthMm, ModelMm, SimulatedMm, SimVsModel * 100.0, SimVsMeasured * 100.0, ModelVsMeasured * 100.0,
			Result.bStoppedInside ? TEXT("stopped") : Result.bPerforated ? TEXT("perforated") : TEXT("other"));

		TestTrue(FString::Printf(TEXT("%s: rod stops inside the thick target"), *Name), Result.bStoppedInside);
		TestTrue(FString::Printf(TEXT("%s: simulation matches the model within %.0f %%"), *Name, ModelTolerance * 100.0),
			FMath::Abs(SimVsModel) <= ModelTolerance);

		if (Shot.SpeedMs >= EntrancePhaseSpeedMs)
		{
			TestTrue(FString::Printf(TEXT("%s: simulation matches the measurement within %.0f %%"), *Name, ExperimentTolerance * 100.0),
				FMath::Abs(SimVsMeasured) <= ExperimentTolerance);
		}
	}

	const FString FilePath = FPaths::ProjectSavedDir() / TEXT("Tests") / TEXT("Validation_Piekutowski1999.csv");
	FFileHelper::SaveStringToFile(Csv, *FilePath);
	return true;
}

#endif
