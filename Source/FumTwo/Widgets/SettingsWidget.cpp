// Fill out your copyright notice in the Description page of Project Settings.


#include "SettingsWidget.h"
#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/SpinBox.h"
#include "Components/ComboBoxString.h"
#include "GameFramework/GameUserSettings.h"
#include "Kismet/KismetSystemLibrary.h"
#include "../GameSettings/GameSettings.h"
#include "../GameSettings/SettingsSubsystem.h"
#include "FumTwo/Weapons/RealProjectile.h"

namespace
{
	// Option index == overall scalability level
	const TCHAR* PresetLabels[] = { TEXT("Low"), TEXT("Medium"), TEXT("High"), TEXT("Epic") };
	constexpr int32 PresetCount = UE_ARRAY_COUNT(PresetLabels);
}

void USettingsWidget::NativeConstruct()
{
	Super::NativeConstruct();
	SetIsFocusable(true);

	FillOptions();

	LoadGameSettings();
	LoadGraphicsSettings();
	
	if (CheckDrawLine)
		CheckDrawLine->SetCheckedState(ARealProjectile::bDrawLine ? ECheckBoxState::Checked : ECheckBoxState::Unchecked);

	if (ButtonApply)
		ButtonApply->OnClicked.AddUniqueDynamic(this, &USettingsWidget::OnApplyClicked);

	if (ButtonBack)
		ButtonBack->OnClicked.AddUniqueDynamic(this, &USettingsWidget::OnBackClicked);
}

void USettingsWidget::OnApplyClicked()
{
	SaveGameSettings();
	SaveGraphicsSettings();
	
	if (CheckDrawLine)
		ARealProjectile::bDrawLine = CheckDrawLine->IsChecked();
}

void USettingsWidget::OnBackClicked()
{
	LoadGameSettings();
	LoadGraphicsSettings();

	OnBack.ExecuteIfBound();
}

void USettingsWidget::FillOptions()
{
	if (ComboGraphicsPreset)
	{
		ComboGraphicsPreset->ClearOptions();
		for (const TCHAR* Label : PresetLabels)
			ComboGraphicsPreset->AddOption(Label);
	}

	if (ComboResolution)
	{
		ResolutionValues.Reset();
		if (!UKismetSystemLibrary::GetSupportedFullscreenResolutions(ResolutionValues) || ResolutionValues.IsEmpty())
			UKismetSystemLibrary::GetConvenientWindowedResolutions(ResolutionValues);

		if (const UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings())
			ResolutionValues.AddUnique(Settings->GetScreenResolution());

		ResolutionValues.Sort([](const FIntPoint& A, const FIntPoint& B)
		{
			return A.X != B.X ? A.X < B.X : A.Y < B.Y;
		});
		
		ComboResolution->ClearOptions();
		for (const FIntPoint& Resolution : ResolutionValues)
			ComboResolution->AddOption(FString::Printf(TEXT("%d x %d"), Resolution.X, Resolution.Y));
	}

	if (SpinFrameRateLimit)
	{
		SpinFrameRateLimit->SetMinValue(0.f);
		SpinFrameRateLimit->SetMinSliderValue(0.f);
		SpinFrameRateLimit->SetDelta(1.f);
		SpinFrameRateLimit->SetMaxFractionalDigits(0);
	}
}

void USettingsWidget::LoadGameSettings() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (!GameInstance)
		return;

	const auto SettingsSubsystem = GameInstance->GetSubsystem<USettingsSubsystem>();
	if (!SettingsSubsystem)
		return;

	const auto& MySettings = SettingsSubsystem->GetSettings();

	if (SpinSensitivity)
		SpinSensitivity->SetValue(MySettings.Sensitivity);

	if (SpinFov)
		SpinFov->SetValue(MySettings.FieldOfView);
}

void USettingsWidget::SaveGameSettings() const
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (!GameInstance)
		return;

	const auto SettingsSubsystem = GameInstance->GetSubsystem<USettingsSubsystem>();
	if (!SettingsSubsystem)
		return;

	auto GameSettings = SettingsSubsystem->GetSettings();

	if (SpinSensitivity)
		GameSettings.Sensitivity = SpinSensitivity->GetValue();

	if (SpinFov)
		GameSettings.FieldOfView = SpinFov->GetValue();

	SettingsSubsystem->ApplySettings(GameSettings);
}

void USettingsWidget::LoadGraphicsSettings() const
{
	const UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
	if (!Settings)
		return;

	if (ComboGraphicsPreset)
	{
		const int32 Level = Settings->GetOverallScalabilityLevel();
		if (Level >= 0 && Level < PresetCount)
			ComboGraphicsPreset->SetSelectedIndex(Level);
		else
			ComboGraphicsPreset->ClearSelection();
	}

	if (ComboResolution)
	{
		const int32 Index = ResolutionValues.IndexOfByKey(Settings->GetScreenResolution());
		if (Index != INDEX_NONE)
			ComboResolution->SetSelectedIndex(Index);
	}

	if (SpinFrameRateLimit)
		SpinFrameRateLimit->SetValue(Settings->GetFrameRateLimit());

	if (CheckFullscreen)
		CheckFullscreen->SetIsChecked(Settings->GetFullscreenMode() != EWindowMode::Windowed);
}

void USettingsWidget::SaveGraphicsSettings() const
{
	UGameUserSettings* Settings = UGameUserSettings::GetGameUserSettings();
	if (!Settings)
		return;

	if (ComboGraphicsPreset)
	{
		const int32 Level = ComboGraphicsPreset->GetSelectedIndex();
		if (Level >= 0 && Level < PresetCount)
			Settings->SetOverallScalabilityLevel(Level);
	}

	if (ComboResolution && ResolutionValues.IsValidIndex(ComboResolution->GetSelectedIndex()))
		Settings->SetScreenResolution(ResolutionValues[ComboResolution->GetSelectedIndex()]);

	if (SpinFrameRateLimit)
		Settings->SetFrameRateLimit(FMath::Max(0.f, FMath::RoundToFloat(SpinFrameRateLimit->GetValue())));

	if (CheckFullscreen)
		Settings->SetFullscreenMode(CheckFullscreen->IsChecked() ? EWindowMode::Fullscreen : EWindowMode::Windowed);

	// VSync is always off
	Settings->SetVSyncEnabled(false);

	// Applies everything and writes it to GameUserSettings.ini; the engine loads that file on startup
	Settings->ApplySettings(false);
}
