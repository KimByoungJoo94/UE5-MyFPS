#pragma once

#include "Blueprint/IUserObjectListEntry.h"
#include "Blueprint/UserWidget.h"
#include "Item/MyInventoryTypes.h"
#include "MyInventoryListItemWidget.generated.h"

class UBorder;
class UImage;
class UTextBlock;

UCLASS()
class MYFPS_API UMyInventoryListItemWidget : public UUserWidget, public IUserObjectListEntry
{
	GENERATED_BODY()

public:
	void SetInventoryEntry(const FMyInventoryItem& InItem, int32 InAssignedSlotIndex = INDEX_NONE);
	void SetInventoryItem(const FMyInventoryItem& InItem);
	const FMyInventoryItem& GetInventoryItem() const { return CachedItem; }
	int32 GetAssignedSlotIndex() const { return CachedAssignedSlotIndex; }

protected:
	virtual void NativeConstruct() override;
	virtual void NativeOnListItemObjectSet(UObject* ListItemObject) override;
	virtual void NativeOnEntryReleased() override;
	virtual void NativeOnItemSelectionChanged(bool bIsSelected) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory", meta = (DisplayName = "On Inventory Item Updated"))
	void BP_OnInventoryItemUpdated(const FMyInventoryItem& InItem);

private:
	void RefreshEntryVisual();
	void RefreshSelectionHighlight(bool bInSelected);

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidgetOptional))
	TObjectPtr<UBorder> ItemBorder;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidgetOptional))
	TObjectPtr<UImage> ItemIconImage;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemNameText;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemCountText;

private:
	FMyInventoryItem CachedItem;
	int32 CachedAssignedSlotIndex = INDEX_NONE;
	bool bCachedSelected = false;
};
