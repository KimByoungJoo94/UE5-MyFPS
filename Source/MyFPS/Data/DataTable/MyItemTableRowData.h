#pragma once

#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "MyItemTableRowData.generated.h"

class AMyGrenadeProjectile;
class AMyWeapon;
class UGameplayEffect;
class UMaterialInterface;
class UStaticMesh;
class UTexture2D;

UENUM(BlueprintType)
enum class EMyItemType : uint8
{
	Weapon,
	Ammo,
	Consumable,
	Throwable
};

USTRUCT(BlueprintType)
struct MYFPS_API FMyWeaponItemData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon")
	TSubclassOf<AMyWeapon> WeaponClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Combat")
	FName AttackRowName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Recoil")
	FName DefaultRecoilRowName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Weapon|Recoil", meta = (Categories = "State"))
	TMap<FGameplayTag, FName> StateRecoilRowMap;
};

USTRUCT(BlueprintType)
struct MYFPS_API FMyAmmoItemData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Ammo", meta = (Categories = "Weapon.Type"))
	FGameplayTag WeaponTypeTag;
};

USTRUCT(BlueprintType)
struct MYFPS_API FMyConsumableItemData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Consumable")
	TSubclassOf<UGameplayEffect> ConsumeEffectClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Consumable")
	float EffectMagnitude = 0.0f;
};

USTRUCT(BlueprintType)
struct MYFPS_API FMyThrowableItemData
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Throwable")
	TSubclassOf<AMyGrenadeProjectile> ProjectileClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Throwable|Combat")
	FName AttackRowName = NAME_None;

	UPROPERTY(EditAnywhere, Category = "Throwable", meta = (ClampMin = "0", ClampMax = "127"))
	int8 AutoEquipPriority = 100;
};

USTRUCT(BlueprintType)
struct MYFPS_API FMyItemTableRowData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	EMyItemType ItemType = EMyItemType::Weapon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item")
	TSoftObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Field")
	TSoftObjectPtr<UStaticMesh> FieldMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Field")
	TSoftObjectPtr<UMaterialInterface> FieldMeshMaterial;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Field")
	FVector FieldMeshScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item", meta = (ClampMin = "1"))
	int32 MaxStackCount = 1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Weapon",
		meta = (EditCondition = "ItemType == EMyItemType::Weapon", EditConditionHides))
	FMyWeaponItemData WeaponData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Ammo",
		meta = (EditCondition = "ItemType == EMyItemType::Ammo", EditConditionHides))
	FMyAmmoItemData AmmoData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Consumable",
		meta = (EditCondition = "ItemType == EMyItemType::Consumable", EditConditionHides))
	FMyConsumableItemData ConsumableData;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Throwable",
		meta = (EditCondition = "ItemType == EMyItemType::Throwable", EditConditionHides))
	FMyThrowableItemData ThrowableData;
};
