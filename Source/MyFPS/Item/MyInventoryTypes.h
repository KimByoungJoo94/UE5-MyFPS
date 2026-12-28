#pragma once

#include "MyInventoryTypes.generated.h"

enum class EMyWeaponFireMode : uint8;

USTRUCT(BlueprintType)
struct MYFPS_API FMyInventoryItem
{
	GENERATED_BODY()

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory")
	int32 InstanceId = INDEX_NONE;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory")
	FName ItemRowName = NAME_None;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory")
	int32 StackCount = 1;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory")
	int32 SavedAmmo = 0;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory")
	bool bHasSavedFireMode = false;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Inventory")
	EMyWeaponFireMode SavedFireMode{};

	bool IsValid() const { return InstanceId != INDEX_NONE && ItemRowName.IsNone() == false && StackCount > 0; }
};
