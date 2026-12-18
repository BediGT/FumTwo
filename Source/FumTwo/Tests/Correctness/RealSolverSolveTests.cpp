// Unit tests of FRealSolver::Solve with an in-memory target (UMockRealTarget). No world or actors required.

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "UObject/StrongObjectPtr.h"
#include "../../Math/RealSolver.h"
#include "../../Math/Utils.h"
#include "../../Math/RealMaterialDataAsset.h"
#include "../../Scenery/RealTargetInterface.h"
#include "../Shared/MockRealTarget.h"

#if WITH_DEV_AUTOMATION_TESTS

#define FUMTWO_SOLVE_TEST_FLAGS (EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace RealSolverSolveTests
{
	using FOverlaps = TArray<TPair<TWeakInterfacePtr<IRealTargetInterface>, FHitResult>>;

	constexpr double ProjRadius = 0.002;  // m
	constexpr double ProjLength = 0.05;   // m

	TStrongObjectPtr<URealMaterialDataAsset> MakeMaterial(const double YieldStrength, const double YoungModulus, const double Density)
	{
		TStrongObjectPtr<URealMaterialDataAsset> Material(NewObject<URealMaterialDataAsset>());
		Material->YieldStrength = YieldStrength;
		Material->YoungModulus = YoungModulus;
		Material->Density = Density;
		return Material;
	}

	// One 1 cm cell at the origin (UE units: cm)
	TStrongObjectPtr<UMockRealTarget> MakeSingleCellTarget(const URealMaterialDataAsset* Material)
	{
		TStrongObjectPtr<UMockRealTarget> Target(NewObject<UMockRealTarget>());
		Target->Init(Material, { FTransform::Identity });
		return Target;
	}

	// N cells in a row along +X at x = 0, 1, 2, ... cm (path order)
	TStrongObjectPtr<UMockRealTarget> MakeRowTarget(const URealMaterialDataAsset* Material, const int32 NumCells)
	{
		TArray<FTransform> Cells;
		for (int32 i = 0; i < NumCells; ++i)
			Cells.Add(FTransform(FVector(static_cast<double>(i), 0.0, 0.0)));

		TStrongObjectPtr<UMockRealTarget> Target(NewObject<UMockRealTarget>());
		Target->Init(Material, Cells);
		return Target;
	}

	FOverlaps MakeRowOverlaps(UMockRealTarget* Target, const int32 NumCells)
	{
		FOverlaps Overlaps;
		IRealTargetInterface* TargetInterface = Cast<IRealTargetInterface>(Target);
		for (int32 i = 0; i < NumCells; ++i)
		{
			FHitResult Hit;
			Hit.Item = i;
			Overlaps.Emplace(TargetInterface, Hit);
		}
		return Overlaps;
	}

	FOverlaps MakeOverlap(UMockRealTarget* Target)
	{
		FHitResult Hit;
		Hit.Item = 0;

		FOverlaps Overlaps;
		IRealTargetInterface* TargetInterface = Cast<IRealTargetInterface>(Target);
		Overlaps.Emplace(TargetInterface, Hit);
		return Overlaps;
	}

	// Axial shot along +X through the cell centre
	FProjectileArgs MakeArgs(const URealMaterialDataAsset* ProjMaterial, const double Speed)
	{
		return FProjectileArgs
		{
			.Length = ProjLength,
			.Radius = ProjRadius,
			.KineticEnergy = Math::CalcKinEnergy(ProjLength, ProjMaterial->Density, ProjRadius, Speed),
			.Density = ProjMaterial->Density,
			.YieldStrength = ProjMaterial->YieldStrength,
			.Speed = Speed,
			.Location = FVector(-50.0, 0.0, 0.0),
			.Direction = FVector(1.0, 0.0, 0.0)
		};
	}

	// Fraction of the cell crossed by an axial shot: pi r^2 * 1 cm / 1 cm^3
	double AxialOverlapFraction()
	{
		return DOUBLE_PI * FMath::Square(ProjRadius) * Math::InstanceSize / Math::InstanceVol;
	}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverSolveRigidEnergyTest, "FumTwo.Unit.Solve.Rigid_EnergyBalance", FUMTWO_SOLVE_TEST_FLAGS)
