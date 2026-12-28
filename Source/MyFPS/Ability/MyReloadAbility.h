#pragma once

#include "Abilities/GameplayAbility.h"
#include "MyReloadAbility.generated.h"

class AMyWeapon;
class UAnimMontage;
class UMyInventoryComponent;

UCLASS()
class MYFPS_API UMyReloadAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UMyReloadAbility();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
	UFUNCTION()
	void OnReloadDelayFinished();

	void CompleteReloadAndEndAbility();
	AMyWeapon* ResolveWeapon(const FGameplayAbilityActorInfo* InActorInfo, FGameplayAbilitySpecHandle InHandle) const;
	UMyInventoryComponent* ResolveInventoryComponent(const FGameplayAbilityActorInfo* InActorInfo) const;

private:
	TWeakObjectPtr<AMyWeapon> ActiveWeapon;
	TWeakObjectPtr<UAnimMontage> PlayingFirstPersonMontage;
};
