#include "Ability/MyInteractAbility.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"

#include "Character/MyPlayerCharacter.h"
#include "Common/MyGameplayTags.h"
#include "Item/MyFieldItem.h"

UMyInteractAbility::UMyInteractAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FGameplayTagContainer AssetTagContainer;
	AssetTagContainer.AddTag(MyGameplayTags::Ability_Interaction);
	SetAssetTags(AssetTagContainer);

	ActivationBlockedTags.AddTag(MyGameplayTags::State_Character_Dead);
}

bool UMyInteractAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags) == false)
	{
		return false;
	}

	const AMyPlayerCharacter* PlayerCharacter = ActorInfo ? Cast<AMyPlayerCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	if (PlayerCharacter == nullptr || PlayerCharacter->IsAlive() == false)
	{
		return false;
	}

	return PlayerCharacter->FindBestInteractableFieldItem() != nullptr;
}

void UMyInteractAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AMyPlayerCharacter* PlayerCharacter = ActorInfo ? Cast<AMyPlayerCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	if (PlayerCharacter == nullptr || ActorInfo->AbilitySystemComponent.IsValid() == false)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UAbilitySystemComponent* AbilitySystemComponent = ActorInfo->AbilitySystemComponent.Get();
	if (TargetDataDelegateHandle.IsValid())
	{
		AbilitySystemComponent
			->AbilityTargetDataSetDelegate(Handle, ActivationInfo.GetActivationPredictionKey())
			.Remove(TargetDataDelegateHandle);
		TargetDataDelegateHandle.Reset();
	}

	TargetDataDelegateHandle = AbilitySystemComponent
		->AbilityTargetDataSetDelegate(Handle, ActivationInfo.GetActivationPredictionKey())
		.AddUObject(this, &ThisClass::OnTargetDataReady);

	if (ActorInfo->IsLocallyControlled())
	{
		AMyFieldItem* BestFieldItem = PlayerCharacter->FindBestInteractableFieldItem();
		if (IsValid(BestFieldItem) == false)
		{
			EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
			return;
		}

		const FGameplayAbilityTargetDataHandle TargetDataHandle =
			UAbilitySystemBlueprintLibrary::AbilityTargetDataFromActor(BestFieldItem);
		OnTargetDataReady(TargetDataHandle, FGameplayTag());
		return;
	}

	AbilitySystemComponent->CallReplicatedTargetDataDelegatesIfSet(Handle, ActivationInfo.GetActivationPredictionKey());
}

void UMyInteractAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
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

	if (ActorInfo && ActorInfo->AbilitySystemComponent.IsValid())
	{
		UAbilitySystemComponent* AbilitySystemComponent = ActorInfo->AbilitySystemComponent.Get();
		if (TargetDataDelegateHandle.IsValid())
		{
			AbilitySystemComponent
				->AbilityTargetDataSetDelegate(Handle, ActivationInfo.GetActivationPredictionKey())
				.Remove(TargetDataDelegateHandle);
			TargetDataDelegateHandle.Reset();
		}

		AbilitySystemComponent->ConsumeClientReplicatedTargetData(Handle, ActivationInfo.GetActivationPredictionKey());
	}

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMyInteractAbility::OnTargetDataReady(const FGameplayAbilityTargetDataHandle& InTargetData, FGameplayTag InApplicationTag)
{
	if (CurrentActorInfo == nullptr || CurrentActorInfo->AbilitySystemComponent.IsValid() == false)
	{
		return;
	}

	UAbilitySystemComponent* AbilitySystemComponent = CurrentActorInfo->AbilitySystemComponent.Get();
	if (TargetDataDelegateHandle.IsValid())
	{
		AbilitySystemComponent
			->AbilityTargetDataSetDelegate(CurrentSpecHandle, CurrentActivationInfo.GetActivationPredictionKey())
			.Remove(TargetDataDelegateHandle);
		TargetDataDelegateHandle.Reset();
	}

	FGameplayAbilityTargetDataHandle LocalTargetData(MoveTemp(const_cast<FGameplayAbilityTargetDataHandle&>(InTargetData)));
	AbilitySystemComponent->ConsumeClientReplicatedTargetData(CurrentSpecHandle, CurrentActivationInfo.GetActivationPredictionKey());

	FScopedPredictionWindow ScopedPrediction(AbilitySystemComponent);

	if (CurrentActorInfo->IsLocallyControlled() && CurrentActorInfo->IsNetAuthority() == false)
	{
		AbilitySystemComponent->CallServerSetReplicatedTargetData(
			CurrentSpecHandle,
			CurrentActivationInfo.GetActivationPredictionKey(),
			LocalTargetData,
			InApplicationTag,
			AbilitySystemComponent->ScopedPredictionKey);
	}

	AMyPlayerCharacter* PlayerCharacter = Cast<AMyPlayerCharacter>(CurrentActorInfo->AvatarActor.Get());
	if (PlayerCharacter == nullptr || CommitAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo) == false)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	if (CurrentActorInfo->IsNetAuthority())
	{
		const TArray<AActor*> TargetActorArray = UAbilitySystemBlueprintLibrary::GetActorsFromTargetData(LocalTargetData, 0);
		AMyFieldItem* TargetFieldItem = TargetActorArray.Num() > 0 ? Cast<AMyFieldItem>(TargetActorArray[0]) : nullptr;

		if (IsValid(TargetFieldItem) == false || TargetFieldItem->CanInteract(PlayerCharacter) == false)
		{
			TargetFieldItem = PlayerCharacter->FindBestInteractableFieldItem();
		}

		if (IsValid(TargetFieldItem) && TargetFieldItem->CanInteract(PlayerCharacter))
		{
			TargetFieldItem->DoInteraction(PlayerCharacter);
		}
	}

	const bool bReplicateEndAbility = CurrentActorInfo->IsNetAuthority();
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, bReplicateEndAbility, false);
}
