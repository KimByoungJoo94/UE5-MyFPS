#pragma once

#include "Engine/DataTable.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "UObject/SoftObjectPtr.h"
#include "MyItemTableRowData.generated.h"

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
	Consumable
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
	TSubclassOf<AMyWeapon> WeaponClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Ammo",
		meta = (Categories = "Weapon.Type", EditCondition = "ItemType == EMyItemType::Ammo", EditConditionHides))
	FGameplayTag AmmoWeaponTypeTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Consumable",
		meta = (EditCondition = "ItemType == EMyItemType::Consumable", EditConditionHides))
	TSubclassOf<UGameplayEffect> ConsumeEffectClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Item|Consumable",
		meta = (EditCondition = "ItemType == EMyItemType::Consumable", EditConditionHides))
	float EffectMagnitude = 0.0f;
};
