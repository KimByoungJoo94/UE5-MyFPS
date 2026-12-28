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
	void UpdateCrosshair(bool bInVisible, float InOpacity = 1.0f);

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
	void RefreshCrosshairWidgets();

protected:
	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UWidget> CrosshairContainer;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthProgressBar;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> HealthText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UWidget> AmmoContainer;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> FireModeText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> AmmoText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UWidget> InteractionContainer;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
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
	bool bCachedCrosshairVisible = true;
	float CachedCrosshairOpacity = 1.0f;
};
