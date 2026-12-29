#include "UI/Inventory/MyInventoryWidget.h"

#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/ListView.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"

#include "Component/MyEquipmentComponent.h"
#include "Component/MyInventoryComponent.h"
#include "Data/DataTable/MyItemTableRowData.h"
#include "Subsystem/MyGameDataSubsystem.h"
#include "UI/Inventory/MyInventoryListItemData.h"
#include "Weapon/MyWeapon.h"

#define LOCTEXT_NAMESPACE "MyInventoryWidget"

UMyInventoryWidget::UMyInventoryWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UMyInventoryWidget::RefreshInventoryState(UMyInventoryComponent* InInventoryComponent, UMyEquipmentComponent* InEquipmentComponent)
{
	BoundInventoryComponent = InInventoryComponent;
	BoundEquipmentComponent = InEquipmentComponent;

	InitializeWeaponSlotWidgetArray();
	InitializeThrowableSlotWidgetSet();

	const TArray<FMyInventoryItem> EmptyItemArray;
	const TArray<FMyInventoryItem>& ItemArray = InInventoryComponent ? InInventoryComponent->GetItemArray() : EmptyItemArray;

	if (EmptyText)
	{
		EmptyText->SetVisibility(ItemArray.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	const int32 PreviousSelectedInstanceId = SelectedItemInstanceId;
	UMyInventoryListItemData* EntryToSelect = nullptr;
	UMyInventoryListItemData* FirstWeaponEntry = nullptr;
	UMyInventoryListItemData* FirstValidEntry = nullptr;

	if (ItemList)
	{
		TGuardValue<bool> RefreshGuard(bIsRefreshingList, true);

		ItemList->ClearListItems();
		for (const FMyInventoryItem& ItemEntry : ItemArray)
		{
			if (ItemEntry.IsValid() == false)
			{
				continue;
			}

			UMyInventoryListItemData* EntryData = NewObject<UMyInventoryListItemData>(this);
			EntryData->Item = ItemEntry;
			EntryData->AssignedSlotIndex = FindAssignedSlotForItem(ItemEntry.InstanceId);
			EntryData->bIsEquippedThrowable = IsItemEquippedThrowable(ItemEntry.ItemRowName);
			ItemList->AddItem(EntryData);

			if (FirstValidEntry == nullptr)
			{
				FirstValidEntry = EntryData;
			}

			if (FirstWeaponEntry == nullptr)
			{
				const FMyItemTableRowData* RowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, ItemEntry.ItemRowName);
				if (RowData && RowData->ItemType == EMyItemType::Weapon)
				{
					FirstWeaponEntry = EntryData;
				}
			}

			if (ItemEntry.InstanceId == PreviousSelectedInstanceId)
			{
				EntryToSelect = EntryData;
			}
		}

		if (EntryToSelect == nullptr)
		{
			EntryToSelect = FirstWeaponEntry ? FirstWeaponEntry : FirstValidEntry;
		}

		SelectedItemInstanceId = EntryToSelect ? EntryToSelect->Item.InstanceId : INDEX_NONE;
		ItemList->SetSelectedItem(EntryToSelect);
	}
	else
	{
		const FMyInventoryItem* FoundItem = InInventoryComponent ? InInventoryComponent->FindItemById(PreviousSelectedInstanceId) : nullptr;
		if (FoundItem == nullptr)
		{
			SelectedItemInstanceId = ItemArray.Num() > 0 ? ItemArray[0].InstanceId : INDEX_NONE;
		}
	}

	RefreshSelectedItemDetails();
	RefreshWeaponSlotCards();
	RefreshThrowableSlotCard();
}

void UMyInventoryWidget::RefreshInventoryItems(UMyInventoryComponent* InInventoryComponent)
{
	RefreshInventoryState(InInventoryComponent, BoundEquipmentComponent.Get());
}

void UMyInventoryWidget::NativeConstruct()
{
	Super::NativeConstruct();

	InitializeWeaponSlotWidgetArray();
	InitializeThrowableSlotWidgetSet();
	BindWidgetEvents();

	RefreshSelectedItemDetails();
	RefreshWeaponSlotCards();
	RefreshThrowableSlotCard();
}

void UMyInventoryWidget::NativeDestruct()
{
	UnbindWidgetEvents();

	Super::NativeDestruct();
}

FReply UMyInventoryWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.IsRepeat() == false)
	{
		const FKey PressedKey = InKeyEvent.GetKey();
		if (PressedKey == EKeys::Tab)
		{
			OnCloseRequested.Broadcast();
			return FReply::Handled();
		}

		if (PressedKey == EKeys::One || PressedKey == EKeys::NumPadOne)
		{
			TryAssignSelectedItemToSlot(0);
			return FReply::Handled();
		}
		if (PressedKey == EKeys::Two || PressedKey == EKeys::NumPadTwo)
		{
			TryAssignSelectedItemToSlot(1);
			return FReply::Handled();
		}
		if (PressedKey == EKeys::Three || PressedKey == EKeys::NumPadThree)
		{
			TryAssignSelectedItemToSlot(2);
			return FReply::Handled();
		}
		if (PressedKey == EKeys::Four || PressedKey == EKeys::NumPadFour)
		{
			TryAssignSelectedItemToSlot(3);
			return FReply::Handled();
		}
		if (PressedKey == EKeys::Q)
		{
			TryAssignSelectedItemToThrowableSlot();
			return FReply::Handled();
		}
	}

	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

