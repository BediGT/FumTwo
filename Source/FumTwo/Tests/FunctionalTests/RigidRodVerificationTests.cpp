// Verification of the rigid-rod branch: whole shots simulated in the test world must give the same depth as the
// analytic model the code implements (Rosenberg & Dekel eq. 3.8a). This checks the implementation (cells, overlaps,
// time stepping), not the model itself. The comparison with measured depths is in Validation/Piekutowski1999ValidationTests.cpp.
// Shots and rods: Piekutowski et al. (1999), see Validation/Piekutowski1999Data.h.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "RealTestWorld.h"
#include "../Validation/Piekutowski1999Data.h"
#include "../../Math/RealSolver.h"

#if WITH_DEV_AUTOMATION_TESTS

#define FUMTWO_VERIFICATION_TEST_FLAGS (EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace RigidRodVerificationTests
{
	constexpr double ModelTolerance = 0.05; // simulation vs analytic model
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealVerificationRigidRod,
	"FumTwo.Functional.Verification.RigidRod_SimulationMatchesModel", FUMTWO_VERIFICATION_TEST_FLAGS)

bool FRealVerificationRigidRod::RunTest(const FString& Parameters)
{
	using namespace RigidRodVerificationTests;

	const TStrongObjectPtr<URealMaterialDataAsset> TargetMaterial = Piekutowski1999::MakeTargetMaterial();
	const double Rt = FRealSolver::CalcRigidResistance(TargetMaterial->YieldStrength, TargetMaterial->YoungModulus, Piekutowski1999::OgiveShapeFactor);

	for (const Piekutowski1999::FRodSeries& Series : Piekutowski1999::Series)
	{
		const TStrongObjectPtr<URealMaterialDataAsset> RodMaterial = Piekutowski1999::MakeMaterial(Series.YieldStrength, Series.YoungModulus, Series.Density);

		for (const Piekutowski1999::FShot& Shot : Series.RigidShots)
		{
			const double EffectiveLength = Piekutowski1999::CalcEffectiveLength(Shot.MassG, Series.Density);
			const TStrongObjectPtr<UProjectileProfileDataAsset> RodProfile = Piekutowski1999::MakeRodProfile(EffectiveLength);

			FRealShotSetup Setup;
			Setup.ProfileName = FString::Printf(TEXT("Rod_Leff%.1fmm"), EffectiveLength * 1e3);
			Setup.ProjectileMaterialName = Series.Name;
			Setup.TargetMaterialName = TEXT("Al6061-T6511");
			Setup.Profile = RodProfile.Get();
			Setup.ProjectileMaterial = RodMaterial.Get();
			Setup.TargetMaterial = TargetMaterial.Get();
			Setup.TargetDimensions = { 60, 4, 4 }; // 60 cm is deeper than the deepest shot (46 cm)
			Setup.SpeedMs = Shot.SpeedMs;

			const FString Name = FString::Printf(TEXT("Verification_%s_%.0f"), Series.Name, Shot.SpeedMs);
			const FRealShotResult Result = SimulateRealShot(Setup);
			if (!Result.bValid)
			{
				AddError(FString::Printf(TEXT("%s: shot not simulated, %s"), *Name, *Result.FailureReason));
				return false;
			}
			SaveRealShotResult(Name, Setup, Result);

			const double ModelMm = Piekutowski1999::CalcModelDepthMm(Series.Density, EffectiveLength, Shot.SpeedMs, Rt);
			const double SimulatedMm = Result.DepthCm * 10.0;
			const double SimVsModel = (SimulatedMm - ModelMm) / ModelMm;

			AddInfo(FString::Printf(TEXT("%s V0 %4.0f m/s: model %5.1f mm, simulated %5.1f mm (%+.1f %%)"),
				Series.Name, Shot.SpeedMs, ModelMm, SimulatedMm, SimVsModel * 100.0));

			TestTrue(FString::Printf(TEXT("%s: rod stops inside the thick target"), *Name), Result.bStoppedInside);
			TestTrue(FString::Printf(TEXT("%s: simulation matches the model within %.0f %%"), *Name, ModelTolerance * 100.0),
				FMath::Abs(SimVsModel) <= ModelTolerance);
		}
	}
	return true;
}

#endif
