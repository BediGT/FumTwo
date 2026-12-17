// Validation against experiments: the measured shots of Piekutowski et al. (1999) are repeated in the simulation
// and compared with the measured results. These tests do not decide pass/fail on accuracy: they report the
// differences (log and Saved/Tests/Validation_Piekutowski1999*.csv). An error is raised only when a shot cannot
// be simulated; large differences are reported as warnings.
// Data and sources: Piekutowski1999Data.h.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Piekutowski1999Data.h"
#include "../FunctionalTests/RealTestWorld.h"
#include "../../Math/RealSolver.h"

#if WITH_DEV_AUTOMATION_TESTS

#define FUMTWO_VALIDATION_TEST_FLAGS (EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace Piekutowski1999ValidationTests
{
	// Difference to the measurement above which a warning is reported (outside the entrance phase)
	constexpr double WarningDifference = 0.15;

	// Absolute relative differences of one series, for the summary
	struct FErrorStats
	{
		int32 Count = 0;
		double SumAbs = 0.0;
		double MaxAbs = 0.0;

		void Add(const double RelativeDifference)
		{
			++Count;
			SumAbs += FMath::Abs(RelativeDifference);
			MaxAbs = FMath::Max(MaxAbs, FMath::Abs(RelativeDifference));
		}

		FString Describe() const
		{
			return Count > 0
				? FString::Printf(TEXT("%d shots, mean |diff| %.1f %%, max |diff| %.1f %%"), Count, SumAbs / Count * 100.0, MaxAbs * 100.0)
				: TEXT("no shots");
		}
	};

	void SaveCsv(const FString& FileName, const FString& Text)
	{
		FFileHelper::SaveStringToFile(Text, *(FPaths::ProjectSavedDir() / TEXT("Tests") / FileName));
	}
}

// --- Penetration depth of rigid rods ------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealValidationPiekutowski1999Depth,
	"FumTwo.Validation.Piekutowski1999.RigidRodDepth", FUMTWO_VALIDATION_TEST_FLAGS)

bool FRealValidationPiekutowski1999Depth::RunTest(const FString& Parameters)
{
	using namespace Piekutowski1999ValidationTests;

	const TStrongObjectPtr<URealMaterialDataAsset> TargetMaterial = Piekutowski1999::MakeTargetMaterial();
	const double Rt = FRealSolver::CalcRigidResistance(TargetMaterial->YieldStrength, TargetMaterial->YoungModulus, Piekutowski1999::OgiveShapeFactor);
	AddInfo(FString::Printf(TEXT("Rt = %.3f GPa (Rosenberg & Dekel: 1.87 GPa)"), Rt * 1e-9));

	FString Csv = TEXT("Series;Shot;SpeedMs;MassG;LeffMm;MeasuredMm;ModelMm;SimulatedMm;SimVsMeasuredPct;ModelVsMeasuredPct;EntrancePhase;CurvedChannel;Outcome\n");

	for (const Piekutowski1999::FRodSeries& Series : Piekutowski1999::Series)
	{
		const TStrongObjectPtr<URealMaterialDataAsset> RodMaterial = Piekutowski1999::MakeMaterial(Series.YieldStrength, Series.YoungModulus, Series.Density);
		FErrorStats AboveEntrance, AllShots;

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

			const FString Name = FString::Printf(TEXT("%s shot %s (%.0f m/s)"), Series.Name, Shot.ShotNumber, Shot.SpeedMs);
			const FRealShotResult Result = SimulateRealShot(Setup);
			if (!Result.bValid)
			{
				AddError(FString::Printf(TEXT("%s: shot not simulated, %s"), *Name, *Result.FailureReason));
				return false;
			}

			const double ModelMm = Piekutowski1999::CalcModelDepthMm(Series.Density, EffectiveLength, Shot.SpeedMs, Rt);
			const double SimulatedMm = Result.DepthCm * 10.0;
			const double SimVsMeasured = (SimulatedMm - Shot.DepthMm) / Shot.DepthMm;
			const double ModelVsMeasured = (ModelMm - Shot.DepthMm) / Shot.DepthMm;
			const bool bEntrancePhase = Shot.SpeedMs < Piekutowski1999::EntrancePhaseSpeedMs;

			AllShots.Add(SimVsMeasured);
			if (!bEntrancePhase)
				AboveEntrance.Add(SimVsMeasured);

			AddInfo(FString::Printf(TEXT("%s: measured %5.1f mm, model %5.1f mm, simulated %5.1f mm (vs measured %+.1f %%)%s%s"),
				*Name, Shot.DepthMm, ModelMm, SimulatedMm, SimVsMeasured * 100.0,
				bEntrancePhase ? TEXT(", entrance phase") : TEXT(""),
				Shot.bCurvedChannel ? TEXT(", curved channel") : TEXT("")));

			if (!Result.bStoppedInside)
				AddWarning(FString::Printf(TEXT("%s: rod did not stop inside the target"), *Name));
			if (!bEntrancePhase && FMath::Abs(SimVsMeasured) > WarningDifference)
				AddWarning(FString::Printf(TEXT("%s: differs from the measurement by %+.1f %%"), *Name, SimVsMeasured * 100.0));

			Csv += FString::Printf(TEXT("%s;%s;%.0f;%.3f;%.2f;%.1f;%.2f;%.2f;%.2f;%.2f;%d;%d;%s\n"),
				Series.Name, Shot.ShotNumber, Shot.SpeedMs, Shot.MassG, EffectiveLength * 1e3,
				Shot.DepthMm, ModelMm, SimulatedMm, SimVsMeasured * 100.0, ModelVsMeasured * 100.0,
				static_cast<int32>(bEntrancePhase), static_cast<int32>(Shot.bCurvedChannel),
				Result.bStoppedInside ? TEXT("stopped") : Result.bPerforated ? TEXT("perforated") : TEXT("other"));
		}

		AddInfo(FString::Printf(TEXT("%s summary, simulation vs measurement: from %.0f m/s %s; all shots %s"),
			Series.Name, Piekutowski1999::EntrancePhaseSpeedMs, *AboveEntrance.Describe(), *AllShots.Describe()));
	}

	SaveCsv(TEXT("Validation_Piekutowski1999_Depth.csv"), Csv);
	return true;
}

