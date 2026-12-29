#pragma once

#include "Abilities/GameplayAbility.h"
#include "MyThrowGrenadeAbility.generated.h"

class AMyCharacter;
class AMyGrenadeProjectile;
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

	void OnAnimNotifySpawnGrenade();
	void OnAnimNotifyThrowGrenade();

protected:
	virtual void ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
	UFUNCTION()
	void OnMontageTaskCompleted();

	UFUNCTION()
	void OnMontageTaskCancelled();

	TSubclassOf<AMyGrenadeProjectile> ResolveThrowableProjectileClass(const AMyCharacter* InAvatarCharacter, FName InThrowableRowName) const;
	void ComputeCrosshairThrowBallistics(const AMyCharacter* InAvatarCharacter, FVector& OutLaunchLocation, FVector& OutLaunchDirection) const;
	void CleanupUnlaunchedHeldGrenade();
	UMyInventoryComponent* ResolveInventoryComponent(const FGameplayAbilityActorInfo* InActorInfo) const;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Grenade", meta = (ClampMin = "-15.0", ClampMax = "35.0"))
	float ThrowUpwardPitchOffset = 9.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade", meta = (ClampMin = "300.0", ClampMax = "10000.0"))
	float CrosshairAimTraceDistance = 2200.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Grenade", meta = (ClampMin = "150.0", ClampMax = "2000.0"))
	float MinAimConvergenceDistance = 350.0f;

	TWeakObjectPtr<UAnimMontage> PlayingFirstPersonMontage;
	TWeakObjectPtr<AMyGrenadeProjectile> HeldGrenadeProjectile;
	FName LockedThrowableRowName = NAME_None;
	bool bSpawnNotifyHandled = false;
	bool bThrowNotifyHandled = false;
};
