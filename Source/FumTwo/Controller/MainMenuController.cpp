// Fill out your copyright notice in the Description page of Project Settings.

#include "MainMenuController.h"
#include "../Widgets/MainMenuWidget.h"
#include "GameFramework/GameUserSettings.h"

namespace
{
	void ApplyLowestGraphicsSettings()
	{
		UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
		if (!Settings)
			return;

		Settings->SetOverallScalabilityLevel(0);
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

	if (FPlatformProcess::IsFirstInstance())
		ApplyLowestGraphicsSettings();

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

