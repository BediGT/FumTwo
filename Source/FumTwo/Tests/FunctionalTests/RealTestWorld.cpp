#include "RealTestWorld.h"

#if WITH_DEV_AUTOMATION_TESTS

#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Engine/StaticMesh.h"
#include "PhysicsEngine/BodySetup.h"
#include "GameFramework/WorldSettings.h"
#include "HAL/FileManager.h"
#include "Misc/DateTime.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "../../Scenery/RealTarget.h"
#include "../../Weapons/RealProjectile.h"
#include "../../Weapons/ProjectileProfileDataAsset.h"
#include "../../Math/RealMaterialDataAsset.h"
#include "../../Math/RealSolver.h"
#include "../../Math/Utils.h"

namespace
{
	const TCHAR* MaterialsPath = TEXT("/Game/RealThesis/Materials/");
	const TCHAR* ProfilesPath = TEXT("/Game/RealThesis/ProjectilesProperties/");
	const TCHAR* CellMeshPath = TEXT("/Game/Assets/OneCmCube.OneCmCube");
	const TCHAR* ProjectileClassPath = TEXT("/Game/RealThesis/Projectiles/BP_RealProjectile.BP_RealProjectile_C");

	constexpr double StartDistanceCm = 20.0; // gap between the projectile and the front face at spawn
	constexpr double StopSpeedMs = 1.0;      // below this speed the projectile counts as stopped
	constexpr int32 WarmUpSteps = 2;         // ticks before the shot, so the target is registered in the physics scene like in the game

	template<typename T>
	T* LoadAsset(const TCHAR* Folder, const FString& Name)
	{
		const FString Path = FString::Printf(TEXT("%s%s.%s"), Folder, *Name, *Name);
		return LoadObject<T>(nullptr, *Path);
	}

	// Notices when the projectile destroys itself (stopped inside the target)
	struct FProjectileTracker
	{
		const AActor* Projectile = nullptr;
		bool bDestroyed = false;
	};
}

URealMaterialDataAsset* RealTestAssets::LoadMaterial(const FString& Name)
{
	return LoadAsset<URealMaterialDataAsset>(MaterialsPath, Name);
}

UProjectileProfileDataAsset* RealTestAssets::LoadProfile(const FString& Name)
{
	return LoadAsset<UProjectileProfileDataAsset>(ProfilesPath, Name);
}

bool RealTestAssets::PreloadCommonAssets()
{
	const UStaticMesh* CellMesh = LoadObject<UStaticMesh>(nullptr, CellMeshPath);
	const UClass* ProjectileClass = LoadClass<ARealProjectile>(nullptr, ProjectileClassPath);

	// Finish everything these loads started, so nothing is loaded while a shot is simulated
	FlushAsyncLoading();

	return CellMesh && CellMesh->GetBodySetup() && ProjectileClass;
}

FRealTestWorld::FRealTestWorld(const double InTimeStep)
	: TimeStep(InTimeStep)
{
	if (!GEngine)
		return;

	const FName WorldName = MakeUniqueObjectName(GetTransientPackage(), UWorld::StaticClass(), TEXT("RealTestWorld"));
	World = UWorld::CreateWorld(EWorldType::Game, false, WorldName);
	if (!World)
		return;

	World->AddToRoot();

	FWorldContext& WorldContext = GEngine->CreateNewWorldContext(EWorldType::Game);
	WorldContext.SetCurrentWorld(World);

	World->InitializeActorsForPlay(FURL());
	World->BeginPlay();

	// There is no GameMode in this world, so begin play is started through WorldSettings
	if (!World->HasBegunPlay())
	{
		if (AWorldSettings* WorldSettings = World->GetWorldSettings())
			WorldSettings->NotifyBeginPlay();
	}
}

FRealTestWorld::~FRealTestWorld()
{
	if (!World)
		return;

	if (GEngine)
		GEngine->DestroyWorldContext(World);

	World->DestroyWorld(false);
	World->RemoveFromRoot();
	World = nullptr;
}

