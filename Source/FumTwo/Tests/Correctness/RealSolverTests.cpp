// Unit tests of the ballistic model (FRealSolver, Math utils). No world or actors required.
// Run: Rider Unit Tests, editor Tools > Test Automation (filter "FumTwo.Unit"), or
// UnrealEditor-Cmd.exe FumTwo.uproject -ExecCmds="Automation RunTests FumTwo.Unit;Quit" -unattended -nullrhi

#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"
#include "../../Math/RealSolver.h"
#include "../../Math/Utils.h"

#if WITH_DEV_AUTOMATION_TESTS

#define FUMTWO_UNIT_TEST_FLAGS (EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

namespace RealSolverTests
{
	constexpr double GPa = 1e9;

	// Aluminium 6061-T651 as used by Rosenberg & Dekel (2012), p. 58 and p. 107
	constexpr double Al6061YieldStrength = 0.42 * GPa;
	constexpr double Al6061YoungModulus = 69.0 * GPa;
	constexpr double Al6061Density = 2700.0;

	bool IsWithinRelative(const double Actual, const double Expected, const double RelTolerance)
	{
		return FMath::Abs(Actual - Expected) <= FMath::Abs(Expected) * RelTolerance;
	}
}

// ---------------------------------------------------------------------------------------------------------------------
// Target resistance Rt – values from the book
// ---------------------------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverRigidResistanceBookTest, "FumTwo.Unit.RealSolver.RigidResistance_BookValues", FUMTWO_UNIT_TEST_FLAGS)
bool FRealSolverRigidResistanceBookTest::RunTest(const FString& Parameters)
{
	using namespace RealSolverTests;

	// Rosenberg & Dekel (2012), eq. 3.9, p. 58: 6061-T651 (Yt = 0.42 GPa, E = 69 GPa) -> Rt = 1.87 / 2.27 / 1.97 GPa
	const double Ogive = FRealSolver::CalcRigidResistance(Al6061YieldStrength, Al6061YoungModulus, 1.15);
	const double Spherical = FRealSolver::CalcRigidResistance(Al6061YieldStrength, Al6061YoungModulus, 0.2);
	const double Conical = FRealSolver::CalcRigidResistance(Al6061YieldStrength, Al6061YoungModulus, 0.93);

	TestTrue(FString::Printf(TEXT("Ogive Rt = %.3f GPa (book 1.87)"), Ogive / GPa), IsWithinRelative(Ogive, 1.87 * GPa, 0.01));
	TestTrue(FString::Printf(TEXT("Spherical Rt = %.3f GPa (book 2.27)"), Spherical / GPa), IsWithinRelative(Spherical, 2.27 * GPa, 0.01));
	TestTrue(FString::Printf(TEXT("Conical Rt = %.3f GPa (book 1.97)"), Conical / GPa), IsWithinRelative(Conical, 1.97 * GPa, 0.01));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverDeformableResistanceBookTest, "FumTwo.Unit.RealSolver.DeformableResistance_BookValues", FUMTWO_UNIT_TEST_FLAGS)
