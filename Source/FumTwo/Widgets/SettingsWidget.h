// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "SettingsWidget.generated.h"

class UComboBoxString;
class UCheckBox;
class UButton;
class USpinBox;

DECLARE_DELEGATE(FOnBackDelegate);

UCLASS()
class FUMTWO_API USettingsWidget : public UUserWidget
{
	GENERATED_BODY()

	// --- Gameplay ---
	UPROPERTY(EditAnywhere, meta = (BindWidget))
	USpinBox* SpinSensitivity{};

	UPROPERTY(EditAnywhere, meta = (BindWidget))
	USpinBox* SpinFov{};

	// --- Graphics ---
	UPROPERTY(EditAnywhere, meta = (BindWidget))
	UComboBoxString* ComboGraphicsPreset{};

	UPROPERTY(EditAnywhere, meta = (BindWidget))
	UComboBoxString* ComboResolution{};
	
	TArray<FIntPoint> ResolutionValues{};

	UPROPERTY(EditAnywhere, meta = (BindWidget))
	USpinBox* SpinFrameRateLimit{};

	UPROPERTY(EditAnywhere, meta = (BindWidget))
	UCheckBox* CheckFullscreen{};
	
	// --- Debug options ---
	UPROPERTY(EditAnywhere, meta = (BindWidget))
	UCheckBox* CheckDrawLine{};

	// --- Buttons ---
	UPROPERTY(EditAnywhere, meta = (BindWidget))
	UButton* ButtonApply{};

	UPROPERTY(EditAnywhere, meta = (BindWidget))
	UButton* ButtonBack{};

public:
	FOnBackDelegate OnBack{};

protected:
	virtual void NativeConstruct() override;

private:

	UFUNCTION()
	void OnApplyClicked();

	UFUNCTION()
	void OnBackClicked();

	void FillOptions();

	void LoadGameSettings() const;
	void SaveGameSettings() const;

	void LoadGraphicsSettings() const;
	void SaveGraphicsSettings() const;
};
