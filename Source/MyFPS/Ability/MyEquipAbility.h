#pragma once

#include "Abilities/GameplayAbility.h"
#include "MyEquipAbility.generated.h"

UCLASS()
class MYFPS_API UMyEquipAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UMyEquipAbility();

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
	UFUNCTION()
	void OnEquipDelayFinished();

private:
	bool bAppliedEquippingStateTag = false;
};
