#include "UI/Inventory/MyInventoryWidget.h"

#include "Components/ListView.h"
#include "Components/TextBlock.h"
#include "InputCoreTypes.h"

#include "Component/MyInventoryComponent.h"
#include "UI/Inventory/MyInventoryListItemData.h"

UMyInventoryWidget::UMyInventoryWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	SetIsFocusable(true);
}

void UMyInventoryWidget::RefreshInventoryItems(const UMyInventoryComponent* InInventoryComponent)
{
	const TArray<FMyInventoryItem> EmptyItems;
	const TArray<FMyInventoryItem>& Items = InInventoryComponent ? InInventoryComponent->GetItems() : EmptyItems;

	if (EmptyText)
	{
		EmptyText->SetVisibility(Items.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	if (ItemList)
	{
		ItemList->ClearListItems();
		for (const FMyInventoryItem& ItemEntry : Items)
		{
			if (ItemEntry.IsValid() == false)
			{
				continue;
			}

			UMyInventoryListItemData* EntryData = NewObject<UMyInventoryListItemData>(this);
			EntryData->Item = ItemEntry;
			ItemList->AddItem(EntryData);
		}
	}
}

void UMyInventoryWidget::NativeConstruct()
{
	Super::NativeConstruct();

	if (ItemList == nullptr)
	{
		ItemList = Cast<UListView>(GetWidgetFromName(TEXT("ItemList")));
	}

	if (EmptyText == nullptr)
	{
		EmptyText = Cast<UTextBlock>(GetWidgetFromName(TEXT("EmptyText")));
	}
}

FReply UMyInventoryWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.IsRepeat() == false && InKeyEvent.GetKey() == EKeys::Tab)
	{
		OnCloseRequested.Broadcast();
		return FReply::Handled();
	}

	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}
