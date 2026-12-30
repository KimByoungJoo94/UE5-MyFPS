#pragma once

#include "GameFramework/PlayerController.h"
#include "MyPlayerController.generated.h"

enum class EMyWeaponFireMode : uint8;

class AMyWeapon;
class UAbilitySystemComponent;
class UMyEquipmentComponent;
class UMyInventoryComponent;
class UMyInventoryWidget;
class UMyPlayerHUDWidget;
struct FOnAttributeChangeData;

UCLASS(Config = Game)
class MYFPS_API AMyPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AMyPlayerController();

	virtual void AddCheats(bool bForce = false) override;
	virtual void PlayerTick(float DeltaTime) override;

	UMyPlayerHUDWidget* GetPlayerHUDWidget() const { return PlayerHUDWidget; }
	UMyInventoryWidget* GetInventoryWidget() const { return InventoryWidget; }

	bool IsInventoryOpen() const { return bIsInventoryOpen; }
	void ToggleInventory();
	void OpenInventory();
	void CloseInventory();

	void NotifyRespawnCountdownStarted(float InCountdownDuration);
	void NotifyRespawnCountdownStopped();

protected:
	virtual void BeginPlay() override;
	virtual void BeginPlayingState() override;
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;
	virtual void AcknowledgePossession(APawn* InPawn) override;
	virtual void OnRep_PlayerState() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void EnsurePlayerHUDInitialized();
	void EnsureInventoryWidgetInitialized();

	void BindPlayerHUDToAbilitySystem();
	void UnbindPlayerHUDFromAbilitySystem();
	void RefreshPlayerHUDHealth();
	UAbilitySystemComponent* ResolveAbilitySystemComponent() const;

	void BindPlayerHUDToEquipment();
	void UnbindPlayerHUDFromEquipment();
	void BindPlayerHUDToWeapon(AMyWeapon* InWeapon);
	void UnbindPlayerHUDFromWeapon();
	void RefreshPlayerHUDAmmo();
	void RefreshPlayerHUDFireMode();
	void RefreshPlayerHUDGrenadeCount();
	void RefreshPlayerHUDInteractionPrompt();
	void RefreshPlayerHUDCrosshair();
	void RefreshPlayerHUDRespawnCountdown();

	UFUNCTION(Client, Reliable)
	void ClientStartRespawnCountdown(float InCountdownDuration);

	UFUNCTION(Client, Reliable)
	void ClientStopRespawnCountdown();

	void BindToInventoryComponent();
	void UnbindFromInventoryComponent();
	void RefreshInventoryUI();

	void OnHealthAttributeChanged(const FOnAttributeChangeData& InChangeData);
	void OnMaxHealthAttributeChanged(const FOnAttributeChangeData& InChangeData);
	void OnEquippedWeaponChanged();
	void OnWeaponSlotArrayChanged();
	void OnWeaponAmmoChanged(int32 InCurrentAmmo, int32 InMaxAmmo);
	void OnWeaponFireModeChanged(EMyWeaponFireMode InFireMode);
	void OnInventoryChanged();
	void OnInventoryWidgetCloseRequested();

private:
	UPROPERTY(Config, EditDefaultsOnly, Category = "UI")
	TSubclassOf<UMyPlayerHUDWidget> PlayerHUDWidgetClass;

	UPROPERTY(Config, EditDefaultsOnly, Category = "UI")
	TSubclassOf<UMyInventoryWidget> InventoryWidgetClass;

	UPROPERTY(Transient)
	TObjectPtr<UMyPlayerHUDWidget> PlayerHUDWidget;

	UPROPERTY(Transient)
	TObjectPtr<UMyInventoryWidget> InventoryWidget;

	bool bIsInventoryOpen = false;

	TWeakObjectPtr<UAbilitySystemComponent> BoundAbilitySystemComponent;
	FDelegateHandle HealthChangedDelegateHandle;
	FDelegateHandle MaxHealthChangedDelegateHandle;

	TWeakObjectPtr<UMyEquipmentComponent> BoundEquipmentComponent;
	FDelegateHandle EquippedWeaponChangedDelegateHandle;
	FDelegateHandle WeaponSlotArrayChangedDelegateHandle;

	TWeakObjectPtr<AMyWeapon> BoundWeapon;
	FDelegateHandle WeaponAmmoChangedDelegateHandle;
	FDelegateHandle WeaponFireModeChangedDelegateHandle;

	TWeakObjectPtr<UMyInventoryComponent> BoundInventoryComponent;
	FDelegateHandle InventoryChangedDelegateHandle;

	bool bCachedInteractionVisible = false;
	FText CachedInteractionText;
	bool bCachedCrosshairVisible = true;
	float CachedCrosshairOpacity = 1.0f;
	bool bRespawnCountdownActive = false;
	double RespawnCountdownEndRealTime = 0.0;
};
