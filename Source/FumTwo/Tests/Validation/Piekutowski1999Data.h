// Experimental data set used by the verification and validation tests of the rigid-rod model.
//
// Source: A.J. Piekutowski, M.J. Forrestal, K.L. Poormon, T.L. Warren, "Penetration of 6061-T6511 aluminum
// targets by ogive-nose steel projectiles with striking velocities between 0.5 and 3.0 km/s",
// International Journal of Impact Engineering 23 (1999) 723-734.
//   - rods: 3 CRH ogive nose, diameter 7.11 mm, total length 71.12 mm (Fig. 1),
//   - two rod materials (Tables 1 and 2):
//       VAR 4340 (Rc 38): yield strength 1140 MPa, density 7830 kg/m^3,
//       AerMet 100 (Rc 53): yield strength 1720 MPa, density 7890 kg/m^3,
//   - targets: 254-mm-diameter bars of 6061-T6511, density 2710 kg/m^3 (semi-infinite for these depths).
// The effective length of each rod is computed from its measured mass: Leff = m / (rho * pi * D^2 / 4),
// so no value is fitted to the measured depths.
//
// Target strength: the target resistance comes from Rosenberg & Dekel, "Terminal Ballistics" (2012), eq. 3.9,
// which was fitted with Yt = 0.42 GPa and E = 69 GPa for this aluminum (Rt = 1.87 GPa for an ogive nose, p. 58).
// The paper's own quasi-static yield strength (276 MPa) belongs to its cavity-expansion model and is not used here.

#pragma once

#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "UObject/StrongObjectPtr.h"
#include "../../Math/RealMaterialDataAsset.h"
#include "../../Weapons/ProjectileProfileDataAsset.h"

namespace Piekutowski1999
{
	// One shot from Table 1 or 2
	struct FShot
	{
		const TCHAR* ShotNumber;
		double SpeedMs;
		double DepthMm;       // measured normal to the target surface
		double MassG;
		bool bCurvedChannel;  // the paper reports a slightly curved penetration channel
	};

	// Observed rod response for the deformation-onset check (all shots of both tables)
	struct FObservedResponse
	{
		const TCHAR* ShotNumber;
		double SpeedMs;
		bool bDeformed;       // bent, deformed, exited the side, broken or eroded
		const TCHAR* Note;
	};

	struct FRodSeries
	{
		const TCHAR* Name;
		double YieldStrength; // Pa
		double YoungModulus;  // Pa, typical value for the steel (not given in the paper, not used by the rigid model)
		double Density;       // kg/m^3
		TArrayView<const FShot> RigidShots;
		TArrayView<const FObservedResponse> Responses;
	};

	inline constexpr double RodDiameter = 7.11e-3;     // m, Fig. 1
	inline constexpr double OgiveShapeFactor = 1.15;   // 3 CRH ogive, Rosenberg & Dekel eq. 3.9 (same as ARealTarget)

	inline constexpr double TargetYieldStrength = 0.42e9;
	inline constexpr double TargetYoungModulus = 69e9;
	inline constexpr double TargetDensity = 2710.0;

	// Below this speed the free impact face lowers the resistance (entrance phase, Rosenberg & Dekel p. 48),
	// so the constant-resistance model underestimates the depth
	inline constexpr double EntrancePhaseSpeedMs = 800.0;

	// Table 1, shots with visibly undeformed rods and straight channels (striking velocity below 1.24 km/s)
	inline constexpr FShot Var4340RigidShots[] =
	{
		{ TEXT("1-0415"),  569.0,  58.0, 20.380, false },
		{ TEXT("4-1805"),  570.0,  55.0, 20.427, false },
		{ TEXT("4-1806"),  679.0,  72.0, 20.412, false },
		{ TEXT("4-1796"),  821.0, 102.0, 20.415, false },
		{ TEXT("4-1797"),  966.0, 140.0, 20.415, false },
		{ TEXT("1-0412"), 1147.0, 190.0, 20.410, false },
		{ TEXT("4-1798"), 1237.0, 224.0, 20.379, false },
	};

	// Table 2, rigid response region: straight channels and visibly undeformed rods up to 1.79 km/s (text p. 726).
	// The paper's Fig. 5 ends at shot 4-1843 (normalized depths 0.82-6.36, p. 731). Shot 4-1844 is an extra point:
	// its channel is slightly curved and the rod very slightly bent (Fig. 3d), but it stayed in the target and its
	// depth is reported.
	inline constexpr FShot AerMet100RigidShots[] =
	{
		{ TEXT("1-0426"),  794.0, 103.0, 20.908, false },
		{ TEXT("1-0424"), 1076.0, 160.0, 20.890, false },
		{ TEXT("1-0425"), 1255.0, 229.0, 20.906, false },
		{ TEXT("4-1840"), 1348.0, 254.0, 20.914, false },
		{ TEXT("4-1841"), 1538.0, 332.0, 20.889, false },
		{ TEXT("4-1842"), 1654.0, 389.0, 20.873, false },
		{ TEXT("4-1843"), 1786.0, 452.0, 20.912, false },
		{ TEXT("4-1844"), 1817.0, 462.0, 20.916, true  },
	};

