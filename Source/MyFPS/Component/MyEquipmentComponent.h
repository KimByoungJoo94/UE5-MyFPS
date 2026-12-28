#pragma once

#include "Components/ActorComponent.h"
#include "GameplayAbilitySpecHandle.h"
#include "MyEquipmentComponent.generated.h"

enum class EMyWeaponFireMode : uint8;

class AMyWeapon;
class UAbilitySystemComponent;
class UMyInventoryComponent;

DECLARE_MULTICAST_DELEGATE(FOnEquippedWeaponChanged);
DECLARE_MULTICAST_DELEGATE(FOnWeaponSlotArrayChanged);

UCLASS()
class MYFPS_API UMyEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxWeaponSlotCount = 4;

	UMyEquipmentComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	AMyWeapon* GetEquippedWeapon() const { return EquippedWeapon; }
	const TArray<int32>& GetWeaponSlotArray() const { return WeaponSlotArray; }
	int32 GetActiveSlotIndex() const { return ActiveSlotIndex; }
	int32 FindFirstEmptySlot() const;

	bool AssignItemToSlot(int32 InSlotIndex, int32 InItemInstanceId);
	bool ClearSlot(int32 InSlotIndex);
	void RequestAssignItemToSlot(int32 InSlotIndex, int32 InItemInstanceId);
	void RequestClearSlot(int32 InSlotIndex);
	bool ActivateSlot(int32 InSlotIndex);
	void RequestActivateSlot(int32 InSlotIndex);
	bool ToggleEquippedWeaponFireMode();
	void RequestToggleFireMode();

public:
	FOnEquippedWeaponChanged OnEquippedWeaponChanged;
	FOnWeaponSlotArrayChanged OnWeaponSlotArrayChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION(Server, Reliable)
	void ServerAssignItemToSlot(int32 InSlotIndex, int32 InItemInstanceId);

	UFUNCTION(Server, Reliable)
	void ServerClearSlot(int32 InSlotIndex);

	UFUNCTION(Server, Reliable)
	void ServerActivateSlot(int32 InSlotIndex);

	UFUNCTION(Server, Reliable)
	void ServerToggleFireMode();

	UFUNCTION()
	void OnRep_EquippedWeapon();

	UFUNCTION()
	void OnRep_WeaponSlotArray();

	UFUNCTION()
	void OnRep_ActiveSlotIndex();

	void OnInventoryWeaponAdded(int32 InItemInstanceId);
	void OnServerWeaponAmmoChanged(int32 InCurrentAmmo, int32 InMaxAmmo);
	void OnServerWeaponFireModeChanged(EMyWeaponFireMode InFireMode);
	void SyncEquippedWeaponAmmoToInventory();
	void SyncEquippedWeaponFireModeToInventory();

	AMyWeapon* SpawnAndAttachWeapon(
		TSubclassOf<AMyWeapon> InWeaponClass,
		FName InItemRowName,
		int32 InInitialAmmo,
		EMyWeaponFireMode InInitialFireMode);
	void UnequipCurrentWeapon();
	void GrantWeaponAbilities(AMyWeapon* InWeapon);
	void ClearGrantedWeaponAbilities();
	UMyInventoryComponent* ResolveInventoryComponent() const;

private:
	UPROPERTY(ReplicatedUsing = OnRep_WeaponSlotArray, VisibleInstanceOnly, Category = "Equipment")
	TArray<int32> WeaponSlotArray;

	UPROPERTY(ReplicatedUsing = OnRep_ActiveSlotIndex, VisibleInstanceOnly, Category = "Equipment")
	int32 ActiveSlotIndex = INDEX_NONE;

	UPROPERTY(ReplicatedUsing = OnRep_EquippedWeapon, VisibleInstanceOnly, Category = "Equipment")
	TObjectPtr<AMyWeapon> EquippedWeapon;

	int32 EquippedItemInstanceId = INDEX_NONE;

	TWeakObjectPtr<UMyInventoryComponent> BoundInventoryComponent;
	FDelegateHandle InventoryWeaponAddedHandle;
	FDelegateHandle ServerWeaponAmmoChangedHandle;
	FDelegateHandle ServerWeaponFireModeChangedHandle;

	TWeakObjectPtr<UAbilitySystemComponent> GrantedAbilitySystemComponent;
	TArray<FGameplayAbilitySpecHandle> GrantedWeaponAbilityHandleArray;
};
