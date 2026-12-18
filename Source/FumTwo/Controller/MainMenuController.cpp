// Fill out your copyright notice in the Description page of Project Settings.

#include "MainMenuController.h"
#include "../Widgets/MainMenuWidget.h"
#include "GameFramework/GameUserSettings.h"

namespace
{
	constexpr float FrameRateLimit = 60.f;

	void ApplyDefaultGraphicsSettings()
	{
		if (FPlatformProcess::IsFirstInstance())
			return;

		UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
		if (!Settings)
			return;

		if (Settings->GetLastGPUBenchmarkResult() < 0.f)
		{
			Settings->RunHardwareBenchmark();
			Settings->ApplyHardwareBenchmarkResults();
		}

		Settings->SetFrameRateLimit(FrameRateLimit);
		Settings->ApplySettings(false);
	}
}

AMainMenuController::AMainMenuController()
{
	PrimaryActorTick.bCanEverTick = true;
}

void AMainMenuController::BeginPlay()
{
	Super::BeginPlay();

	if (GIsFirstInstance)
		ApplyDefaultGraphicsSettings();

	bShowMouseCursor  = true;

	FInputModeUIOnly InputMode;
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);

	SetInputMode(InputMode);
	
	MainMenuWidget = CreateWidget<UMainMenuWidget>(this, MainMenuWidgetClass);
	MainMenuWidget->AddToViewport();
}

void AMainMenuController::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

