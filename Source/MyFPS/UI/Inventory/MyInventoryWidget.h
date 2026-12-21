#pragma once

#include "Blueprint/UserWidget.h"
#include "MyInventoryWidget.generated.h"

class UListView;
class UMyInventoryComponent;
class UTextBlock;

UCLASS()
class MYFPS_API UMyInventoryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	UMyInventoryWidget(const FObjectInitializer& ObjectInitializer);

	void RefreshInventoryItems(const UMyInventoryComponent* InInventoryComponent);

public:
	FSimpleMulticastDelegate OnCloseRequested;

protected:
	virtual void NativeConstruct() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

protected:
	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidgetOptional))
	TObjectPtr<UListView> ItemList;

	UPROPERTY(BlueprintReadOnly, Category = "Inventory", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> EmptyText;
};
