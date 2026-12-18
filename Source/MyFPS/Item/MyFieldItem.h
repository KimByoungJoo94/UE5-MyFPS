#pragma once

#include "CoreMinimal.h"
#include "Item/MyItem.h"
#include "MyFieldItem.generated.h"

class AMyWeapon;
class UBoxComponent;
class UPrimitiveComponent;
struct FHitResult;

UCLASS()
class MYFPS_API AMyFieldItem : public AMyItem
{
	GENERATED_BODY()

public:
	AMyFieldItem();

	TSubclassOf<AMyWeapon> GetWeaponClass() const
	{
		return WeaponClass;
	}

private:
	UFUNCTION()
	void OnInteractionBoxBeginOverlap(UPrimitiveComponent* InOverlappedComponent, AActor* InOtherActor, UPrimitiveComponent* InOtherComponent, int32 InOtherBodyIndex, bool InFromSweep, const FHitResult& InSweepResult);

protected:
	UPROPERTY(VisibleAnywhere, Category = "Item")
	TObjectPtr<UBoxComponent> InteractionBoxComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Item")
	TSubclassOf<AMyWeapon> WeaponClass;
};
