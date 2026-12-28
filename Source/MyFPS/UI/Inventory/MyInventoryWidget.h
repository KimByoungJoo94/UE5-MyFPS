#pragma once

#include "Blueprint/UserWidget.h"
#include "MyInventoryWidget.generated.h"

class UBorder;
class UButton;
class UImage;
class UListView;
class UMyEquipmentComponent;
class UMyInventoryComponent;
class UTextBlock;

USTRUCT()
struct FMyWeaponSlotWidgetSet
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UBorder> SlotBorder;

	UPROPERTY(Transient)
	TObjectPtr<UButton> SlotAssignButton;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> SlotKeyBorder;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SlotKeyText;

	UPROPERTY(Transient)
	TObjectPtr<UImage> SlotIcon;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SlotNameText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SlotStateText;

	UPROPERTY(Transient)
	TObjectPtr<UButton> SlotClearButton;
};

UCLASS()
class MYFPS_API UMyInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UMyInventoryWidget(const FObjectInitializer& ObjectInitializer);

	void RefreshInventoryState(UMyInventoryComponent* InInventoryComponent, UMyEquipmentComponent* InEquipmentComponent);
	void RefreshInventoryItems(UMyInventoryComponent* InInventoryComponent);

public:
	FSimpleMulticastDelegate OnCloseRequested;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void CacheWidgetReferences();
	void BindWidgetEvents();
	void UnbindWidgetEvents();

	void OnItemListSelectionChanged(UObject* InSelectedItem);
	void OnItemListClicked(UObject* InClickedItem);

	void RefreshSelectedItemDetails();
	void RefreshWeaponSlotCards();

	void TryAssignSelectedItemToSlot(int32 InSlotIndex);
	void ClearWeaponSlot(int32 InSlotIndex);
	int32 FindAssignedSlotForItem(int32 InItemInstanceId) const;
	bool IsSelectedItemAssignableWeapon() const;

	UFUNCTION()
	void OnSlot1AssignButtonClicked();

	UFUNCTION()
	void OnSlot2AssignButtonClicked();

	UFUNCTION()
	void OnSlot3AssignButtonClicked();

	UFUNCTION()
	void OnSlot4AssignButtonClicked();

	UFUNCTION()
	void OnSlot1ClearButtonClicked();

	UFUNCTION()
	void OnSlot2ClearButtonClicked();

	UFUNCTION()
	void OnSlot3ClearButtonClicked();

	UFUNCTION()
	void OnSlot4ClearButtonClicked();

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidgetOptional))
	TObjectPtr<UListView> ItemList;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EmptyText;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidgetOptional))
	TObjectPtr<UImage> SelectedItemIcon;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SelectedItemNameText;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SelectedItemTypeText;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SelectedItemDescText;

private:
	UPROPERTY(Transient)
	TArray<FMyWeaponSlotWidgetSet> WeaponSlotWidgets;

	TWeakObjectPtr<UMyInventoryComponent> BoundInventoryComponent;
	TWeakObjectPtr<UMyEquipmentComponent> BoundEquipmentComponent;

	int32 SelectedItemInstanceId = INDEX_NONE;
	bool bIsRefreshingList = false;
};