void UMyInventoryWidget::InitializeWeaponSlotWidgetArray()
{
	WeaponSlotWidgetArray.SetNum(UMyEquipmentComponent::MaxWeaponSlotCount);
	for (int32 SlotIdx = 0; SlotIdx < UMyEquipmentComponent::MaxWeaponSlotCount; ++SlotIdx)
	{
		const int32 DisplayNumber = SlotIdx + 1;
		FMyWeaponSlotWidgetSet& SlotSet = WeaponSlotWidgetArray[SlotIdx];

		if (SlotSet.SlotBorder == nullptr)
		{
			SlotSet.SlotBorder = Cast<UBorder>(GetWidgetFromName(*FString::Printf(TEXT("SlotBorder_%d"), DisplayNumber)));
		}
		if (SlotSet.SlotAssignButton == nullptr)
		{
			SlotSet.SlotAssignButton = Cast<UButton>(GetWidgetFromName(*FString::Printf(TEXT("SlotAssignButton_%d"), DisplayNumber)));
		}
		if (SlotSet.SlotKeyBorder == nullptr)
		{
			SlotSet.SlotKeyBorder = Cast<UBorder>(GetWidgetFromName(*FString::Printf(TEXT("SlotKeyBorder_%d"), DisplayNumber)));
		}
		if (SlotSet.SlotKeyText == nullptr)
		{
			SlotSet.SlotKeyText = Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("SlotKeyText_%d"), DisplayNumber)));
		}
		if (SlotSet.SlotIcon == nullptr)
		{
			SlotSet.SlotIcon = Cast<UImage>(GetWidgetFromName(*FString::Printf(TEXT("SlotIcon_%d"), DisplayNumber)));
		}
		if (SlotSet.SlotNameText == nullptr)
		{
			SlotSet.SlotNameText = Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("SlotNameText_%d"), DisplayNumber)));
		}
		if (SlotSet.SlotStateText == nullptr)
		{
			SlotSet.SlotStateText = Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("SlotStateText_%d"), DisplayNumber)));
		}
		if (SlotSet.SlotClearButton == nullptr)
		{
			SlotSet.SlotClearButton = Cast<UButton>(GetWidgetFromName(*FString::Printf(TEXT("SlotClearButton_%d"), DisplayNumber)));
		}
	}
}

void UMyInventoryWidget::InitializeThrowableSlotWidgetSet()
{
	if (ThrowableSlotWidgetSet.SlotBorder == nullptr)
	{
		ThrowableSlotWidgetSet.SlotBorder = Cast<UBorder>(GetWidgetFromName(TEXT("SlotBorder_Q")));
	}
	if (ThrowableSlotWidgetSet.SlotAssignButton == nullptr)
	{
		ThrowableSlotWidgetSet.SlotAssignButton = Cast<UButton>(GetWidgetFromName(TEXT("SlotAssignButton_Q")));
	}
	if (ThrowableSlotWidgetSet.SlotKeyBorder == nullptr)
	{
		ThrowableSlotWidgetSet.SlotKeyBorder = Cast<UBorder>(GetWidgetFromName(TEXT("SlotKeyBorder_Q")));
	}
	if (ThrowableSlotWidgetSet.SlotKeyText == nullptr)
	{
		ThrowableSlotWidgetSet.SlotKeyText = Cast<UTextBlock>(GetWidgetFromName(TEXT("SlotKeyText_Q")));
	}
	if (ThrowableSlotWidgetSet.SlotIcon == nullptr)
	{
		ThrowableSlotWidgetSet.SlotIcon = Cast<UImage>(GetWidgetFromName(TEXT("SlotIcon_Q")));
	}
	if (ThrowableSlotWidgetSet.SlotNameText == nullptr)
	{
		ThrowableSlotWidgetSet.SlotNameText = Cast<UTextBlock>(GetWidgetFromName(TEXT("SlotNameText_Q")));
	}
	if (ThrowableSlotWidgetSet.SlotStateText == nullptr)
	{
		ThrowableSlotWidgetSet.SlotStateText = Cast<UTextBlock>(GetWidgetFromName(TEXT("SlotStateText_Q")));
	}
	if (ThrowableSlotWidgetSet.SlotClearButton == nullptr)
	{
		ThrowableSlotWidgetSet.SlotClearButton = Cast<UButton>(GetWidgetFromName(TEXT("SlotClearButton_Q")));
	}
}