ARealTarget* FRealTestWorld::SpawnTarget(URealMaterialDataAsset* Material, const FIntVector& Dimensions, const FVector& Location)
{
	if (!World || !Material)
		return nullptr;

	UStaticMesh* CellMesh = LoadObject<UStaticMesh>(nullptr, CellMeshPath);
	if (!CellMesh)
		return nullptr;

	const FTransform SpawnTransform(Location);
	ARealTarget* Target = World->SpawnActorDeferred<ARealTarget>(ARealTarget::StaticClass(), SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Target)
		return nullptr;

	Target->SetElementStaticMesh(CellMesh);
	Target->SetDimensions(Dimensions);
	Target->SetMaterial(Material);
	Target->FinishSpawning(SpawnTransform);
	return Target;
}

ARealProjectile* FRealTestWorld::SpawnProjectile(UProjectileProfileDataAsset* Profile, URealMaterialDataAsset* Material, const FVector& Location, const FVector& VelocityMs)
{
	if (!World || !Profile || !Material)
		return nullptr;

	UClass* ProjectileClass = LoadClass<ARealProjectile>(nullptr, ProjectileClassPath);
	if (!ProjectileClass)
		ProjectileClass = ARealProjectile::StaticClass();

	const FTransform SpawnTransform(VelocityMs.Rotation(), Location);
	ARealProjectile* Projectile = World->SpawnActorDeferred<ARealProjectile>(ProjectileClass, SpawnTransform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Projectile)
		return nullptr;

	Projectile->SetProfile(Profile);
	Projectile->SetMaterial(Material);
	Projectile->FinishSpawning(SpawnTransform);

	// ProjectileMovement sets its initial speed while spawning, so the real velocity is set afterwards
	Projectile->SetVelocity(VelocityMs * 1e2); // m/s -> cm/s
	return Projectile;
}

void FRealTestWorld::Step(const int32 Count)
{
	if (!World)
		return;

	for (int32 Index = 0; Index < Count; ++Index)
		World->Tick(LEVELTICK_All, static_cast<float>(TimeStep));
}

FString FRealShotSetup::Describe() const
{
	return FString::Printf(TEXT("%s (%s) -> %s %dx%dx%d cm, %.0f m/s, %.0f deg, dt %.5f s"),
		*ProfileName, *ProjectileMaterialName, *TargetMaterialName,
		TargetDimensions.X, TargetDimensions.Y, TargetDimensions.Z,
		SpeedMs, AngleDeg, TimeStep);
}

FString FRealShotResult::Describe() const
{
	const TCHAR* Outcome = bPerforated ? TEXT("perforated")
		: bRicocheted ? TEXT("ricochet")
		: bStoppedInside ? TEXT("stopped inside")
		: bTimedOut ? TEXT("timed out")
		: TEXT("missed");

	return FString::Printf(TEXT("%s, impact %.1f m/s, depth %.2f cm, exit %.1f m/s, removed %.1f J, damaged cells %d, destroyed cells %d, steps %d"),
		Outcome, ImpactSpeedMs, DepthCm, ExitSpeedMs, RemovedEnergyJ, DamagedCells, DestroyedCells, Steps);
}

