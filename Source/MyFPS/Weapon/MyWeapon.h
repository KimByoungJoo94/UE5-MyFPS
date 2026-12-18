#pragma once

#include "GameFramework/Actor.h"
#include "MyWeapon.generated.h"

class USkeletalMeshComponent;

UCLASS()
class MYFPS_API AMyWeapon : public AActor
{
	GENERATED_BODY()

public:
	AMyWeapon();

	FName GetEquipSocketName() const { return EquipSocketName; }
	const FTransform& GetEquipRelativeTransform() const { return EquipRelativeTransform; }

private:
	UPROPERTY(VisibleAnywhere, Category = "Weapon")
	TObjectPtr<USkeletalMeshComponent> WeaponMeshComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Equipment")
	FName EquipSocketName = FName(TEXT("HandGrip_R"));

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Equipment")
	FTransform EquipRelativeTransform = FTransform::Identity;
};
