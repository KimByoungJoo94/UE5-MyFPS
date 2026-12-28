#pragma once

#include "Abilities/GameplayAbility.h"
#include "MyHoldBreathAbility.generated.h"

struct FGameplayTag;

UCLASS()
class MYFPS_API UMyHoldBreathAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UMyHoldBreathAbility();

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
	void OnHoldBreathDurationFinished();

	void OnAimingStateTagChanged(const FGameplayTag InCallbackTag, int32 InNewCount);

private:
	FDelegateHandle AimingStateTagChangedHandle;
};