bool FRealSolverDeformableResistanceBookTest::RunTest(const FString& Parameters)
{
	using namespace RealSolverTests;

	// Rosenberg & Dekel (2012), eq. 5.16, p. 178: steel targets (E = 200 GPa), Yt = 0.5 / 1.0 / 1.5 GPa -> Rt = 2.6 / 4.74 / 6.7 GPa
	constexpr double SteelYoungModulus = 200.0 * GPa;
	const double Expected[] = { 2.6, 4.74, 6.7 };
	const double Yields[] = { 0.5, 1.0, 1.5 };

	for (int32 i = 0; i < 3; ++i)
	{
		const double Rt = FRealSolver::CalcDeformableResistance(Yields[i] * GPa, SteelYoungModulus);
		TestTrue(FString::Printf(TEXT("Yt = %.1f GPa: Rt = %.3f GPa (book %.2f)"), Yields[i], Rt / GPa, Expected[i]),
			IsWithinRelative(Rt, Expected[i] * GPa, 0.01));
	}
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Rigid / deforming threshold Vd
// ---------------------------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverDeformationSpeedBookTest, "FumTwo.Unit.RealSolver.DeformationSpeed_BookValues", FUMTWO_UNIT_TEST_FLAGS)
bool FRealSolverDeformationSpeedBookTest::RunTest(const FString& Parameters)
{
	using namespace RealSolverTests;

	// Rosenberg & Dekel (2012), eqs. 3.36-3.37b, p. 107: ogive steel rods into 6061-T651 (Rt = 1.87 GPa)
	// VAR 4340 (Yp = 1.14 GPa): predicted Vd = 1.57 km/s, AerMet 100 (Yp = 1.72 GPa): predicted Vd = 1.98 km/s.
	// Tolerance 3%: the book rounds input values (density of 6061 not stated explicitly; 2700 kg/m^3 assumed).
	constexpr double Rt = 1.87 * GPa;
	const double Vd4340 = FMath::Sqrt(FRealSolver::CalcDeformationSpeedSq(1.14 * GPa, Al6061YieldStrength, Rt, Al6061Density));
	const double VdAerMet = FMath::Sqrt(FRealSolver::CalcDeformationSpeedSq(1.72 * GPa, Al6061YieldStrength, Rt, Al6061Density));

	TestTrue(FString::Printf(TEXT("4340: Vd = %.0f m/s (book 1570)"), Vd4340), IsWithinRelative(Vd4340, 1570.0, 0.03));
	TestTrue(FString::Printf(TEXT("AerMet 100: Vd = %.0f m/s (book 1980)"), VdAerMet), IsWithinRelative(VdAerMet, 1980.0, 0.03));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverIsRigidTest, "FumTwo.Unit.RealSolver.IsRigid_Branches", FUMTWO_UNIT_TEST_FLAGS)
bool FRealSolverIsRigidTest::RunTest(const FString& Parameters)
{
	using namespace RealSolverTests;

	const double RtRigid = FRealSolver::CalcRigidResistance(Al6061YieldStrength, Al6061YoungModulus, 1.15);
	const double RtDeformable = FRealSolver::CalcDeformableResistance(Al6061YieldStrength, Al6061YoungModulus);
	auto IsRigid = [&](const double Yp, const double Speed)
	{
		return FRealSolver::IsRigid(Yp, Speed, Al6061YieldStrength, RtRigid, RtDeformable, Al6061Density);
	};

	// Vd branch: steel 1.14 GPa, Vd ~ 1.6 km/s
	TestTrue(TEXT("Steel 1.14 GPa at 1500 m/s is rigid"), IsRigid(1.14 * GPa, 1500.0));
	TestFalse(TEXT("Steel 1.14 GPa at 1700 m/s deforms"), IsRigid(1.14 * GPa, 1700.0));

	// Yp >= Rt (deformable): always rigid (AT model used only for Yp < Rt)
	TestTrue(TEXT("Yp >= Rt_deformable is rigid even at 3000 m/s"), IsRigid(RtDeformable * 1.1, 3000.0));

	// Yp <= Delta: deforms at any speed (Delta = (Rt - 4 Yt) / 2 ~ 0.1 GPa here)
	TestFalse(TEXT("Yp below Delta deforms even at 10 m/s"), IsRigid(0.05 * GPa, 10.0));
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Penetration speed U (modified Bernoulli equation, eq. 5.15)
// ---------------------------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverPenetrationSpeedTest, "FumTwo.Unit.RealSolver.PenetrationSpeed", FUMTWO_UNIT_TEST_FLAGS)
bool FRealSolverPenetrationSpeedTest::RunTest(const FString& Parameters)
{
	using namespace RealSolverTests;

	// Below the critical speed Vc = sqrt(2 (Rt - Yp) / rho_p) there is no penetration (eq. 5.14).
	// Lead (Yp = 0.03 GPa, 11340 kg/m^3) into steel (Rt = 4.74 GPa, 7850 kg/m^3): Vc ~ 911 m/s
	TestEqual(TEXT("U = 0 below Vc"), FRealSolver::CalcPenetrationSpeed(600.0, 11340.0, 0.03 * GPa, 7850.0, 4.74 * GPa), 0.0);
	TestTrue(TEXT("U > 0 above Vc"), FRealSolver::CalcPenetrationSpeed(1500.0, 11340.0, 0.03 * GPa, 7850.0, 4.74 * GPa) > 0.0);

	// Zero strengths: hydrodynamic limit U = V / (1 + mu), mu = sqrt(rho_t / rho_p)
	constexpr double V = 2000.0;
	const double Mu = FMath::Sqrt(7850.0 / 17300.0);
	TestNearlyEqual(TEXT("Hydrodynamic limit"), FRealSolver::CalcPenetrationSpeed(V, 17300.0, 0.0, 7850.0, 0.0), V / (1.0 + Mu), 1e-6);

	// Equal densities, zero strengths: U = V / 2
	TestNearlyEqual(TEXT("Equal densities"), FRealSolver::CalcPenetrationSpeed(V, 7850.0, 0.0, 7850.0, 0.0), V * 0.5, 1e-6);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Alekseevskii-Tate integration
// ---------------------------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverATZeroStrengthTest, "FumTwo.Unit.RealSolver.AT_ZeroStrength", FUMTWO_UNIT_TEST_FLAGS)
bool FRealSolverATZeroStrengthTest::RunTest(const FString& Parameters)
{
	// Zero strengths, equal densities: no deceleration (dV/dt = -Yp / (rho_p L) = 0), U = V / 2.
	// Crossing 1 cm at U = 1000 m/s takes 1e-5 s, erosion rate V - U = 1000 m/s -> rod shortens by exactly 1 cm.
	const FParametersAT Params
	{
		.ProjDensity = 7850.0,
		.ProjYieldStrength = 0.0,
		.ProjLength = 0.1,
		.ProjSpeed = 2000.0,
		.TargetDensity = 7850.0,
		.TargetResistance = 0.0,
	};

	const auto [Speed, Length, Penetration] = FRealSolver::CalculateAT(Params, 0.01);
	TestNearlyEqual(TEXT("Speed unchanged"), Speed, 2000.0, 1e-9);
	TestNearlyEqual(TEXT("Full cell penetrated"), Penetration, 0.01, 1e-12);
	TestNearlyEqual(TEXT("Rod eroded by 1 cm"), Length, 0.09, 1e-9);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverATBelowCriticalTest, "FumTwo.Unit.RealSolver.AT_BelowCriticalSpeed", FUMTWO_UNIT_TEST_FLAGS)
bool FRealSolverATBelowCriticalTest::RunTest(const FString& Parameters)
{
	// Lead into steel below Vc (~911 m/s): no penetration, projectile unchanged
	const FParametersAT Params
	{
		.ProjDensity = 11340.0,
		.ProjYieldStrength = 0.03e9,
		.ProjLength = 0.05,
		.ProjSpeed = 600.0,
		.TargetDensity = 7850.0,
		.TargetResistance = 4.74e9,
	};

	const auto [Speed, Length, Penetration] = FRealSolver::CalculateAT(Params, 0.01);
	TestEqual(TEXT("No penetration"), Penetration, 0.0);
	TestEqual(TEXT("Length unchanged"), Length, 0.05);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverATConvergenceTest, "FumTwo.Unit.RealSolver.AT_TimeStepConvergence", FUMTWO_UNIT_TEST_FLAGS)
bool FRealSolverATConvergenceTest::RunTest(const FString& Parameters)
{
	using namespace RealSolverTests;

	// Lead into steel at 1500 m/s through a 1 cm cell: result for the default step (1e-7 s)
	// must agree with a 10x finer step; also reported for 1e-5 and 1e-6 s (data for the thesis).
	const FParametersAT Params
	{
		.ProjDensity = 11340.0,
		.ProjYieldStrength = 0.03e9,
		.ProjLength = 0.05,
		.ProjSpeed = 1500.0,
		.TargetDensity = 7850.0,
		.TargetResistance = 4.74e9,
	};

	const double Steps[] = { 1e-5, 1e-6, 1e-7, 1e-8 };
	double Lengths[4] = {};
	double Speeds[4] = {};
	for (int32 i = 0; i < 4; ++i)
	{
		const auto [Speed, Length, Penetration] = FRealSolver::CalculateAT(Params, 0.01, Steps[i]);
		Lengths[i] = Length;
		Speeds[i] = Speed;
		AddInfo(FString::Printf(TEXT("dt = %.0e s: L = %.6f m, V = %.3f m/s, P = %.6f m"), Steps[i], Length, Speed, Penetration));
	}

	TestTrue(TEXT("Length converged (1e-7 vs 1e-8, < 0.1%)"), IsWithinRelative(Lengths[2], Lengths[3], 1e-3));
	TestTrue(TEXT("Speed converged (1e-7 vs 1e-8, < 0.1%)"), IsWithinRelative(Speeds[2], Speeds[3], 1e-3));
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Overlap volume of the projectile cylinder with a 1 cm cell
// ---------------------------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverCubeOverlapTest, "FumTwo.Unit.RealSolver.CubeOverlapVolume", FUMTWO_UNIT_TEST_FLAGS)
bool FRealSolverCubeOverlapTest::RunTest(const FString& Parameters)
{
	// Cell centre and projectile location in cm (UE units), half size and radius in m
	constexpr double HalfSize = Math::InstanceSize * 0.5;
	constexpr double Radius = 0.002;
	const double Expected = DOUBLE_PI * FMath::Square(Radius) * Math::InstanceSize; // pi r^2 * 1 cm

	const double Axial = FRealSolver::CalcCubeOverlapVol(FVector::ZeroVector, FQuat::Identity, HalfSize, FVector(-50.0, 0.0, 0.0), FVector(1.0, 0.0, 0.0), Radius);
	TestNearlyEqual(TEXT("Axial shot through centre = pi r^2 * 1 cm"), Axial, Expected, Expected * 1e-6);

	const double Miss = FRealSolver::CalcCubeOverlapVol(FVector::ZeroVector, FQuat::Identity, HalfSize, FVector(-50.0, 2.0, 0.0), FVector(1.0, 0.0, 0.0), Radius);
	TestEqual(TEXT("Shot 2 cm beside the cell"), Miss, 0.0);

	const FQuat Rotated(FVector::UpVector, UE_DOUBLE_HALF_PI);
	const double AxialRotated = FRealSolver::CalcCubeOverlapVol(FVector::ZeroVector, Rotated, HalfSize, FVector(-50.0, 0.0, 0.0), FVector(1.0, 0.0, 0.0), Radius);
	TestNearlyEqual(TEXT("Cell rotated by 90 deg gives the same volume"), AxialRotated, Axial, Expected * 1e-6);

	const double Diagonal = FRealSolver::CalcCubeOverlapVol(FVector::ZeroVector, FQuat::Identity, HalfSize, FVector(-50.0, -50.0, 0.0), FVector(1.0, 1.0, 0.0).GetSafeNormal(), Radius);
	TestTrue(TEXT("Diagonal path is longer than axial"), Diagonal > Axial);
	TestTrue(TEXT("Never more than the cell volume"), Diagonal <= Math::InstanceVol);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverPartialOverlapTest, "FumTwo.Unit.RealSolver.CubeOverlapVolume_PartialAccuracy", FUMTWO_UNIT_TEST_FLAGS)
bool FRealSolverPartialOverlapTest::RunTest(const FString& Parameters)
{
	// Axial shot (along X) whose axis is shifted sideways by Y0: the cylinder crosses the cell face y = +0.5 cm.
	// Exact volume = 1 cm * area of the part of the circle with y <= 0.5 cm (circular segment).
	// Checks the accuracy of the ray sampling (16 rings x 32 angles) for edge cells of a hole.
	constexpr double HalfSize = Math::InstanceSize * 0.5;
	constexpr double Radius = 0.002;   // m
	const double RadiusCm = Radius * 100.0;
	const double FullVolume = DOUBLE_PI * FMath::Square(Radius) * Math::InstanceSize;

	auto CircleAreaInsideCm2 = [RadiusCm](const double DistanceToFaceCm)
	{
		// Area of a circle (radius R) on the inner side of a line at signed distance h from its centre
		const double R = RadiusCm;
		const double H = DistanceToFaceCm;
		if (H >= R) return DOUBLE_PI * R * R;
		if (H <= -R) return 0.0;
		const double Outside = R * R * FMath::Acos(H / R) - H * FMath::Sqrt(R * R - H * H);
		return DOUBLE_PI * R * R - Outside;
	};

	const double Offsets[] = { 0.4, 0.5, 0.6, 0.65 }; // cm, axis offset from the cell centre
	for (const double Y0 : Offsets)
	{
		const double Exact = CircleAreaInsideCm2(0.5 - Y0) * 1.0 * 1e-6; // cm^2 * 1 cm -> m^3
		const double Numeric = FRealSolver::CalcCubeOverlapVol(FVector::ZeroVector, FQuat::Identity, HalfSize, FVector(-50.0, Y0, 0.0), FVector(1.0, 0.0, 0.0), Radius);
		const double ErrorOfFull = FMath::Abs(Numeric - Exact) / FullVolume;

		AddInfo(FString::Printf(TEXT("Offset %.2f cm: exact %.4e m^3, numeric %.4e m^3, error %.3f%% of own value, %.3f%% of full cross-section"),
			Y0, Exact, Numeric, Exact > 0.0 ? 100.0 * FMath::Abs(Numeric - Exact) / Exact : 0.0, 100.0 * ErrorOfFull));
		TestTrue(FString::Printf(TEXT("Offset %.2f cm: error below 0.5%% of the full cross-section"), Y0), ErrorOfFull < 0.005);
	}
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Ricochet
// ---------------------------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverRicochetCriterionTest, "FumTwo.Unit.RealSolver.RicochetCriterion", FUMTWO_UNIT_TEST_FLAGS)
bool FRealSolverRicochetCriterionTest::RunTest(const FString& Parameters)
{
	// Rigid case (U = 0): ricochet if tan^2(beta) > rho_p V^2 / Rt; beta measured from the surface normal.
	// Chosen so that rho_p V^2 / Rt = 1 -> threshold at 45 deg.
	constexpr double Density = 7850.0;
	constexpr double SpeedSq = 100.0 * 100.0;
	const double Resistance = Density * SpeedSq;
	const FVector Normal(0.0, 0.0, 1.0);

	auto DirAtAngle = [](const double BetaDeg)
	{
		const double Beta = FMath::DegreesToRadians(BetaDeg);
		return FVector(FMath::Sin(Beta), 0.0, -FMath::Cos(Beta));
	};

	TestFalse(TEXT("Head-on impact never ricochets"), FRealSolver::IsRicochetPossible(Normal, FVector(0.0, 0.0, -1.0), Density, SpeedSq, Resistance));
	TestFalse(TEXT("40 deg: below threshold"), FRealSolver::IsRicochetPossible(Normal, DirAtAngle(40.0), Density, SpeedSq, Resistance));
	TestTrue(TEXT("50 deg: above threshold"), FRealSolver::IsRicochetPossible(Normal, DirAtAngle(50.0), Density, SpeedSq, Resistance));
	TestFalse(TEXT("Moving away from the surface"), FRealSolver::IsRicochetPossible(Normal, FVector(0.0, 0.0, 1.0), Density, SpeedSq, Resistance));
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FRealSolverRicochetVelocityTest, "FumTwo.Unit.RealSolver.RicochetVelocity", FUMTWO_UNIT_TEST_FLAGS)
bool FRealSolverRicochetVelocityTest::RunTest(const FString& Parameters)
{
	// Goldsmith (1999), eq. 10.3: steel (Y = 1 GPa, rho = 7850, E = 200 GPa) -> v_n,max = Y / sqrt(rho E) ~ 25.24 m/s
	constexpr double Yield = 1e9;
	constexpr double Density = 7850.0;
	constexpr double Young = 200e9;
	const double MaxReboundCm = Yield / FMath::Sqrt(Density * Young) * 100.0;
	const FVector Normal(0.0, 0.0, 1.0);

	// Fast impact (velocities in cm/s): tangential kept, normal limited and reversed
	const FVector Fast = FRealSolver::CalcRicochetVelocity(FVector(80000.0, 0.0, -27000.0), Normal, Yield, Density, Young);
	TestNearlyEqual(TEXT("Tangential component unchanged"), Fast.X, 80000.0, 1e-6);
	TestNearlyEqual(TEXT("Normal component = v_n,max"), Fast.Z, MaxReboundCm, 1e-6);

	// Slow normal component (below v_n,max): elastic rebound, cannot exceed the incoming speed
	const FVector Slow = FRealSolver::CalcRicochetVelocity(FVector(80000.0, 0.0, -1000.0), Normal, Yield, Density, Young);
	TestNearlyEqual(TEXT("Elastic rebound for small normal speed"), Slow.Z, 1000.0, 1e-6);
	return true;
}

// ---------------------------------------------------------------------------------------------------------------------
// Utils
// ---------------------------------------------------------------------------------------------------------------------

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMathUtilsKineticEnergyTest, "FumTwo.Unit.Utils.KineticEnergyRoundTrip", FUMTWO_UNIT_TEST_FLAGS)
bool FMathUtilsKineticEnergyTest::RunTest(const FString& Parameters)
{
	const double Energy = Math::CalcKinEnergy(0.05, 7850.0, 0.002, 800.0);
	TestNearlyEqual(TEXT("E -> V -> E"), Math::CalcSpeedFromKinEnergy(0.05, 7850.0, 0.002, Energy), 800.0, 1e-9);
	TestEqual(TEXT("Zero energy gives zero speed"), Math::CalcSpeedFromKinEnergy(0.05, 7850.0, 0.002, 0.0), 0.0);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMathUtilsKineticEnergyCmTest, "FumTwo.Unit.Utils.KineticEnergyFromVelocityCm", FUMTWO_UNIT_TEST_FLAGS)
bool FMathUtilsKineticEnergyCmTest::RunTest(const FString& Parameters)
{
	// 10 g at 800 m/s (UE velocity 80000 cm/s) -> E = 0.5 * 0.01 * 800^2 = 3200 J
	TestNearlyEqual(TEXT("10 g at 800 m/s"), Math::CalcKinEnergyFromVelocityCm(0.01, FVector(0.0, 80000.0, 0.0)), 3200.0, 1e-9);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMathUtilsDragAccelerationTest, "FumTwo.Unit.Utils.DragAcceleration", FUMTWO_UNIT_TEST_FLAGS)
bool FMathUtilsDragAccelerationTest::RunTest(const FString& Parameters)
{
	// m = 10 g, Cd = 0.3, caliber 7.8 mm, V = 800 m/s, rho_air = 1.225:
	// a = 0.5 * 0.3 * 1.225 * pi * 0.0039^2 * 800^2 / 0.01 = 561.94 m/s^2 = 56194 cm/s^2, opposite to velocity
	const double CrossArea = DOUBLE_PI * FMath::Square(0.0039);
	const FVector Acceleration = Math::CalcDragAccelerationCm(FVector(80000.0, 0.0, 0.0), 0.3, CrossArea, 0.01);

	TestNearlyEqual(TEXT("Magnitude [cm/s^2]"), Acceleration.Size(), 56193.54, 0.1);
	TestTrue(TEXT("Opposite to velocity"), Acceleration.X < 0.0 && FMath::IsNearlyZero(Acceleration.Y) && FMath::IsNearlyZero(Acceleration.Z));
	TestTrue(TEXT("No drag without velocity"), Math::CalcDragAccelerationCm(FVector::ZeroVector, 0.3, CrossArea, 0.01).IsNearlyZero());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FMathUtilsDragAnalyticTest, "FumTwo.Unit.Utils.DragAnalyticSolution", FUMTWO_UNIT_TEST_FLAGS)
bool FMathUtilsDragAnalyticTest::RunTest(const FString& Parameters)
{
	// Flight with quadratic drag only (no gravity), constant mass: v(t) = v0 / (1 + k v0 t), k = rho_air Cd A / (2 m).
	// Explicit Euler with the same per-step update as ARealProjectile::UpdateProjectile.
	constexpr double Mass = 0.01;
	constexpr double Cd = 0.3;
	const double CrossArea = DOUBLE_PI * FMath::Square(0.0039);
	constexpr double V0 = 800.0;
	constexpr double FlightTime = 0.5;
	const double K = Math::AirDensity * Cd * CrossArea / (2.0 * Mass);
	const double Analytic = V0 / (1.0 + K * V0 * FlightTime);

	auto Integrate = [&](const int32 StepsPerSecond)
	{
		const double Dt = 1.0 / StepsPerSecond;
		FVector Velocity(V0 * 100.0, 0.0, 0.0); // cm/s
		for (int32 i = 0; i < FMath::RoundToInt32(FlightTime * StepsPerSecond); ++i)
			Velocity += Math::CalcDragAccelerationCm(Velocity, Cd, CrossArea, Mass) * Dt;
		return Velocity.Size() / 100.0; // m/s
	};

	const double Speed600 = Integrate(600);
	const double Speed60 = Integrate(60);
	AddInfo(FString::Printf(TEXT("v(%.1f s): analytic %.3f m/s, 600 Hz %.3f m/s (%.3f%%), 60 Hz %.3f m/s (%.3f%%)"),
		FlightTime, Analytic, Speed600, 100.0 * (Speed600 - Analytic) / Analytic, Speed60, 100.0 * (Speed60 - Analytic) / Analytic));

	TestTrue(TEXT("600 Hz within 0.1% of the analytic solution"), FMath::Abs(Speed600 - Analytic) / Analytic < 1e-3);
	TestTrue(TEXT("60 Hz within 0.5% of the analytic solution"), FMath::Abs(Speed60 - Analytic) / Analytic < 5e-3);
	return true;
}

#endif // WITH_DEV_AUTOMATION_TESTS
