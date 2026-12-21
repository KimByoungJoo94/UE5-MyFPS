#pragma once

#include "Abilities/GameplayAbility.h"
#include "MyInteractAbility.generated.h"

class AMyFieldItem;

UCLASS()
class MYFPS_API UMyInteractAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UMyInteractAbility();

	virtual bool CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
	void OnTargetDataReady(const FGameplayAbilityTargetDataHandle& InTargetData, FGameplayTag InApplicationTag);

private:
	FDelegateHandle TargetDataDelegateHandle;
};