void UMyInventoryWidget::BindWidgetEvents()
{
	UnbindWidgetEvents();

	if (ItemList)
	{
		ItemList->SetSelectionMode(ESelectionMode::Single);
		ItemList->OnItemSelectionChanged().AddUObject(this, &ThisClass::OnItemListSelectionChanged);
		ItemList->OnItemClicked().AddUObject(this, &ThisClass::OnItemListClicked);
	}

	if (WeaponSlotWidgetArray.IsValidIndex(0))
	{
		if (WeaponSlotWidgetArray[0].SlotAssignButton)
		{
			WeaponSlotWidgetArray[0].SlotAssignButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnSlot1AssignButtonClicked);
		}
		if (WeaponSlotWidgetArray[0].SlotClearButton)
		{
			WeaponSlotWidgetArray[0].SlotClearButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnSlot1ClearButtonClicked);
		}
	}

	if (WeaponSlotWidgetArray.IsValidIndex(1))
	{
		if (WeaponSlotWidgetArray[1].SlotAssignButton)
		{
			WeaponSlotWidgetArray[1].SlotAssignButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnSlot2AssignButtonClicked);
		}
		if (WeaponSlotWidgetArray[1].SlotClearButton)
		{
			WeaponSlotWidgetArray[1].SlotClearButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnSlot2ClearButtonClicked);
		}
	}

	if (WeaponSlotWidgetArray.IsValidIndex(2))
	{
		if (WeaponSlotWidgetArray[2].SlotAssignButton)
		{
			WeaponSlotWidgetArray[2].SlotAssignButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnSlot3AssignButtonClicked);
		}
		if (WeaponSlotWidgetArray[2].SlotClearButton)
		{
			WeaponSlotWidgetArray[2].SlotClearButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnSlot3ClearButtonClicked);
		}
	}

	if (WeaponSlotWidgetArray.IsValidIndex(3))
	{
		if (WeaponSlotWidgetArray[3].SlotAssignButton)
		{
			WeaponSlotWidgetArray[3].SlotAssignButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnSlot4AssignButtonClicked);
		}
		if (WeaponSlotWidgetArray[3].SlotClearButton)
		{
			WeaponSlotWidgetArray[3].SlotClearButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnSlot4ClearButtonClicked);
		}
	}

	if (ThrowableSlotWidgetSet.SlotAssignButton)
	{
		ThrowableSlotWidgetSet.SlotAssignButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnThrowableSlotAssignButtonClicked);
	}
	if (ThrowableSlotWidgetSet.SlotClearButton)
	{
		ThrowableSlotWidgetSet.SlotClearButton->OnClicked.AddUniqueDynamic(this, &ThisClass::OnThrowableSlotClearButtonClicked);
	}
}

void UMyInventoryWidget::UnbindWidgetEvents()
{
	if (ItemList)
	{
		ItemList->OnItemSelectionChanged().RemoveAll(this);
		ItemList->OnItemClicked().RemoveAll(this);
	}

	for (FMyWeaponSlotWidgetSet& SlotSet : WeaponSlotWidgetArray)
	{
		if (SlotSet.SlotAssignButton)
		{
			SlotSet.SlotAssignButton->OnClicked.RemoveAll(this);
		}
		if (SlotSet.SlotClearButton)
		{
			SlotSet.SlotClearButton->OnClicked.RemoveAll(this);
		}
	}

	if (ThrowableSlotWidgetSet.SlotAssignButton)
	{
		ThrowableSlotWidgetSet.SlotAssignButton->OnClicked.RemoveAll(this);
	}
	if (ThrowableSlotWidgetSet.SlotClearButton)
	{
		ThrowableSlotWidgetSet.SlotClearButton->OnClicked.RemoveAll(this);
	}
}

