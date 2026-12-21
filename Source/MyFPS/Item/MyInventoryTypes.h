#pragma once

#include "CoreMinimal.h"
#include "MyInventoryTypes.generated.h"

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

	bool IsValid() const { return InstanceId != INDEX_NONE && ItemRowName.IsNone() == false && StackCount > 0; }
};