bool FRealSolverSolveRigidEnergyTest::RunTest(const FString& Parameters)
{
	using namespace RealSolverSolveTests;

	// Hard projectile (Yp >= Rt) -> rigid branch; aluminium 6061 cell
	const auto TargetMaterial = MakeMaterial(0.42e9, 69e9, 2700.0);
	const auto ProjMaterial = MakeMaterial(3.0e9, 200e9, 7850.0);
	const auto Target = MakeSingleCellTarget(TargetMaterial.Get());

	const FProjectileArgs Args = MakeArgs(ProjMaterial.Get(), 800.0);
	const double InitialHP = Target->GetInitialInstanceHP();
	const double ExpectedLoss = InitialHP * AxialOverlapFraction();

	const auto [NewEnergy, NewLength, NewLocation] = FRealSolver::Solve(Args, MakeOverlap(Target.Get()));

	TestTrue(TEXT("Projectile has enough energy for this test"), Args.KineticEnergy > ExpectedLoss);
	TestNearlyEqual(TEXT("Projectile loses exactly the energy removed from the cell"), Args.KineticEnergy - NewEnergy, ExpectedLoss, ExpectedLoss * 1e-6);
	TestNearlyEqual(TEXT("Cell HP after one hit"), Target->GetInstanceHP(0).Get(0.0), InitialHP - ExpectedLoss, ExpectedLoss * 1e-6);
	TestEqual(TEXT("Rigid projectile keeps its length"), NewLength, ProjLength);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverSolveRemovedVolumeTest, "FumTwo.Unit.Solve.RemovedVolume_Linear", FUMTWO_SOLVE_TEST_FLAGS)
bool FRealSolverSolveRemovedVolumeTest::RunTest(const FString& Parameters)
{
	using namespace RealSolverSolveTests;

	// Removed-volume model: each hit removes a fraction of the INITIAL HP, so repeated hits decrease HP linearly
	// (not geometrically) and the cell disappears after ceil(1 / fraction) hits.
	const auto TargetMaterial = MakeMaterial(0.42e9, 69e9, 2700.0);
	const auto ProjMaterial = MakeMaterial(3.0e9, 200e9, 7850.0);
	const auto Target = MakeSingleCellTarget(TargetMaterial.Get());

	const double InitialHP = Target->GetInitialInstanceHP();
	const double Fraction = AxialOverlapFraction();
	const int32 ExpectedHits = FMath::CeilToInt32(1.0 / Fraction);

	int32 Hits = 0;
	while (Target->GetInstanceHP(0).Get(0.0) > 0.0 && Hits < 100)
	{
		FRealSolver::Solve(MakeArgs(ProjMaterial.Get(), 800.0), MakeOverlap(Target.Get()));
		++Hits;

		if (Hits == 2)
			TestNearlyEqual(TEXT("HP after 2 hits = HP0 (1 - 2f)"), Target->GetInstanceHP(0).Get(0.0), InitialHP * (1.0 - 2.0 * Fraction), InitialHP * 1e-6);
	}

	AddInfo(FString::Printf(TEXT("Overlap fraction f = %.4f, cell destroyed after %d hits"), Fraction, Hits));
	TestEqual(TEXT("Cell destroyed after ceil(1 / f) hits"), Hits, ExpectedHits);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverSolveBelowCriticalTest, "FumTwo.Unit.Solve.Deformable_BelowCriticalSpeed", FUMTWO_SOLVE_TEST_FLAGS)
bool FRealSolverSolveBelowCriticalTest::RunTest(const FString& Parameters)
{
	using namespace RealSolverSolveTests;

	// Lead into steel below Vc (~911 m/s): projectile is stopped/destroyed, cell undamaged
	const auto TargetMaterial = MakeMaterial(1.0e9, 200e9, 7850.0);
	const auto ProjMaterial = MakeMaterial(0.03e9, 16e9, 11340.0);
	const auto Target = MakeSingleCellTarget(TargetMaterial.Get());

	const auto [NewEnergy, NewLength, NewLocation] = FRealSolver::Solve(MakeArgs(ProjMaterial.Get(), 600.0), MakeOverlap(Target.Get()));

	TestEqual(TEXT("Projectile energy is zero"), NewEnergy, 0.0);
	TestEqual(TEXT("Cell undamaged"), Target->GetInstanceHP(0).Get(0.0), Target->GetInitialInstanceHP());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverSolveDeformableThroughTest, "FumTwo.Unit.Solve.Deformable_FullPenetration", FUMTWO_SOLVE_TEST_FLAGS)
bool FRealSolverSolveDeformableThroughTest::RunTest(const FString& Parameters)
{
	using namespace RealSolverSolveTests;

	// Lead into steel at 1500 m/s (above Vc): the cell is crossed, the projectile erodes (shorter) and slows down,
	// the cell loses the energy of the crossed volume (fraction f of the initial HP)
	const auto TargetMaterial = MakeMaterial(1.0e9, 200e9, 7850.0);
	const auto ProjMaterial = MakeMaterial(0.03e9, 16e9, 11340.0);
	const auto Target = MakeSingleCellTarget(TargetMaterial.Get());

	const FProjectileArgs Args = MakeArgs(ProjMaterial.Get(), 1500.0);
	const auto [NewEnergy, NewLength, NewLocation] = FRealSolver::Solve(Args, MakeOverlap(Target.Get()));

	const double InitialHP = Target->GetInitialInstanceHP();
	TestTrue(TEXT("Projectile passes through (energy left)"), NewEnergy > 0.0);
	TestTrue(TEXT("Projectile eroded"), NewLength < ProjLength && NewLength > 0.0);
	TestTrue(TEXT("Projectile lost energy"), NewEnergy < Args.KineticEnergy);
	TestNearlyEqual(TEXT("Cell HP = HP0 (1 - f)"), Target->GetInstanceHP(0).Get(0.0), InitialHP * (1.0 - AxialOverlapFraction()), InitialHP * 1e-6);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverSolveMultiCellRigidTest, "FumTwo.Unit.Solve.MultiCell_RigidStopsInside", FUMTWO_SOLVE_TEST_FLAGS)