void UMyInventoryWidget::OnItemListSelectionChanged(UObject* InSelectedItem)
{
	if (bIsRefreshingList)
	{
		return;
	}

	const UMyInventoryListItemData* ItemData = Cast<UMyInventoryListItemData>(InSelectedItem);
	SelectedItemInstanceId = ItemData ? ItemData->Item.InstanceId : INDEX_NONE;

	RefreshSelectedItemDetails();
	RefreshWeaponSlotCards();
	RefreshThrowableSlotCard();
}

void UMyInventoryWidget::OnItemListClicked(UObject* InClickedItem)
{
	if (bIsRefreshingList)
	{
		return;
	}

	if (const UMyInventoryListItemData* ItemData = Cast<UMyInventoryListItemData>(InClickedItem))
	{
		SelectedItemInstanceId = ItemData->Item.InstanceId;
		if (ItemList && ItemList->GetSelectedItem() != InClickedItem)
		{
			ItemList->SetSelectedItem(InClickedItem);
		}

		RefreshSelectedItemDetails();
		RefreshWeaponSlotCards();
	}
}

void UMyInventoryWidget::RefreshSelectedItemDetails()
{
	const UMyInventoryComponent* InventoryComponent = BoundInventoryComponent.Get();
	const FMyInventoryItem* SelectedItem = InventoryComponent ? InventoryComponent->FindItemById(SelectedItemInstanceId) : nullptr;
	const FMyItemTableRowData* RowData = (SelectedItem && SelectedItem->IsValid())
		? UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, SelectedItem->ItemRowName)
		: nullptr;

	if (SelectedItem == nullptr || RowData == nullptr)
	{
		if (SelectedItemIcon)
		{
			SelectedItemIcon->SetVisibility(ESlateVisibility::Hidden);
		}
		if (SelectedItemNameText)
		{
			SelectedItemNameText->SetText(LOCTEXT("NoSelectionTitle", "No Item Selected"));
		}
		if (SelectedItemTypeText)
		{
			SelectedItemTypeText->SetText(LOCTEXT("NoSelectionSubtitle", "Select an item from the inventory list"));
		}
		if (SelectedItemDescText)
		{
			SelectedItemDescText->SetText(LOCTEXT(
				"NoSelectionHint",
				"Select a weapon on the left, then click a slot card below or press [1] - [4] to assign it."));
		}
		return;
	}

	if (SelectedItemIcon)
	{
		UTexture2D* IconTexture = RowData->Icon.IsNull() == false ? RowData->Icon.LoadSynchronous() : nullptr;
		if (IconTexture)
		{
			SelectedItemIcon->SetBrushFromTexture(IconTexture, true);
			SelectedItemIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			SelectedItemIcon->SetVisibility(ESlateVisibility::Hidden);
		}
	}

	if (SelectedItemNameText)
	{
		const FText EffectiveName = RowData->DisplayName.IsEmpty() == false
			? RowData->DisplayName
			: FText::FromName(SelectedItem->ItemRowName);
		SelectedItemNameText->SetText(EffectiveName);
	}

	if (SelectedItemTypeText)
	{
		if (RowData->ItemType == EMyItemType::Weapon)
		{
			const AMyWeapon* WeaponDefaults = RowData->WeaponData.WeaponClass ? RowData->WeaponData.WeaponClass.GetDefaultObject() : nullptr;
			const int32 MaxAmmo = WeaponDefaults ? WeaponDefaults->GetMaxMagazineAmmo() : 0;
			const int32 AssignedSlot = FindAssignedSlotForItem(SelectedItem->InstanceId);
			const FString SlotStatus = (AssignedSlot != INDEX_NONE)
				? FString::Printf(TEXT("Assigned to Slot %d"), AssignedSlot + 1)
				: FString(TEXT("Unassigned  •  Click Slot or Press [1]-[4]"));

			if (MaxAmmo > 0)
			{
				SelectedItemTypeText->SetText(FText::FromString(
					FString::Printf(TEXT("Weapon  |  Ammo %d / %d  |  %s"), SelectedItem->SavedAmmo, MaxAmmo, *SlotStatus)));
			}
			else
			{
				SelectedItemTypeText->SetText(FText::FromString(FString::Printf(TEXT("Weapon  |  %s"), *SlotStatus)));
			}
		}
		else if (RowData->ItemType == EMyItemType::Ammo)
		{
			const int32 MaxStack = FMath::Max(1, RowData->MaxStackCount);
			SelectedItemTypeText->SetText(FText::FromString(
				FString::Printf(TEXT("Ammo  |  Quantity: x%d / %d"), SelectedItem->StackCount, MaxStack)));
		}
		else if (RowData->ItemType == EMyItemType::Throwable)
		{
			const int32 MaxStack = FMath::Max(1, RowData->MaxStackCount);
			const bool bEquippedInQ = IsItemEquippedThrowable(SelectedItem->ItemRowName);
			const FString SlotStatus = bEquippedInQ
				? FString(TEXT("Assigned to Slot [Q]"))
				: FString(TEXT("Unassigned  •  Click [Q] Slot or Press [Q]"));
			SelectedItemTypeText->SetText(FText::FromString(
				FString::Printf(TEXT("Throwable  |  Quantity: x%d / %d  |  %s"), SelectedItem->StackCount, MaxStack, *SlotStatus)));
		}
		else
		{
			SelectedItemTypeText->SetText(FText::FromString(FString::Printf(TEXT("Quantity: x%d"), SelectedItem->StackCount)));
		}
	}

	if (SelectedItemDescText)
	{
		if (RowData->Description.IsEmpty() == false)
		{
			SelectedItemDescText->SetText(RowData->Description);
		}
		else
		{
			SelectedItemDescText->SetText(LOCTEXT("DefaultItemDesc", "No description available."));
		}
	}
}

