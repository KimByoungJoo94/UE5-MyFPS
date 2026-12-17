#pragma once

#include "CoreMinimal.h"
#include "Item/MyItem.h"
#include "MyFieldItem.generated.h"

class UBoxComponent;
class UPrimitiveComponent;
struct FHitResult;

UCLASS()
class MYFPS_API AMyFieldItem : public AMyItem
{
	GENERATED_BODY()

public:
	AMyFieldItem();

private:
	UFUNCTION()
	void OnInteractionBoxBeginOverlap(UPrimitiveComponent* InOverlappedComponent, AActor* InOtherActor, UPrimitiveComponent* InOtherComponent, int32 InOtherBodyIndex, bool InFromSweep, const FHitResult& InSweepResult);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Item")
	TObjectPtr<UBoxComponent> InteractionBoxComponent;
};