FRealShotResult SimulateRealShot(const FRealShotSetup& Setup)
{
	FRealShotResult Result;

	// Declared before the world, so it outlives the world and its destroy callbacks
	FProjectileTracker Tracker;

	// Everything is loaded before the world exists, so nothing is loaded while a shot is simulated
	UProjectileProfileDataAsset* Profile = Setup.Profile ? Setup.Profile : RealTestAssets::LoadProfile(Setup.ProfileName);
	URealMaterialDataAsset* ProjectileMaterial = Setup.ProjectileMaterial ? Setup.ProjectileMaterial : RealTestAssets::LoadMaterial(Setup.ProjectileMaterialName);
	URealMaterialDataAsset* TargetMaterial = Setup.TargetMaterial ? Setup.TargetMaterial : RealTestAssets::LoadMaterial(Setup.TargetMaterialName);
	if (!RealTestAssets::PreloadCommonAssets())
	{
		Result.FailureReason = TEXT("cell mesh (with collision) or BP_RealProjectile could not be loaded");
		return Result;
	}
	if (!Profile || !ProjectileMaterial || !TargetMaterial)
	{
		Result.FailureReason = TEXT("profile or material could not be loaded");
		return Result;
	}

	FRealTestWorld TestWorld(Setup.TimeStep);
	if (!TestWorld.IsValid())
	{
		Result.FailureReason = TEXT("test world could not be created");
		return Result;
	}

	const FIntVector& Dimensions = Setup.TargetDimensions;
	ARealTarget* Target = TestWorld.SpawnTarget(TargetMaterial, Dimensions, FVector::ZeroVector);
	if (!Target || !Target->GetInstanceTransform(0)) // no cells means the cell mesh did not load
	{
		Result.FailureReason = TEXT("target has no cells");
		return Result;
	}

	TestWorld.Step(WarmUpSteps);

	// Cells are 1 cm cubes centered at whole-cm offsets, so the faces are at +-Dimensions.X / 2
	const double FrontX = -0.5 * Dimensions.X;
	const double BackX = 0.5 * Dimensions.X;
	const double RadiusM = 0.5 * Profile->Caliber;
	const double RadiusCm = RadiusM * 1e2;

	// Aimed at the center of the front face
	const double AngleRad = FMath::DegreesToRadians(Setup.AngleDeg);
	const FVector Direction(FMath::Cos(AngleRad), 0.0, -FMath::Sin(AngleRad));
	const FVector Start = FVector(FrontX, 0.0, 0.0) - Direction * (StartDistanceCm + RadiusCm);

	ARealProjectile* Projectile = TestWorld.SpawnProjectile(Profile, ProjectileMaterial, Start, Direction * Setup.SpeedMs);
	if (!Projectile)
		return Result;

	Result.bValid = true;
	Tracker.Projectile = Projectile;
	TestWorld.GetWorld()->AddOnActorDestroyedHandler(FOnActorDestroyed::FDelegate::CreateLambda([&Tracker](AActor* Actor)
	{
		if (Actor && Actor == Tracker.Projectile)
			Tracker.bDestroyed = true;
	}));

	double PreviousSpeedMs = Setup.SpeedMs;
	bool bShotEnded = false;
	const int32 MaxSteps = FMath::CeilToInt32(Setup.MaxTime / Setup.TimeStep);

	for (int32 StepIndex = 0; StepIndex < MaxSteps; ++StepIndex)
	{
		TestWorld.Step();
		++Result.Steps;

		if (Tracker.bDestroyed)
		{
			Result.bStoppedInside = true;
			Result.ImpactSpeedMs = PreviousSpeedMs;
			bShotEnded = true;
			break;
		}

		const FVector Location = Projectile->GetActorLocation();
		const FVector VelocityMs = Projectile->GetProjVelocity() * 1e-2;
		const double SpeedMs = VelocityMs.Length();

		if (SpeedMs < StopSpeedMs)
		{
			Result.bStoppedInside = true;
			Result.ImpactSpeedMs = PreviousSpeedMs;
			bShotEnded = true;
			break;
		}

		if (VelocityMs.X < 0.0)
		{
			Result.bRicocheted = true;
			Result.ImpactSpeedMs = PreviousSpeedMs;
			Result.ExitSpeedMs = SpeedMs;
			bShotEnded = true;
			break;
		}

		if (Location.X - RadiusCm > BackX)
		{
			Result.bPerforated = true; // confirmed below: only if the target was actually hit
			Result.ImpactSpeedMs = PreviousSpeedMs;
			Result.ExitSpeedMs = SpeedMs;
			bShotEnded = true;
			break;
		}

		PreviousSpeedMs = SpeedMs;
	}

	// Damage per layer of cells (layers are 1 cm slices parallel to the front face). The rod usually covers
	// several cells of a layer, so a layer counts as passed in the ratio of removed HP to what a full pass
	// through all its cells would remove. Per-cell ratios would round the last layer up to a full centimeter.
	struct FLayerDamage
	{
		double RemovedHP = 0.0;
		double FullPassHP = 0.0;
	};
	TMap<int32, FLayerDamage> Layers;

	const double InitialHP = Target->GetInitialInstanceHP();
	const double CellReachCm = RadiusCm + 0.5 * FMath::Sqrt(3.0); // farther cells cannot touch the rod's path
	for (int32 Index = 0; Index < Target->GetInstanceCount(); ++Index)
	{
		const TOptional<double> HP = Target->GetInstanceHP(Index);
		const TOptional<FTransform> Transform = Target->GetInstanceTransform(Index);
		if (!HP || !Transform || InitialHP <= 0.0)
			continue;

		const FVector CellCenter = Transform->GetLocation();
		const FVector ToCell = CellCenter - Start;
		const double DistanceToPathCm = (ToCell - FVector::DotProduct(ToCell, Direction) * Direction).Length();
		const double RemovedHP = InitialHP - HP.GetValue();
		const bool bDamaged = RemovedHP > InitialHP * 1e-9;

		if (bDamaged)
		{
			++Result.DamagedCells;
			Result.RemovedEnergyJ += RemovedHP;
		}

		if (!bDamaged && DistanceToPathCm > CellReachCm)
			continue;

		const double OverlapVolume = FRealSolver::CalcCubeOverlapVol(CellCenter, Transform->GetRotation(), Math::InstanceSize * 0.5, Start, Direction, RadiusM);
		const int32 LayerIndex = FMath::FloorToInt32(CellCenter.X - FrontX);

		FLayerDamage& Layer = Layers.FindOrAdd(LayerIndex);
		Layer.FullPassHP += InitialHP * OverlapVolume / Math::InstanceVol;
		if (bDamaged)
			Layer.RemovedHP += RemovedHP;
	}

	for (const TPair<int32, FLayerDamage>& Layer : Layers)
	{
		if (Layer.Value.RemovedHP <= 0.0)
			continue;

		const double PassedFraction = Layer.Value.FullPassHP > 0.0 ? FMath::Clamp(Layer.Value.RemovedHP / Layer.Value.FullPassHP, 0.0, 1.0) : 1.0;
		const double LayerDepthCm = Layer.Key + PassedFraction;
		Result.DepthCm = FMath::Max(Result.DepthCm, FMath::Clamp(LayerDepthCm, 0.0, static_cast<double>(Dimensions.X)));
	}

	Result.DestroyedCells = Target->GetDestroyedInstanceCount();
	Result.bHitTarget = Result.DamagedCells > 0 || Result.bStoppedInside || Result.bRicocheted;
	Result.bPerforated = Result.bPerforated && Result.DamagedCells > 0;
	Result.bTimedOut = !bShotEnded;

	// Every shot is aimed at the target; passing it without any contact means the setup failed, not the physics
	if (!Result.bHitTarget && !Result.bTimedOut)
	{
		Result.bValid = false;
		Result.FailureReason = TEXT("projectile passed the target without any contact (no overlap events)");
	}
	return Result;
}

