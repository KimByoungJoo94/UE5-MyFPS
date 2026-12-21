#pragma once

#include "Components/ActorComponent.h"
#include "GameplayAbilitySpecHandle.h"
#include "MyEquipmentComponent.generated.h"

class AMyWeapon;
class UAbilitySystemComponent;
class UMyInventoryComponent;

DECLARE_MULTICAST_DELEGATE(FOnEquippedWeaponChanged);
DECLARE_MULTICAST_DELEGATE(FOnWeaponSlotsChanged);

UCLASS()
class MYFPS_API UMyEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	static constexpr int32 MaxWeaponSlots = 4;

	UMyEquipmentComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	AMyWeapon* GetEquippedWeapon() const { return EquippedWeapon; }
	const TArray<int32>& GetWeaponSlots() const { return WeaponSlots; }
	int32 GetActiveSlotIndex() const { return ActiveSlotIndex; }
	int32 FindFirstEmptySlot() const;

	bool AssignItemToSlot(int32 InSlotIndex, int32 InItemInstanceId);
	bool ClearSlot(int32 InSlotIndex);
	void RequestAssignItemToSlot(int32 InSlotIndex, int32 InItemInstanceId);
	void RequestClearSlot(int32 InSlotIndex);
	bool ActivateSlot(int32 InSlotIndex);
	void RequestActivateSlot(int32 InSlotIndex);

public:
	FOnEquippedWeaponChanged OnEquippedWeaponChanged;
	FOnWeaponSlotsChanged OnWeaponSlotsChanged;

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

	UFUNCTION()
	void OnRep_EquippedWeapon();

	UFUNCTION()
	void OnRep_WeaponSlots();

	UFUNCTION()
	void OnRep_ActiveSlotIndex();

	void HandleInventoryWeaponAdded(int32 InItemInstanceId);
	void HandleEquippedWeaponAmmoChanged(int32 InCurrentAmmo, int32 InMaxAmmo);
	void SyncEquippedWeaponAmmoToInventory();

	AMyWeapon* SpawnAndAttachWeapon(TSubclassOf<AMyWeapon> InWeaponClass, int32 InInitialAmmo);
	void UnequipCurrentWeapon();
	void GrantWeaponAbilities(AMyWeapon* InWeapon);
	void ClearGrantedWeaponAbilities();
	UMyInventoryComponent* ResolveInventoryComponent() const;

private:
	UPROPERTY(ReplicatedUsing = OnRep_WeaponSlots, VisibleInstanceOnly, Category = "Equipment")
	TArray<int32> WeaponSlots;

	UPROPERTY(ReplicatedUsing = OnRep_ActiveSlotIndex, VisibleInstanceOnly, Category = "Equipment")
	int32 ActiveSlotIndex = INDEX_NONE;

	UPROPERTY(ReplicatedUsing = OnRep_EquippedWeapon, VisibleInstanceOnly, Category = "Equipment")
	TObjectPtr<AMyWeapon> EquippedWeapon;

	int32 EquippedItemInstanceId = INDEX_NONE;

	TWeakObjectPtr<UMyInventoryComponent> BoundInventoryComponent;
	FDelegateHandle InventoryWeaponAddedHandle;
	FDelegateHandle ServerWeaponAmmoChangedHandle;

	TWeakObjectPtr<UAbilitySystemComponent> GrantedAbilitySystemComponent;
	TArray<FGameplayAbilitySpecHandle> GrantedWeaponAbilityHandles;
};
