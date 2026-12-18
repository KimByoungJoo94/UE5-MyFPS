#pragma once

#include "Components/ActorComponent.h"
#include "MyEquipmentComponent.generated.h"

class AMyFieldItem;
class AMyWeapon;

DECLARE_MULTICAST_DELEGATE(FOnEquippedWeaponChanged);

UCLASS()
class MYFPS_API UMyEquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UMyEquipmentComponent();

	AMyWeapon* GetEquippedWeapon() const { return EquippedWeapon; }

	bool EquipItem(AMyFieldItem* InFieldItem);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	FOnEquippedWeaponChanged OnEquippedWeaponChanged;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnRep_EquippedWeapon();

private:
	UPROPERTY(ReplicatedUsing = OnRep_EquippedWeapon)
	TObjectPtr<AMyWeapon> EquippedWeapon;
};
