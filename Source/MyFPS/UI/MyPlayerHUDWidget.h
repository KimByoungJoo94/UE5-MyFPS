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
	void UpdateThrowable(bool bInHasThrowable, const FText& InThrowableName, int32 InThrowableCount);
	void UpdateInteractionPrompt(bool bInVisible, const FText& InPromptText);
	void UpdateCrosshair(bool bInVisible, float InOpacity = 1.0f);
	void UpdateRespawnCountdown(bool bInVisible, float InRemainingSeconds);

protected:
	virtual void NativeConstruct() override;

private:
	void RefreshHealthWidgets();
	void RefreshAmmoWidgets();
	void RefreshFireModeWidgets();
	void RefreshGrenadeWidgets();
	void RefreshInteractionWidgets();
	void RefreshCrosshairWidgets();
	void RefreshRespawnWidgets();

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
	TObjectPtr<UWidget> GrenadeContainer;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> GrenadeLabel;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> GrenadeCountText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UWidget> InteractionContainer;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidget))
	TObjectPtr<UTextBlock> InteractionPromptText;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> RespawnContainer;

	UPROPERTY(BlueprintReadOnly, Category = "HUD", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RespawnCountdownText;

private:
	float CachedCurrentHealth = 100.0f;
	float CachedMaxHealth = 100.0f;
	bool bCachedHasWeapon = false;
	int32 CachedCurrentAmmo = 0;
	int32 CachedReserveAmmo = 0;
	EMyWeaponFireMode CachedFireMode{};
	bool bCachedHasThrowable = false;
	FText CachedThrowableName;
	int32 CachedGrenadeCount = 0;
	bool bCachedInteractionVisible = false;
	FText CachedInteractionText;
	bool bCachedCrosshairVisible = true;
	float CachedCrosshairOpacity = 1.0f;
	bool bCachedRespawnVisible = false;
	int32 CachedRespawnSeconds = 0;
};
