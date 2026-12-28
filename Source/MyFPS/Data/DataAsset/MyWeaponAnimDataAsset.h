#pragma once

#include "Engine/DataAsset.h"
#include "GameplayTagContainer.h"
#include "Templates/SubclassOf.h"
#include "MyWeaponAnimDataAsset.generated.h"

class UAnimInstance;
class UAnimMontage;

USTRUCT(BlueprintType)
struct MYFPS_API FMyWeaponAnimSet
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AnimClass")
	TSubclassOf<UAnimInstance> FirstPersonAnimClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "AnimClass")
	TSubclassOf<UAnimInstance> ThirdPersonAnimClass;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Montage")
	TObjectPtr<UAnimMontage> FirstPersonEquipMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Montage")
	TObjectPtr<UAnimMontage> ThirdPersonEquipMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Montage")
	TObjectPtr<UAnimMontage> FirstPersonFireMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Montage")
	TObjectPtr<UAnimMontage> ThirdPersonFireMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Montage")
	TObjectPtr<UAnimMontage> FirstPersonReloadMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Montage")
	TObjectPtr<UAnimMontage> ThirdPersonReloadMontage;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equip", meta = (ClampMin = "0.05"))
	float EquipDuration = 0.45f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Reload", meta = (ClampMin = "0.0"))
	float ReloadDuration = 0.0f;
};

UCLASS(BlueprintType)
class MYFPS_API UMyWeaponAnimDataAsset : public UDataAsset
{
	GENERATED_BODY()

public:
	const FMyWeaponAnimSet* FindAnimSet(const FGameplayTag& InWeaponTypeTag) const;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Animation", meta = (Categories = "Weapon.Type", ForceInlineRow))
	TMap<FGameplayTag, FMyWeaponAnimSet> WeaponAnimMap;
};
