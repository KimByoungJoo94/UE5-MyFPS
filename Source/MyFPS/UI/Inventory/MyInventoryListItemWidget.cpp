#include "UI/Inventory/MyInventoryListItemWidget.h"

#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"

#include "Data/DataTable/MyItemTableRowData.h"
#include "Subsystem/MyGameDataSubsystem.h"
#include "UI/Inventory/MyInventoryListItemData.h"
#include "Weapon/MyWeapon.h"

void UMyInventoryListItemWidget::SetInventoryEntry(const FMyInventoryItem& InItem, int32 InAssignedSlotIndex)
{
	CachedItem = InItem;
	CachedAssignedSlotIndex = InAssignedSlotIndex;
	RefreshEntryVisual();
	BP_OnInventoryItemUpdated(CachedItem);
}

void UMyInventoryListItemWidget::SetInventoryItem(const FMyInventoryItem& InItem)
{
	SetInventoryEntry(InItem, INDEX_NONE);
}

void UMyInventoryListItemWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ItemBorder == nullptr)
	{
		ItemBorder = Cast<UBorder>(GetWidgetFromName(TEXT("ItemBorder")));
	}

	if (ItemIconImage == nullptr)
	{
		ItemIconImage = Cast<UImage>(GetWidgetFromName(TEXT("ItemIconImage")));
	}

	if (ItemNameText == nullptr)
	{
		ItemNameText = Cast<UTextBlock>(GetWidgetFromName(TEXT("ItemNameText")));
	}

	if (ItemCountText == nullptr)
	{
		ItemCountText = Cast<UTextBlock>(GetWidgetFromName(TEXT("ItemCountText")));
	}

	RefreshEntryVisual();
	RefreshSelectionHighlight(bCachedSelected);
}

void UMyInventoryListItemWidget::NativeOnListItemObjectSet(UObject* ListItemObject)
{
	IUserObjectListEntry::NativeOnListItemObjectSet(ListItemObject);

	if (const UMyInventoryListItemData* ItemDataObject = Cast<UMyInventoryListItemData>(ListItemObject))
	{
		SetInventoryEntry(ItemDataObject->Item, ItemDataObject->AssignedSlotIndex);
	}
	else
	{
		SetInventoryEntry(FMyInventoryItem(), INDEX_NONE);
	}
}

void UMyInventoryListItemWidget::NativeOnEntryReleased()
{
	IUserObjectListEntry::NativeOnEntryReleased();

	bCachedSelected = false;
	CachedAssignedSlotIndex = INDEX_NONE;
	CachedItem = FMyInventoryItem();
	RefreshSelectionHighlight(false);
}

void UMyInventoryListItemWidget::NativeOnItemSelectionChanged(bool bIsSelected)
{
	IUserObjectListEntry::NativeOnItemSelectionChanged(bIsSelected);

	bCachedSelected = bIsSelected;
	RefreshSelectionHighlight(bIsSelected);
}

void UMyInventoryListItemWidget::RefreshEntryVisual()
{
	if (CachedItem.IsValid() == false)
	{
		if (ItemIconImage)
		{
			ItemIconImage->SetVisibility(ESlateVisibility::Hidden);
		}
		if (ItemNameText)
		{
			ItemNameText->SetText(FText::GetEmpty());
		}
		if (ItemCountText)
		{
			ItemCountText->SetText(FText::GetEmpty());
		}
		return;
	}

	const FMyItemTableRowData* RowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, CachedItem.ItemRowName);
	const FText EffectiveName = (RowData && RowData->DisplayName.IsEmpty() == false)
		? RowData->DisplayName
		: FText::FromName(CachedItem.ItemRowName);

	if (ItemIconImage)
	{
		UTexture2D* IconTexture = (RowData && RowData->Icon.IsNull() == false) ? RowData->Icon.LoadSynchronous() : nullptr;
		if (IconTexture)
		{
			ItemIconImage->SetBrushFromTexture(IconTexture, true);
			ItemIconImage->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			ItemIconImage->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	if (ItemNameText)
	{
		ItemNameText->SetText(EffectiveName);
	}

	if (ItemCountText)
	{
		if (RowData && RowData->ItemType == EMyItemType::Weapon)
		{
			const AMyWeapon* WeaponDefaults = RowData->WeaponData.WeaponClass ? RowData->WeaponData.WeaponClass.GetDefaultObject() : nullptr;
			const int32 MaxAmmo = WeaponDefaults ? WeaponDefaults->GetMaxMagazineAmmo() : 0;
			const FString AmmoString = (MaxAmmo > 0)
				? FString::Printf(TEXT("%d / %d"), CachedItem.SavedAmmo, MaxAmmo)
				: FString(TEXT("Weapon"));

			if (CachedAssignedSlotIndex != INDEX_NONE)
			{
				ItemCountText->SetText(FText::FromString(FString::Printf(TEXT("[Slot %d]  %s"), CachedAssignedSlotIndex + 1, *AmmoString)));
			}
			else
			{
				ItemCountText->SetText(FText::FromString(AmmoString));
			}
		}
		else
		{
			ItemCountText->SetText(FText::FromString(FString::Printf(TEXT("x%d"), CachedItem.StackCount)));
		}
	}
}

void UMyInventoryListItemWidget::RefreshSelectionHighlight(bool bInSelected)
{
	if (ItemBorder)
	{
		const FLinearColor BorderColor = bInSelected
			? FLinearColor(0.18f, 0.34f, 0.56f, 0.96f)
			: FLinearColor(0.08f, 0.10f, 0.14f, 0.92f);
		ItemBorder->SetBrushColor(BorderColor);
	}
}
