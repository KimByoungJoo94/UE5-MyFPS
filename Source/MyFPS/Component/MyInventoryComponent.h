#pragma once

#include "Components/ActorComponent.h"
#include "Item/MyInventoryTypes.h"
#include "MyInventoryComponent.generated.h"

enum class EMyWeaponFireMode : uint8;
struct FGameplayTag;
struct FMyItemTableRowData;

DECLARE_MULTICAST_DELEGATE(FOnInventoryChanged);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnInventoryWeaponAdded, int32 /*InInstanceId*/);

UCLASS()
class MYFPS_API UMyInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMyInventoryComponent();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	const TArray<FMyInventoryItem>& GetItems() const { return Items; }
	const FMyInventoryItem* FindItemById(int32 InInstanceId) const;
	const FMyItemTableRowData* FindItemRowData(int32 InInstanceId) const;
	int32 GetAmmoCountByWeaponType(const FGameplayTag& InWeaponTypeTag) const;

	int32 AddItem(FName InItemRowName, int32 InCount = 1, int32 InInitialAmmo = INDEX_NONE);
	bool RemoveItemById(int32 InInstanceId, int32 InCount = 1);
	int32 ConsumeAmmoByWeaponType(const FGameplayTag& InWeaponTypeTag, int32 InMaxAmountToConsume);
	bool UpdateWeaponSavedAmmo(int32 InInstanceId, int32 InSavedAmmo);
	bool UpdateWeaponSavedFireMode(int32 InInstanceId, EMyWeaponFireMode InSavedFireMode);

public:
	FOnInventoryChanged OnInventoryChanged;
	FOnInventoryWeaponAdded OnWeaponItemAdded;

private:
	UFUNCTION()
	void OnRep_Items();

	FMyInventoryItem* FindMutableItemById(int32 InInstanceId);

private:
	UPROPERTY(ReplicatedUsing = OnRep_Items, VisibleInstanceOnly, Category = "Inventory")
	TArray<FMyInventoryItem> Items;

	int32 NextInstanceId = 1;
};
