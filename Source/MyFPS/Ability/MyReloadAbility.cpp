#include "Ability/MyReloadAbility.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"

#include "Character/MyCharacter.h"
#include "Common/MyGameplayTags.h"
#include "Component/MyEquipmentComponent.h"
#include "Component/MyInventoryComponent.h"
#include "Weapon/MyWeapon.h"

UMyReloadAbility::UMyReloadAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FGameplayTagContainer AssetTagContainer;
	AssetTagContainer.AddTag(MyGameplayTags::Ability_Weapon_Reload);
	SetAssetTags(AssetTagContainer);

	ActivationOwnedTags.AddTag(MyGameplayTags::State_Weapon_Reloading);
	CancelAbilitiesWithTag.AddTag(MyGameplayTags::Ability_Weapon_HoldBreath);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_Reloading);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_Equipping);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_Firing);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_ThrowingGrenade);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Character_Dead);
}

bool UMyReloadAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags) == false)
	{
		return false;
	}

	const AMyCharacter* AvatarCharacter = ActorInfo ? Cast<AMyCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	if (AvatarCharacter && AvatarCharacter->IsAlive() == false)
	{
		return false;
	}

	const AMyWeapon* Weapon = ResolveWeapon(ActorInfo, Handle);
	if (IsValid(Weapon) == false || Weapon->NeedsReload() == false)
	{
		return false;
	}

	const UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent(ActorInfo);
	const bool bHasReserveAmmo = (AvatarCharacter && AvatarCharacter->HasInfiniteReserveAmmo()) ||
		(InventoryComponent != nullptr && InventoryComponent->GetAmmoCountByWeaponType(Weapon->GetWeaponTypeTag()) > 0);
	return bHasReserveAmmo;
}

void UMyReloadAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AMyWeapon* Weapon = ResolveWeapon(ActorInfo, Handle);
	const AMyCharacter* AvatarCharacterForCheck = ActorInfo ? Cast<AMyCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	const UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent(ActorInfo);
	const bool bHasReserveAmmo = (AvatarCharacterForCheck && AvatarCharacterForCheck->HasInfiniteReserveAmmo()) ||
		(InventoryComponent != nullptr && InventoryComponent->GetAmmoCountByWeaponType(Weapon ? Weapon->GetWeaponTypeTag() : FGameplayTag()) > 0);
	if (ActorInfo == nullptr || IsValid(Weapon) == false || Weapon->NeedsReload() == false ||
		bHasReserveAmmo == false ||
		CommitAbility(Handle, ActorInfo, ActivationInfo) == false)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	ActiveWeapon = Weapon;
	PlayingFirstPersonMontage.Reset();

	if (UAnimMontage* ThirdPersonReloadMontage = Weapon->GetCharacterReloadMontage())
	{
		if (UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
				this, NAME_None, ThirdPersonReloadMontage, 1.0f, NAME_None, true))
		{
			MontageTask->ReadyForActivation();
		}
	}

	if (ActorInfo->IsLocallyControlled())
	{
		if (const AMyCharacter* AvatarCharacter = Cast<AMyCharacter>(ActorInfo->AvatarActor.Get()))
		{
			if (USkeletalMeshComponent* FirstPersonMesh = AvatarCharacter->GetFirstPersonMesh())
			{
				if (UAnimInstance* FirstPersonAnimInstance = FirstPersonMesh->GetAnimInstance())
				{
					if (UAnimMontage* FirstPersonReloadMontage = Weapon->GetFirstPersonReloadMontage())
					{
						FirstPersonAnimInstance->Montage_Play(FirstPersonReloadMontage, 1.0f);
						PlayingFirstPersonMontage = FirstPersonReloadMontage;
					}
				}
			}
		}
	}

	const float ReloadDuration = Weapon->GetReloadDuration();
	if (ReloadDuration > KINDA_SMALL_NUMBER)
	{
		if (UAbilityTask_WaitDelay* WaitDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, ReloadDuration))
		{
			WaitDelayTask->OnFinish.AddDynamic(this, &ThisClass::OnReloadDelayFinished);
			WaitDelayTask->ReadyForActivation();
			return;
		}
	}

	CompleteReloadAndEndAbility();
}

void UMyReloadAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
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

	if (bWasCancelled && ActorInfo && ActorInfo->IsLocallyControlled())
	{
		if (UAnimMontage* FirstPersonMontage = PlayingFirstPersonMontage.Get())
		{
			if (const AMyCharacter* AvatarCharacter = Cast<AMyCharacter>(ActorInfo->AvatarActor.Get()))
			{
				if (USkeletalMeshComponent* FirstPersonMesh = AvatarCharacter->GetFirstPersonMesh())
				{
					if (UAnimInstance* FirstPersonAnimInstance = FirstPersonMesh->GetAnimInstance())
					{
						if (FirstPersonAnimInstance->Montage_IsPlaying(FirstPersonMontage))
						{
							FirstPersonAnimInstance->Montage_Stop(0.15f, FirstPersonMontage);
						}
					}
				}
			}
		}
	}

	ActiveWeapon.Reset();
	PlayingFirstPersonMontage.Reset();

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMyReloadAbility::OnReloadDelayFinished()
{
	CompleteReloadAndEndAbility();
}

void UMyReloadAbility::CompleteReloadAndEndAbility()
{
	if (CurrentActorInfo == nullptr)
	{
		return;
	}

	if (CurrentActorInfo->IsNetAuthority())
	{
		AMyWeapon* Weapon = ActiveWeapon.Get();
		const AActor* AvatarActor = CurrentActorInfo->AvatarActor.Get();
		const AMyCharacter* AvatarCharacter = Cast<AMyCharacter>(AvatarActor);
		const UMyEquipmentComponent* EquipmentComponent = AvatarActor ? AvatarActor->FindComponentByClass<UMyEquipmentComponent>() : nullptr;
		UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent(CurrentActorInfo);

		if (IsValid(Weapon) && EquipmentComponent && EquipmentComponent->GetEquippedWeapon() == Weapon)
		{
			if (AvatarCharacter && AvatarCharacter->HasInfiniteReserveAmmo())
			{
				Weapon->RefillMagazine();
			}
			else if (InventoryComponent)
			{
				const int32 MissingAmmo = Weapon->GetMissingAmmoCount();
				if (MissingAmmo > 0)
				{
					const int32 ConsumedAmmo = InventoryComponent->ConsumeAmmoByWeaponType(Weapon->GetWeaponTypeTag(), MissingAmmo);
					if (ConsumedAmmo > 0)
					{
						Weapon->AddAmmo(ConsumedAmmo);
					}
				}
			}
		}
	}

	const bool bReplicateEndAbility = CurrentActorInfo->IsNetAuthority();
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, bReplicateEndAbility, false);
}

AMyWeapon* UMyReloadAbility::ResolveWeapon(const FGameplayAbilityActorInfo* InActorInfo, FGameplayAbilitySpecHandle InHandle) const
{
	if (InActorInfo && InActorInfo->AbilitySystemComponent.IsValid() && InHandle.IsValid())
	{
		if (const FGameplayAbilitySpec* AbilitySpec = InActorInfo->AbilitySystemComponent->FindAbilitySpecFromHandle(InHandle))
		{
			if (AMyWeapon* SourceWeapon = Cast<AMyWeapon>(AbilitySpec->SourceObject.Get()))
			{
				return SourceWeapon;
			}
		}
	}

	const AActor* AvatarActor = InActorInfo ? InActorInfo->AvatarActor.Get() : nullptr;
	const UMyEquipmentComponent* EquipmentComponent = AvatarActor ? AvatarActor->FindComponentByClass<UMyEquipmentComponent>() : nullptr;
	return EquipmentComponent ? EquipmentComponent->GetEquippedWeapon() : nullptr;
}

UMyInventoryComponent* UMyReloadAbility::ResolveInventoryComponent(const FGameplayAbilityActorInfo* InActorInfo) const
{
	const AActor* AvatarActor = InActorInfo ? InActorInfo->AvatarActor.Get() : nullptr;
	return AvatarActor ? AvatarActor->FindComponentByClass<UMyInventoryComponent>() : nullptr;
}
