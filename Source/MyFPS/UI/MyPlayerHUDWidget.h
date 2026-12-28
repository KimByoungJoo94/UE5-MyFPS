#pragma once

#include "Blueprint/UserWidget.h"
#include "MyPlayerHUDWidget.generated.h"

enum class EMyWeaponFireMode : uint8;

class UProgressBar;
class UTextBlock;
class UWidget;

UCLASS()
class MYFPS_API UMyPlayerHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void UpdateHealth(float InCurrentHealth, float InMaxHealth);
	void UpdateAmmo(bool bInHasWeapon, int32 InCurrentAmmo, int32 InReserveAmmo);
	void UpdateFireMode(bool bInHasWeapon, EMyWeaponFireMode InFireMode);
	void UpdateInteractionPrompt(bool bInVisible, const FText& InPromptText);

protected:
	virtual void NativeConstruct() override;

	UFUNCTION(BlueprintImplementableEvent, Category = "HUD", meta = (DisplayName = "On Health Changed"))
	void BP_OnHealthChanged(float InCurrentHealth, float InMaxHealth, float InHealthPercent);

	UFUNCTION(BlueprintImplementableEvent, Category = "HUD", meta = (DisplayName = "On Ammo Changed"))
	void BP_OnAmmoChanged(bool bInHasWeapon, int32 InCurrentAmmo, int32 InReserveAmmo);

	UFUNCTION(BlueprintImplementableEvent, Category = "HUD", meta = (DisplayName = "On Fire Mode Changed"))
	void BP_OnFireModeChanged(bool bInHasWeapon, EMyWeaponFireMode InFireMode);

	UFUNCTION(BlueprintImplementableEvent, Category = "HUD", meta = (DisplayName = "On Interaction Prompt Changed"))
	void BP_OnInteractionPromptChanged(bool bInVisible, const FText& InPromptText);

private:
	void RefreshHealthWidgets();
	void RefreshAmmoWidgets();
	void RefreshFireModeWidgets();
	void RefreshInteractionWidgets();

protected:
	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> HealthProgressBar;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HealthText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> AmmoContainer;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> FireModeText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> AmmoText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> InteractionContainer;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> InteractionPromptText;

private:
	float CachedCurrentHealth = 100.0f;
	float CachedMaxHealth = 100.0f;
	bool bCachedHasWeapon = false;
	int32 CachedCurrentAmmo = 0;
	int32 CachedReserveAmmo = 0;
	EMyWeaponFireMode CachedFireMode{};
	bool bCachedInteractionVisible = false;
	FText CachedInteractionText;
};