void UMyInventoryWidget::RefreshWeaponSlotCards()
{
	const UMyInventoryComponent* InventoryComponent = BoundInventoryComponent.Get();
	const UMyEquipmentComponent* EquipmentComponent = BoundEquipmentComponent.Get();
	const TArray<int32> EmptySlotArray;
	const TArray<int32>& WeaponSlotArray = EquipmentComponent ? EquipmentComponent->GetWeaponSlotArray() : EmptySlotArray;
	const int32 ActiveSlotIndex = EquipmentComponent ? EquipmentComponent->GetActiveSlotIndex() : INDEX_NONE;
	const bool bCanAssignSelected = IsSelectedItemAssignableWeapon();

	for (int32 SlotIdx = 0; SlotIdx < WeaponSlotWidgetArray.Num(); ++SlotIdx)
	{
		FMyWeaponSlotWidgetSet& SlotSet = WeaponSlotWidgetArray[SlotIdx];
		const int32 AssignedItemId = WeaponSlotArray.IsValidIndex(SlotIdx) ? WeaponSlotArray[SlotIdx] : INDEX_NONE;
		const FMyInventoryItem* SlotItem = (InventoryComponent && AssignedItemId != INDEX_NONE)
			? InventoryComponent->FindItemById(AssignedItemId)
			: nullptr;
		const FMyItemTableRowData* RowData = (SlotItem && SlotItem->IsValid())
			? UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, SlotItem->ItemRowName)
			: nullptr;

		const bool bHasWeapon = (SlotItem != nullptr && RowData != nullptr);
		const bool bIsActiveSlot = (bHasWeapon && ActiveSlotIndex == SlotIdx);
		const bool bIsSelectedItemInThisSlot = (bHasWeapon && SelectedItemInstanceId != INDEX_NONE && AssignedItemId == SelectedItemInstanceId);

		if (SlotSet.SlotKeyText)
		{
			SlotSet.SlotKeyText->SetText(FText::AsNumber(SlotIdx + 1));
		}

		if (bHasWeapon)
		{
			if (SlotSet.SlotBorder)
			{
				const FLinearColor BorderColor = bIsActiveSlot
					? FLinearColor(0.11f, 0.24f, 0.40f, 0.96f)
					: (bIsSelectedItemInThisSlot
						? FLinearColor(0.12f, 0.17f, 0.26f, 0.95f)
						: FLinearColor(0.08f, 0.10f, 0.14f, 0.94f));
				SlotSet.SlotBorder->SetBrushColor(BorderColor);
			}

			if (SlotSet.SlotKeyBorder)
			{
				const FLinearColor KeyBadgeColor = bIsActiveSlot
					? FLinearColor(0.22f, 0.54f, 0.90f, 1.0f)
					: FLinearColor(0.16f, 0.20f, 0.28f, 1.0f);
				SlotSet.SlotKeyBorder->SetBrushColor(KeyBadgeColor);
			}

			if (SlotSet.SlotIcon)
			{
				UTexture2D* IconTexture = RowData->Icon.IsNull() == false ? RowData->Icon.LoadSynchronous() : nullptr;
				if (IconTexture)
				{
					SlotSet.SlotIcon->SetBrushFromTexture(IconTexture, true);
					SlotSet.SlotIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
				}
				else
				{
					SlotSet.SlotIcon->SetVisibility(ESlateVisibility::Hidden);
				}
			}

			if (SlotSet.SlotNameText)
			{
				const FText EffectiveName = RowData->DisplayName.IsEmpty() == false
					? RowData->DisplayName
					: FText::FromName(SlotItem->ItemRowName);
				SlotSet.SlotNameText->SetText(EffectiveName);
				SlotSet.SlotNameText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.97f, 1.0f, 1.0f)));
			}

			if (SlotSet.SlotStateText)
			{
				const AMyWeapon* WeaponDefaults = RowData->WeaponData.WeaponClass ? RowData->WeaponData.WeaponClass.GetDefaultObject() : nullptr;
				const int32 MaxAmmo = WeaponDefaults ? WeaponDefaults->GetMaxMagazineAmmo() : 0;
				const FString AmmoPart = (MaxAmmo > 0)
					? FString::Printf(TEXT("%d / %d"), SlotItem->SavedAmmo, MaxAmmo)
					: FString(TEXT("Weapon"));
				const FString StatePart = bIsActiveSlot ? TEXT("EQUIPPED") : TEXT("Assigned");

				SlotSet.SlotStateText->SetText(FText::FromString(FString::Printf(TEXT("%s   •   %s"), *AmmoPart, *StatePart)));
				SlotSet.SlotStateText->SetColorAndOpacity(FSlateColor(
					bIsActiveSlot
						? FLinearColor(0.48f, 0.80f, 1.0f, 1.0f)
						: FLinearColor(0.68f, 0.76f, 0.86f, 1.0f)));
			}

			if (SlotSet.SlotClearButton)
			{
				SlotSet.SlotClearButton->SetVisibility(ESlateVisibility::Visible);
			}
		}
		else
		{
			if (SlotSet.SlotBorder)
			{
				SlotSet.SlotBorder->SetBrushColor(FLinearColor(0.05f, 0.06f, 0.09f, 0.86f));
			}

			if (SlotSet.SlotKeyBorder)
			{
				SlotSet.SlotKeyBorder->SetBrushColor(FLinearColor(0.11f, 0.14f, 0.19f, 0.90f));
			}

			if (SlotSet.SlotIcon)
			{
				SlotSet.SlotIcon->SetVisibility(ESlateVisibility::Hidden);
			}

			if (SlotSet.SlotNameText)
			{
				SlotSet.SlotNameText->SetText(LOCTEXT("EmptySlotTitle", "Empty Slot"));
				SlotSet.SlotNameText->SetColorAndOpacity(FSlateColor(FLinearColor(0.48f, 0.54f, 0.62f, 1.0f)));
			}

			if (SlotSet.SlotStateText)
			{
				if (bCanAssignSelected)
				{
					SlotSet.SlotStateText->SetText(FText::FromString(
						FString::Printf(TEXT("Click or press [%d] to assign selected weapon"), SlotIdx + 1)));
				}
				else
				{
					SlotSet.SlotStateText->SetText(LOCTEXT("EmptySlotUnassigned", "Unassigned"));
				}
				SlotSet.SlotStateText->SetColorAndOpacity(FSlateColor(FLinearColor(0.42f, 0.48f, 0.56f, 1.0f)));
			}

			if (SlotSet.SlotClearButton)
			{
				SlotSet.SlotClearButton->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
	}
}