	// Table 1 and text p. 725 / 732
	inline constexpr FObservedResponse Var4340Responses[] =
	{
		{ TEXT("1-0415"),  569.0, false, TEXT("undeformed") },
		{ TEXT("4-1805"),  570.0, false, TEXT("undeformed") },
		{ TEXT("4-1806"),  679.0, false, TEXT("undeformed") },
		{ TEXT("4-1796"),  821.0, false, TEXT("undeformed") },
		{ TEXT("4-1797"),  966.0, false, TEXT("undeformed") },
		{ TEXT("1-0412"), 1147.0, false, TEXT("undeformed") },
		{ TEXT("4-1798"), 1237.0, false, TEXT("undeformed") },
		{ TEXT("4-1829"), 1365.0, true,  TEXT("curved channel, rod bent") },
		{ TEXT("4-1799"), 1396.0, true,  TEXT("curved channel, rod bent") },
		{ TEXT("4-1800"), 1493.0, true,  TEXT("exited the side of the target") },
		{ TEXT("4-1810"), 1571.0, true,  TEXT("exited the side of the target") },
		{ TEXT("4-1801"), 1585.0, true,  TEXT("severely deformed, turned around") },
		{ TEXT("4-1831"), 1648.0, true,  TEXT("severely deformed, turned around") },
		{ TEXT("4-1808"), 1770.0, true,  TEXT("severely deformed, turned around") },
		{ TEXT("4-1832"), 1977.0, true,  TEXT("eroded") },
		{ TEXT("4-1809"), 2166.0, true,  TEXT("eroded") },
		{ TEXT("8-0113"), 2193.0, true,  TEXT("eroded") },
		{ TEXT("4-1833"), 2204.0, true,  TEXT("eroded") },
		{ TEXT("8-0112"), 2570.0, true,  TEXT("eroded") },
		{ TEXT("8-0104"), 2988.0, true,  TEXT("eroded") },
	};

	// Table 2 and text p. 726 / 732
	inline constexpr FObservedResponse AerMet100Responses[] =
	{
		{ TEXT("1-0426"),  794.0, false, TEXT("undeformed") },
		{ TEXT("1-0424"), 1076.0, false, TEXT("undeformed") },
		{ TEXT("1-0425"), 1255.0, false, TEXT("undeformed") },
		{ TEXT("4-1840"), 1348.0, false, TEXT("undeformed") },
		{ TEXT("4-1841"), 1538.0, false, TEXT("undeformed") },
		{ TEXT("4-1842"), 1654.0, false, TEXT("undeformed") },
		{ TEXT("4-1843"), 1786.0, false, TEXT("undeformed") },
		{ TEXT("8-0117"), 1816.0, true,  TEXT("curved channel, exited the side, rod splintered") },
		{ TEXT("4-1844"), 1817.0, true,  TEXT("slightly curved channel, very slight bend") },
		{ TEXT("8-0118"), 1916.0, true,  TEXT("curved channel, exited the side, rod splintered") },
		{ TEXT("8-0123"), 2042.0, true,  TEXT("front of the rod broke into fragments") },
		{ TEXT("8-0121"), 2438.0, true,  TEXT("broken into small fragments") },
		{ TEXT("8-0120"), 2493.0, true,  TEXT("broken into small fragments") },
		{ TEXT("8-0119"), 2963.0, true,  TEXT("broken into small fragments") },
	};

	inline const FRodSeries Series[] =
	{
		{ TEXT("VAR4340"),   1.14e9, 205e9, 7830.0, MakeArrayView(Var4340RigidShots),   MakeArrayView(Var4340Responses) },
		{ TEXT("AerMet100"), 1.72e9, 194e9, 7890.0, MakeArrayView(AerMet100RigidShots), MakeArrayView(AerMet100Responses) },
	};

	inline double CalcEffectiveLength(const double MassG, const double Density)
	{
		return MassG * 1e-3 / (Density * DOUBLE_PI * FMath::Square(0.5 * RodDiameter));
	}

	// Rigid-rod model, Rosenberg & Dekel eq. 3.8a: P = rho_p * Leff * V^2 / (2 * Rt), result in mm
	inline double CalcModelDepthMm(const double Density, const double EffectiveLength, const double SpeedMs, const double Rt)
	{
		return Density * EffectiveLength * FMath::Square(SpeedMs) / (2.0 * Rt) * 1e3;
	}

	inline TStrongObjectPtr<URealMaterialDataAsset> MakeMaterial(const double YieldStrength, const double YoungModulus, const double Density)
	{
		TStrongObjectPtr<URealMaterialDataAsset> Material(NewObject<URealMaterialDataAsset>());
		Material->YieldStrength = YieldStrength;
		Material->YoungModulus = YoungModulus;
		Material->Density = Density;
		return Material;
	}

	inline TStrongObjectPtr<URealMaterialDataAsset> MakeTargetMaterial()
	{
		return MakeMaterial(TargetYieldStrength, TargetYoungModulus, TargetDensity);
	}

	inline TStrongObjectPtr<UProjectileProfileDataAsset> MakeRodProfile(const double EffectiveLength)
	{
		TStrongObjectPtr<UProjectileProfileDataAsset> Profile(NewObject<UProjectileProfileDataAsset>());
		Profile->EffectiveLength = EffectiveLength;
		Profile->Caliber = RodDiameter;
		Profile->AerodynamicCoefficient = 0.0; // laboratory shots from a short distance, no drag
		Profile->CrossArea = DOUBLE_PI * FMath::Square(0.5 * RodDiameter);
		return Profile;
	}
}

#endif
