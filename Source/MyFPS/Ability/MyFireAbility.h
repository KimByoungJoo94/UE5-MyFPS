#pragma once

#include "Abilities/GameplayAbility.h"
#include "MyFireAbility.generated.h"

class AMyWeapon;
class UAbilitySystemComponent;

UCLASS()
class MYFPS_API UMyFireAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UMyFireAbility();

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

	UFUNCTION()
	void OnFireIntervalFinished();

	AMyWeapon* ResolveWeapon(const FGameplayAbilityActorInfo* InActorInfo, FGameplayAbilitySpecHandle InHandle) const;
	FHitResult PerformLocalLineTrace(const FGameplayAbilityActorInfo* InActorInfo, const AMyWeapon* InWeapon) const;
	FHitResult PerformServerValidatedTrace(const FGameplayAbilityActorInfo* InActorInfo, const AMyWeapon* InWeapon,
		const FHitResult& InClientHit) const;
	void ApplyHitDamage(UAbilitySystemComponent* InSourceASC, AActor* InAvatarActor, AMyWeapon* InWeapon,
		const FHitResult& InServerHit) const;

private:
	FDelegateHandle TargetDataDelegateHandle;
};