void SaveRealShotResult(const FString& TestName, const FRealShotSetup& Setup, const FRealShotResult& Result)
{
	const FString FilePath = FPaths::ProjectSavedDir() / TEXT("Tests") / TEXT("RealFunctionalShots.csv");

	FString Text;
	if (!IFileManager::Get().FileExists(*FilePath))
		Text += TEXT("Time;Test;Profile;ProjectileMaterial;TargetMaterial;ThicknessCm;SpeedMs;AngleDeg;TimeStep;Hit;Stopped;Perforated;Ricochet;TimedOut;ImpactSpeedMs;DepthCm;ExitSpeedMs;RemovedEnergyJ;DamagedCells;DestroyedCells;Steps\n");

	Text += FString::Printf(TEXT("%s;%s;%s;%s;%s;%d;%.2f;%.2f;%.6f;%d;%d;%d;%d;%d;%.3f;%.4f;%.3f;%.3f;%d;%d;%d\n"),
		*FDateTime::Now().ToString(), *TestName,
		*Setup.ProfileName, *Setup.ProjectileMaterialName, *Setup.TargetMaterialName,
		Setup.TargetDimensions.X, Setup.SpeedMs, Setup.AngleDeg, Setup.TimeStep,
		static_cast<int32>(Result.bHitTarget), static_cast<int32>(Result.bStoppedInside), static_cast<int32>(Result.bPerforated),
		static_cast<int32>(Result.bRicocheted), static_cast<int32>(Result.bTimedOut),
		Result.ImpactSpeedMs, Result.DepthCm, Result.ExitSpeedMs, Result.RemovedEnergyJ, Result.DamagedCells, Result.DestroyedCells, Result.Steps);

	FFileHelper::SaveStringToFile(Text, *FilePath, FFileHelper::EEncodingOptions::AutoDetect, &IFileManager::Get(), FILEWRITE_Append);
}

#endif
