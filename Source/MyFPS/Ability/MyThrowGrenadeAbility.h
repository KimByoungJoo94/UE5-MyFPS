#pragma once

#include "Abilities/GameplayAbility.h"
#include "MyThrowGrenadeAbility.generated.h"

class UAnimMontage;
class UMyInventoryComponent;

UCLASS()
class MYFPS_API UMyThrowGrenadeAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	UMyThrowGrenadeAbility();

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
	void OnReleaseDelayTaskFinished();

	UFUNCTION()
	void OnMontageTaskCompleted();

	UFUNCTION()
	void OnMontageTaskCancelled();

	void TryConsumeAndSpawnGrenade();
	UMyInventoryComponent* ResolveInventoryComponent(const FGameplayAbilityActorInfo* InActorInfo) const;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Grenade", meta = (ClampMin = "0.05", ClampMax = "3.0"))
	float SpawnDelaySeconds = 0.48f;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade", meta = (ClampMin = "-15.0", ClampMax = "30.0"))
	float ThrowUpwardPitchOffset = 6.0f;

	TWeakObjectPtr<UAnimMontage> PlayingFirstPersonMontage;
	bool bReleaseHandled = false;
};
