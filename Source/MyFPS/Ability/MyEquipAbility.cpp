#include "MyEquipAbility.h"

#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Actor.h"
#include "GameplayEffectTypes.h"
#include "Math/UnrealMathUtility.h"

#include "Common/MyGameplayTags.h"
#include "Component/MyEquipmentComponent.h"
#include "Weapon/MyWeapon.h"

UMyEquipAbility::UMyEquipAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	bRetriggerInstancedAbility = true;

	CancelAbilitiesWithTag.AddTag(MyGameplayTags::Ability_Weapon_Fire);
	CancelAbilitiesWithTag.AddTag(MyGameplayTags::Ability_Weapon_Reload);
	CancelAbilitiesWithTag.AddTag(MyGameplayTags::Ability_Weapon_HoldBreath);
	CancelAbilitiesWithTag.AddTag(MyGameplayTags::Ability_Weapon_ThrowGrenade);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Character_Dead);

	FAbilityTriggerData& TriggerData = AbilityTriggers.AddDefaulted_GetRef();
	TriggerData.TriggerTag = MyGameplayTags::Event_Equipment_Equip;
	TriggerData.TriggerSource = EGameplayAbilityTriggerSource::GameplayEvent;
}

void UMyEquipAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	const AActor* AvatarActor = ActorInfo ? ActorInfo->AvatarActor.Get() : nullptr;
	UMyEquipmentComponent* EquipmentComponent = AvatarActor ? AvatarActor->FindComponentByClass<UMyEquipmentComponent>() : nullptr;
	UAbilitySystemComponent* AbilitySystemComponent = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;

	if (TriggerEventData == nullptr || EquipmentComponent == nullptr || AbilitySystemComponent == nullptr ||
		CommitAbility(Handle, ActorInfo, ActivationInfo) == false)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}

	const int32 TargetSlotIndex = FMath::RoundToInt(TriggerEventData->EventMagnitude);
	const bool bActivated = EquipmentComponent->ActivateSlot(TargetSlotIndex);
	if (bActivated == false)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, true);
		return;
	}

	const AMyWeapon* EquippedWeapon = EquipmentComponent->GetEquippedWeapon();
	if (IsValid(EquippedWeapon) == false)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, false, false);
		return;
	}

	AbilitySystemComponent->SetLooseGameplayTagCount(
		MyGameplayTags::State_Weapon_Equipping,
		1,
		EGameplayTagReplicationState::CountToOwner);
	bAppliedEquippingStateTag = true;

	const float EquipDuration = EquippedWeapon->GetEquipDuration();
	if (UAbilityTask_WaitDelay* WaitDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, EquipDuration))
	{
		WaitDelayTask->OnFinish.AddDynamic(this, &ThisClass::OnEquipDelayFinished);
		WaitDelayTask->ReadyForActivation();
		return;
	}

	EndAbility(Handle, ActorInfo, ActivationInfo, false, false);
}

void UMyEquipAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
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

	if (bAppliedEquippingStateTag)
	{
		bAppliedEquippingStateTag = false;
		if (ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
		{
			ActorInfo->AbilitySystemComponent->SetLooseGameplayTagCount(
				MyGameplayTags::State_Weapon_Equipping,
				0,
				EGameplayTagReplicationState::CountToOwner);
		}
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMyEquipAbility::OnEquipDelayFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, false, false);
}
