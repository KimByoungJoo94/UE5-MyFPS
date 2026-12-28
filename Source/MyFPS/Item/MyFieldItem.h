#pragma once

#include "CoreMinimal.h"
#include "Interface/MyInteractionInterface.h"
#include "Item/MyItem.h"
#include "MyFieldItem.generated.h"

class AActor;
class UBoxComponent;

UCLASS()
class MYFPS_API AMyFieldItem : public AMyItem, public IMyInteractionInterface
{
	GENERATED_BODY()

public:
	AMyFieldItem();

	FName GetItemRowName() const { return ItemRowName; }
	int32 GetItemCount() const { return ItemCount; }
	FText GetInteractionPromptText() const;

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual bool CanInteract(const AActor* InInteractor) const;
	virtual void DoInteraction(AActor* InInteractor) override;

protected:
	virtual void BeginPlay() override;

private:
	void RefreshItemVisual();

protected:
	UPROPERTY(VisibleAnywhere, Category = "Item")
	TObjectPtr<UBoxComponent> InteractionBoxComponent;

	UPROPERTY(EditAnywhere, Category = "Item")
	FName ItemRowName = NAME_None;

	UPROPERTY(EditAnywhere, Category = "Item", meta = (ClampMin = "1"))
	int32 ItemCount = 1;

private:
	bool bIsConsumed = false;
};
