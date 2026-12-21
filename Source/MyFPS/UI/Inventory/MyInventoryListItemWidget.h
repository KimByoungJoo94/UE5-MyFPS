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
	void SetInventoryItem(const FMyInventoryItem& InItem);
	const FMyInventoryItem& GetInventoryItem() const { return CachedItem; }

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
	bool bCachedSelected = false;
};
