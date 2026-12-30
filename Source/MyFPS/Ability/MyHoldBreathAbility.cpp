#include "Ability/MyHoldBreathAbility.h"

#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "AbilitySystemComponent.h"

#include "Character/MyPlayerCharacter.h"
#include "Common/MyGameplayTags.h"

UMyHoldBreathAbility::UMyHoldBreathAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalOnly;

	FGameplayTagContainer AssetTagContainer;
	AssetTagContainer.AddTag(MyGameplayTags::Ability_Weapon_HoldBreath);
	SetAssetTags(AssetTagContainer);

	ActivationOwnedTags.AddTag(MyGameplayTags::State_Weapon_HoldingBreath);
	ActivationRequiredTags.AddTag(MyGameplayTags::State_Weapon_Aiming);

	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_HoldingBreath);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_BreathExhausted);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_Equipping);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_Reloading);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Movement_Sprinting);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Movement_Sliding);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Character_Dead);
}

bool UMyHoldBreathAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags) == false)
	{
		return false;
	}

	const AMyPlayerCharacter* PlayerCharacter = ActorInfo ? Cast<AMyPlayerCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	return PlayerCharacter != nullptr && PlayerCharacter->CanHoldBreathCurrently();
}

void UMyHoldBreathAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AMyPlayerCharacter* PlayerCharacter = ActorInfo ? Cast<AMyPlayerCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	UAbilitySystemComponent* AbilitySystemComponent = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;

	if (PlayerCharacter == nullptr || AbilitySystemComponent == nullptr ||
		PlayerCharacter->CanHoldBreathCurrently() == false ||
		CommitAbility(Handle, ActorInfo, ActivationInfo) == false)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}

	if (AimingStateTagChangedHandle.IsValid())
	{
		AbilitySystemComponent
			->RegisterGameplayTagEvent(MyGameplayTags::State_Weapon_Aiming, EGameplayTagEventType::NewOrRemoved)
			.Remove(AimingStateTagChangedHandle);
		AimingStateTagChangedHandle.Reset();
	}

	AimingStateTagChangedHandle = AbilitySystemComponent
		->RegisterGameplayTagEvent(MyGameplayTags::State_Weapon_Aiming, EGameplayTagEventType::NewOrRemoved)
		.AddUObject(this, &ThisClass::OnAimingStateTagChanged);

	const float RemainingBreathDuration = PlayerCharacter->GetRemainingHoldBreathDuration();
	if (RemainingBreathDuration > KINDA_SMALL_NUMBER)
	{
		if (UAbilityTask_WaitDelay* WaitDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, RemainingBreathDuration))
		{
			WaitDelayTask->OnFinish.AddDynamic(this, &ThisClass::OnHoldBreathDurationFinished);
			WaitDelayTask->ReadyForActivation();
			return;
		}
	}

	PlayerCharacter->NotifyHoldBreathDepleted();
	EndAbility(Handle, ActorInfo, ActivationInfo, false, false);
}

void UMyHoldBreathAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	if (IsEndAbilityValid(Handle, ActorInfo) == false)
	{
		return;
	}

	if (ScopeLockCount > 0)
	{
		WaitingToExecute.Add(FPostLockDelegate::CreateUObject(
			this, &ThisClass::EndAbility, Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled));
		return;
	}

	if (AimingStateTagChangedHandle.IsValid())
	{
		if (ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
		{
			ActorInfo->AbilitySystemComponent
				->RegisterGameplayTagEvent(MyGameplayTags::State_Weapon_Aiming, EGameplayTagEventType::NewOrRemoved)
				.Remove(AimingStateTagChangedHandle);
		}
		AimingStateTagChangedHandle.Reset();
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMyHoldBreathAbility::OnHoldBreathDurationFinished()
{
	if (CurrentActorInfo)
	{
		if (AMyPlayerCharacter* PlayerCharacter = Cast<AMyPlayerCharacter>(CurrentActorInfo->AvatarActor.Get()))
		{
			PlayerCharacter->NotifyHoldBreathDepleted();
		}
	}

	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, false, false);
}

void UMyHoldBreathAbility::OnAimingStateTagChanged(const FGameplayTag InCallbackTag, int32 InNewCount)
{
	if (InNewCount <= 0)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, false, true);
	}
}