bool FRealSolverSolveMultiCellRigidTest::RunTest(const FString& Parameters)
{
	using namespace RealSolverSolveTests;

	// Rigid projectile with energy for exactly 2.5 cells: cells 0 and 1 lose f * HP0 each,
	// cell 2 loses half of that, the projectile stops (energy 0), further cells untouched.
	const auto TargetMaterial = MakeMaterial(0.42e9, 69e9, 2700.0);
	const auto ProjMaterial = MakeMaterial(3.0e9, 200e9, 7850.0);
	const auto Target = MakeRowTarget(TargetMaterial.Get(), 4);

	const double InitialHP = Target->GetInitialInstanceHP();
	const double LossPerCell = InitialHP * AxialOverlapFraction();
	const double Energy = 2.5 * LossPerCell;

	FProjectileArgs Args = MakeArgs(ProjMaterial.Get(), 800.0);
	Args.KineticEnergy = Energy;
	Args.Speed = Math::CalcSpeedFromKinEnergy(Args.Length, Args.Density, Args.Radius, Energy);

	const auto [NewEnergy, NewLength, NewLocation] = FRealSolver::Solve(Args, MakeRowOverlaps(Target.Get(), 4));

	TestTrue(TEXT("Projectile stopped"), FMath::IsNearlyZero(NewEnergy, Energy * 1e-9));
	TestNearlyEqual(TEXT("Cell 0 crossed"), Target->GetInstanceHP(0).Get(0.0), InitialHP - LossPerCell, LossPerCell * 1e-6);
	TestNearlyEqual(TEXT("Cell 1 crossed"), Target->GetInstanceHP(1).Get(0.0), InitialHP - LossPerCell, LossPerCell * 1e-6);
	TestNearlyEqual(TEXT("Cell 2 half crossed"), Target->GetInstanceHP(2).Get(0.0), InitialHP - 0.5 * LossPerCell, LossPerCell * 1e-6);
	TestEqual(TEXT("Cell 3 untouched"), Target->GetInstanceHP(3).Get(0.0), InitialHP);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverSolveMultiCellDeformableTest, "FumTwo.Unit.Solve.MultiCell_DeformableStopsInside", FUMTWO_SOLVE_TEST_FLAGS)
bool FRealSolverSolveMultiCellDeformableTest::RunTest(const FString& Parameters)
{
	using namespace RealSolverSolveTests;

	// Short lead projectile (2.5 cm) into steel at 1500 m/s: it erodes ~2 cm per 1 cm of penetration,
	// so it crosses cell 0 and is consumed inside cell 1. Cell 1 is damaged only partially, cell 2 untouched.
	const auto TargetMaterial = MakeMaterial(1.0e9, 200e9, 7850.0);
	const auto ProjMaterial = MakeMaterial(0.03e9, 16e9, 11340.0);
	const auto Target = MakeRowTarget(TargetMaterial.Get(), 3);

	FProjectileArgs Args = MakeArgs(ProjMaterial.Get(), 1500.0);
	Args.Length = 0.025;
	Args.KineticEnergy = Math::CalcKinEnergy(Args.Length, Args.Density, Args.Radius, 1500.0);

	const auto [NewEnergy, NewLength, NewLocation] = FRealSolver::Solve(Args, MakeRowOverlaps(Target.Get(), 3));

	const double InitialHP = Target->GetInitialInstanceHP();
	const double Cell1HP = Target->GetInstanceHP(1).Get(0.0);
	AddInfo(FString::Printf(TEXT("Cell 1 HP after the shot: %.1f%% of initial"), 100.0 * Cell1HP / InitialHP));

	TestEqual(TEXT("Projectile stopped"), NewEnergy, 0.0);
	TestNearlyEqual(TEXT("Cell 0 crossed"), Target->GetInstanceHP(0).Get(0.0), InitialHP * (1.0 - AxialOverlapFraction()), InitialHP * 1e-6);
	TestTrue(TEXT("Cell 1 damaged only partially"), Cell1HP < InitialHP && Cell1HP > InitialHP * (1.0 - AxialOverlapFraction()));
	TestEqual(TEXT("Cell 2 untouched"), Target->GetInstanceHP(2).Get(0.0), InitialHP);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