void UMyInventoryWidget::RefreshThrowableSlotCard()
{
	const UMyInventoryComponent* InventoryComponent = BoundInventoryComponent.Get();
	const UMyEquipmentComponent* EquipmentComponent = BoundEquipmentComponent.Get();
	const FName ThrowableRowName = EquipmentComponent ? EquipmentComponent->GetThrowableSlotRowName() : NAME_None;
	const FMyItemTableRowData* RowData = ThrowableRowName.IsNone() == false
		? UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, ThrowableRowName)
		: nullptr;
	const int32 OwnedCount = (InventoryComponent && ThrowableRowName.IsNone() == false)
		? InventoryComponent->GetItemCountByRowName(ThrowableRowName)
		: 0;

	const FMyInventoryItem* SelectedItem = InventoryComponent ? InventoryComponent->FindItemById(SelectedItemInstanceId) : nullptr;
	const bool bHasThrowable = (RowData != nullptr && OwnedCount > 0);
	const bool bIsSelectedThrowableInSlot = (bHasThrowable && SelectedItem != nullptr && SelectedItem->ItemRowName == ThrowableRowName);
	const bool bCanAssignSelected = IsSelectedItemAssignableThrowable();

	if (ThrowableSlotWidgetSet.SlotKeyText)
	{
		ThrowableSlotWidgetSet.SlotKeyText->SetText(FText::FromString(TEXT("Q")));
	}

	if (bHasThrowable)
	{
		if (ThrowableSlotWidgetSet.SlotBorder)
		{
			const FLinearColor BorderColor = bIsSelectedThrowableInSlot
				? FLinearColor(0.13f, 0.27f, 0.44f, 0.97f)
				: FLinearColor(0.11f, 0.24f, 0.40f, 0.96f);
			ThrowableSlotWidgetSet.SlotBorder->SetBrushColor(BorderColor);
		}

		if (ThrowableSlotWidgetSet.SlotKeyBorder)
		{
			ThrowableSlotWidgetSet.SlotKeyBorder->SetBrushColor(FLinearColor(0.22f, 0.54f, 0.90f, 1.0f));
		}

		if (ThrowableSlotWidgetSet.SlotIcon)
		{
			UTexture2D* IconTexture = RowData->Icon.IsNull() == false ? RowData->Icon.LoadSynchronous() : nullptr;
			if (IconTexture)
			{
				ThrowableSlotWidgetSet.SlotIcon->SetBrushFromTexture(IconTexture, true);
				ThrowableSlotWidgetSet.SlotIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
			}
			else
			{
				ThrowableSlotWidgetSet.SlotIcon->SetVisibility(ESlateVisibility::Hidden);
			}
		}

		if (ThrowableSlotWidgetSet.SlotNameText)
		{
			const FText EffectiveName = RowData->DisplayName.IsEmpty() == false
				? RowData->DisplayName
				: FText::FromName(ThrowableRowName);
			ThrowableSlotWidgetSet.SlotNameText->SetText(EffectiveName);
			ThrowableSlotWidgetSet.SlotNameText->SetColorAndOpacity(FSlateColor(FLinearColor(0.95f, 0.97f, 1.0f, 1.0f)));
		}

		if (ThrowableSlotWidgetSet.SlotStateText)
		{
			ThrowableSlotWidgetSet.SlotStateText->SetText(FText::FromString(FString::Printf(TEXT("x%d   •   EQUIPPED"), OwnedCount)));
			ThrowableSlotWidgetSet.SlotStateText->SetColorAndOpacity(FSlateColor(FLinearColor(0.48f, 0.80f, 1.0f, 1.0f)));
		}

		if (ThrowableSlotWidgetSet.SlotClearButton)
		{
			ThrowableSlotWidgetSet.SlotClearButton->SetVisibility(ESlateVisibility::Visible);
		}
	}
	else
	{
		if (ThrowableSlotWidgetSet.SlotBorder)
		{
			ThrowableSlotWidgetSet.SlotBorder->SetBrushColor(FLinearColor(0.05f, 0.06f, 0.09f, 0.86f));
		}

		if (ThrowableSlotWidgetSet.SlotKeyBorder)
		{
			ThrowableSlotWidgetSet.SlotKeyBorder->SetBrushColor(FLinearColor(0.11f, 0.14f, 0.19f, 0.90f));
		}

		if (ThrowableSlotWidgetSet.SlotIcon)
		{
			ThrowableSlotWidgetSet.SlotIcon->SetVisibility(ESlateVisibility::Hidden);
		}

		if (ThrowableSlotWidgetSet.SlotNameText)
		{
			ThrowableSlotWidgetSet.SlotNameText->SetText(LOCTEXT("EmptyThrowableSlotTitle", "Empty Throwable Slot"));
			ThrowableSlotWidgetSet.SlotNameText->SetColorAndOpacity(FSlateColor(FLinearColor(0.48f, 0.54f, 0.62f, 1.0f)));
		}

		if (ThrowableSlotWidgetSet.SlotStateText)
		{
			if (bCanAssignSelected)
			{
				ThrowableSlotWidgetSet.SlotStateText->SetText(
					LOCTEXT("AssignSelectedThrowableHint", "Click or press [Q] to assign selected throwable"));
			}
			else
			{
				ThrowableSlotWidgetSet.SlotStateText->SetText(LOCTEXT("EmptyThrowableSlotUnassigned", "Unassigned"));
			}
			ThrowableSlotWidgetSet.SlotStateText->SetColorAndOpacity(FSlateColor(FLinearColor(0.42f, 0.48f, 0.56f, 1.0f)));
		}

		if (ThrowableSlotWidgetSet.SlotClearButton)
		{
			ThrowableSlotWidgetSet.SlotClearButton->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void UMyInventoryWidget::TryAssignSelectedItemToSlot(int32 InSlotIndex)
{
	UMyEquipmentComponent* EquipmentComponent = BoundEquipmentComponent.Get();
	if (EquipmentComponent == nullptr || IsSelectedItemAssignableWeapon() == false)
	{
		return;
	}

	EquipmentComponent->RequestAssignItemToSlot(InSlotIndex, SelectedItemInstanceId);
}

void UMyInventoryWidget::ClearWeaponSlot(int32 InSlotIndex)
{
	if (UMyEquipmentComponent* EquipmentComponent = BoundEquipmentComponent.Get())
	{
		EquipmentComponent->RequestClearSlot(InSlotIndex);
	}
}

void UMyInventoryWidget::TryAssignSelectedItemToThrowableSlot()
{
	UMyEquipmentComponent* EquipmentComponent = BoundEquipmentComponent.Get();
	if (EquipmentComponent == nullptr || IsSelectedItemAssignableThrowable() == false)
	{
		return;
	}

	EquipmentComponent->RequestAssignThrowableToSlot(SelectedItemInstanceId);
}

void UMyInventoryWidget::ClearThrowableSlot()
{
	if (UMyEquipmentComponent* EquipmentComponent = BoundEquipmentComponent.Get())
	{
		EquipmentComponent->RequestClearThrowableSlot();
	}
}

int32 UMyInventoryWidget::FindAssignedSlotForItem(int32 InItemInstanceId) const
{
	const UMyEquipmentComponent* EquipmentComponent = BoundEquipmentComponent.Get();
	if (EquipmentComponent == nullptr || InItemInstanceId == INDEX_NONE)
	{
		return INDEX_NONE;
	}

	const TArray<int32>& WeaponSlotArray = EquipmentComponent->GetWeaponSlotArray();
	return WeaponSlotArray.IndexOfByKey(InItemInstanceId);
}

bool UMyInventoryWidget::IsItemEquippedThrowable(FName InItemRowName) const
{
	const UMyEquipmentComponent* EquipmentComponent = BoundEquipmentComponent.Get();
	return EquipmentComponent != nullptr &&
		InItemRowName.IsNone() == false &&
		EquipmentComponent->GetThrowableSlotRowName() == InItemRowName;
}

bool UMyInventoryWidget::IsSelectedItemAssignableWeapon() const
{
	const UMyInventoryComponent* InventoryComponent = BoundInventoryComponent.Get();
	if (InventoryComponent == nullptr || SelectedItemInstanceId == INDEX_NONE)
	{
		return false;
	}

	const FMyItemTableRowData* RowData = InventoryComponent->FindItemRowData(SelectedItemInstanceId);
	return RowData != nullptr && RowData->ItemType == EMyItemType::Weapon && RowData->WeaponData.WeaponClass != nullptr;
}

bool UMyInventoryWidget::IsSelectedItemAssignableThrowable() const
{
	const UMyInventoryComponent* InventoryComponent = BoundInventoryComponent.Get();
	if (InventoryComponent == nullptr || SelectedItemInstanceId == INDEX_NONE)
	{
		return false;
	}

	const FMyItemTableRowData* RowData = InventoryComponent->FindItemRowData(SelectedItemInstanceId);
	return RowData != nullptr && RowData->ItemType == EMyItemType::Throwable;
}

void UMyInventoryWidget::OnSlot1AssignButtonClicked()
{
	TryAssignSelectedItemToSlot(0);
}

void UMyInventoryWidget::OnSlot2AssignButtonClicked()
{
	TryAssignSelectedItemToSlot(1);
}

void UMyInventoryWidget::OnSlot3AssignButtonClicked()
{
	TryAssignSelectedItemToSlot(2);
}

void UMyInventoryWidget::OnSlot4AssignButtonClicked()
{
	TryAssignSelectedItemToSlot(3);
}

void UMyInventoryWidget::OnSlot1ClearButtonClicked()
{
	ClearWeaponSlot(0);
}

void UMyInventoryWidget::OnSlot2ClearButtonClicked()
{
	ClearWeaponSlot(1);
}

void UMyInventoryWidget::OnSlot3ClearButtonClicked()
{
	ClearWeaponSlot(2);
}

void UMyInventoryWidget::OnSlot4ClearButtonClicked()
{
	ClearWeaponSlot(3);
}

void UMyInventoryWidget::OnThrowableSlotAssignButtonClicked()
{
	TryAssignSelectedItemToThrowableSlot();
}

void UMyInventoryWidget::OnThrowableSlotClearButtonClicked()
{
	ClearThrowableSlot();
}

#undef LOCTEXT_NAMESPACE
