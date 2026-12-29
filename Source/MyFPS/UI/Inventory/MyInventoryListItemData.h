#pragma once

#include "UObject/Object.h"
#include "Item/MyInventoryTypes.h"
#include "MyInventoryListItemData.generated.h"

UCLASS(BlueprintType)
class MYFPS_API UMyInventoryListItemData : public UObject
{
	GENERATED_BODY()

public:
	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	FMyInventoryItem Item;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	int32 AssignedSlotIndex = INDEX_NONE;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory")
	bool bIsEquippedThrowable = false;
};
