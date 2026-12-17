#pragma once

#include "GameFramework/Actor.h"
#include "MyItem.generated.h"

class USceneComponent;
class UStaticMeshComponent;

UCLASS(Abstract, Blueprintable)
class MYFPS_API AMyItem : public AActor
{
	GENERATED_BODY()

public:
	AMyItem();

protected:
	UPROPERTY(VisibleAnywhere, Category = "MyFPS")
	TObjectPtr<USceneComponent> RootSceneComponent;

	UPROPERTY(VisibleAnywhere, Category = "MyFPS")
	TObjectPtr<UStaticMeshComponent> ItemMeshComponent;

	UPROPERTY(EditDefaultsOnly, Category = "MyFPS")
	FName EquipSocketName = FName(TEXT("hand_r"));
};