// --- Onset of rod deformation ---------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealValidationPiekutowski1999DeformationOnset,
	"FumTwo.Validation.Piekutowski1999.DeformationOnset", FUMTWO_VALIDATION_TEST_FLAGS)

bool FRealValidationPiekutowski1999DeformationOnset::RunTest(const FString& Parameters)
{
	using namespace Piekutowski1999ValidationTests;

	// Only the rigid / deforming decision of the model is compared with the observed rod response, no simulation
	const double Yt = Piekutowski1999::TargetYieldStrength;
	const double RtRigid = FRealSolver::CalcRigidResistance(Yt, Piekutowski1999::TargetYoungModulus, Piekutowski1999::OgiveShapeFactor);
	const double RtDeformable = FRealSolver::CalcDeformableResistance(Yt, Piekutowski1999::TargetYoungModulus);

	FString Csv = TEXT("Series;Shot;SpeedMs;ObservedDeformed;ModelDeformed;Match;Note\n");

	for (const Piekutowski1999::FRodSeries& Series : Piekutowski1999::Series)
	{
		const double VdMs = FMath::Sqrt(FRealSolver::CalcDeformationSpeedSq(Series.YieldStrength, Yt, RtRigid, Piekutowski1999::TargetDensity));

		double LastUndeformedMs = 0.0;
		double FirstDeformedMs = TNumericLimits<double>::Max();
		int32 Matches = 0;

		for (const Piekutowski1999::FObservedResponse& Response : Series.Responses)
		{
			const bool bModelDeformed = !FRealSolver::IsRigid(Series.YieldStrength, Response.SpeedMs, Yt, RtRigid, RtDeformable, Piekutowski1999::TargetDensity);
			const bool bMatch = bModelDeformed == Response.bDeformed;
			Matches += bMatch ? 1 : 0;

			if (Response.bDeformed)
				FirstDeformedMs = FMath::Min(FirstDeformedMs, Response.SpeedMs);
			else
				LastUndeformedMs = FMath::Max(LastUndeformedMs, Response.SpeedMs);

			Csv += FString::Printf(TEXT("%s;%s;%.0f;%d;%d;%d;%s\n"), Series.Name, Response.ShotNumber, Response.SpeedMs,
				static_cast<int32>(Response.bDeformed), static_cast<int32>(bModelDeformed), static_cast<int32>(bMatch), Response.Note);
		}

		AddInfo(FString::Printf(TEXT("%s: model Vd = %.0f m/s, observed onset between %.0f and %.0f m/s, %d of %d shots classified as observed"),
			Series.Name, VdMs, LastUndeformedMs, FirstDeformedMs, Matches, Series.Responses.Num()));

		if (VdMs < LastUndeformedMs || VdMs > FirstDeformedMs)
			AddWarning(FString::Printf(TEXT("%s: model Vd = %.0f m/s lies outside the observed onset interval %.0f-%.0f m/s"),
				Series.Name, VdMs, LastUndeformedMs, FirstDeformedMs));
	}

	SaveCsv(TEXT("Validation_Piekutowski1999_DeformationOnset.csv"), Csv);
	return true;
}

#endif
