#include "Ability/MyFireAbility.h"

#include "Abilities/GameplayAbilityTargetTypes.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Math/UnrealMathUtility.h"

#include "Character/MyCharacter.h"
#include "Character/MyPlayerCharacter.h"
#include "Common/MyGameplayTags.h"
#include "Component/MyEquipmentComponent.h"
#include "Subsystem/MyWeaponAttackSubsystem.h"
#include "Weapon/MyWeapon.h"

UMyFireAbility::UMyFireAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FGameplayTagContainer AssetTagContainer;
	AssetTagContainer.AddTag(MyGameplayTags::Ability_Weapon_Fire);
	SetAssetTags(AssetTagContainer);

	ActivationOwnedTags.AddTag(MyGameplayTags::State_Weapon_Firing);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_Firing);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_Equipping);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_Reloading);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_ThrowingGrenade);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Character_Dead);
}

bool UMyFireAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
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
	return IsValid(Weapon) && Weapon->HasAmmo();
}

void UMyFireAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	if (ActorInfo == nullptr || ActorInfo->AbilitySystemComponent.IsValid() == false)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AMyWeapon* Weapon = ResolveWeapon(ActorInfo, Handle);
	if (IsValid(Weapon) == false || Weapon->HasAmmo() == false)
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
		FGameplayAbilityTargetDataHandle TargetDataHandle;
		BuildLocalTargetData(ActorInfo, Weapon, TargetDataHandle);
		OnTargetDataReady(TargetDataHandle, FGameplayTag());
		return;
	}

	AbilitySystemComponent->CallReplicatedTargetDataDelegatesIfSet(Handle, ActivationInfo.GetActivationPredictionKey());
}

void UMyFireAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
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

void UMyFireAbility::OnTargetDataReady(const FGameplayAbilityTargetDataHandle& InTargetData, FGameplayTag InApplicationTag)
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

	AMyWeapon* Weapon = ResolveWeapon(CurrentActorInfo, CurrentSpecHandle);
	TArray<FHitResult> ExtractedHitArray;
	ExtractedHitArray.Reserve(LocalTargetData.Num());
	for (int32 DataIndex = 0; DataIndex < LocalTargetData.Num(); ++DataIndex)
	{
		if (const FGameplayAbilityTargetData* Entry = LocalTargetData.Get(DataIndex))
		{
			if (const FHitResult* HitResult = Entry->GetHitResult())
			{
				ExtractedHitArray.Add(*HitResult);
			}
		}
	}

	if (IsValid(Weapon) == false || Weapon->HasAmmo() == false || ExtractedHitArray.IsEmpty() ||
		CommitAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo) == false)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	const FName AttackRowName = Weapon->ResolveWeaponAttackRowName();

	if (UAnimMontage* FireMontage = Weapon->GetCharacterFireMontage())
	{
		if (UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
				this, NAME_None, FireMontage, 1.0f, NAME_None, false))
		{
			MontageTask->ReadyForActivation();
		}
	}

	if (CurrentActorInfo->IsLocallyControlled())
	{
		if (AMyPlayerCharacter* PlayerCharacter = Cast<AMyPlayerCharacter>(CurrentActorInfo->AvatarActor.Get()))
		{
			PlayerCharacter->ApplyWeaponFireRecoil(Weapon);
		}

		if (const AMyCharacter* AvatarCharacter = Cast<AMyCharacter>(CurrentActorInfo->AvatarActor.Get()))
		{
			if (USkeletalMeshComponent* FirstPersonMesh = AvatarCharacter->GetFirstPersonMesh())
			{
				if (UAnimInstance* FirstPersonAnimInstance = FirstPersonMesh->GetAnimInstance())
				{
					if (UAnimMontage* FirstPersonMontage = Weapon->GetFirstPersonFireMontage())
					{
						FirstPersonAnimInstance->Montage_Play(FirstPersonMontage, 1.0f);
					}
				}
			}
		}
	}

	if (CurrentActorInfo->IsLocallyControlled() && CurrentActorInfo->IsNetAuthority() == false)
	{
		TArray<FVector> PredictedImpactPointArray;
		PredictedImpactPointArray.Reserve(ExtractedHitArray.Num());
		for (const FHitResult& PredictedHit : ExtractedHitArray)
		{
			PredictedImpactPointArray.Add(PredictedHit.bBlockingHit
				? FVector(PredictedHit.ImpactPoint)
				: FVector(PredictedHit.TraceEnd));
		}
		Weapon->PlayFireFXLocal(AttackRowName, PredictedImpactPointArray);
	}

	if (CurrentActorInfo->IsNetAuthority())
	{
		if (Weapon->ConsumeAmmo(1))
		{
			AActor* AvatarActor = CurrentActorInfo->AvatarActor.Get();
			FVector ServerViewLocation = FVector::ZeroVector;
			FRotator ServerViewRotation = FRotator::ZeroRotator;
			ResolveActorEyesOrControllerViewPoint(CurrentActorInfo, ServerViewLocation, ServerViewRotation);

			TArray<FVector_NetQuantize> ValidatedImpactPointArray;
			if (UMyWeaponAttackSubsystem* AttackSubsystem = UMyWeaponAttackSubsystem::Get(Weapon))
			{
				AttackSubsystem->ValidateAndApplyHitscanAttack(
					AttackRowName,
					Weapon->GetBaseDamage(),
					Weapon->GetMaxRange(),
					Weapon->GetDamageGameplayEffectClass(),
					AbilitySystemComponent,
					AvatarActor,
					Weapon,
					ServerViewLocation,
					ServerViewRotation,
					ExtractedHitArray,
					ValidatedImpactPointArray);
			}

			Weapon->MulticastPlayFireFX(AttackRowName, ValidatedImpactPointArray);
		}
	}

	const bool bIsRemoteServerExecution = CurrentActorInfo &&
		CurrentActorInfo->IsNetAuthority() &&
		CurrentActorInfo->IsLocallyControlled() == false;
	const float EffectiveFireInterval = bIsRemoteServerExecution
		? FMath::Max(0.01f, Weapon->GetFireInterval() * 0.85f)
		: Weapon->GetFireInterval();

	if (UAbilityTask_WaitDelay* FireDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, EffectiveFireInterval))
	{
		FireDelayTask->OnFinish.AddDynamic(this, &ThisClass::OnFireIntervalFinished);
		FireDelayTask->ReadyForActivation();
	}
	else
	{
		OnFireIntervalFinished();
	}
}

void UMyFireAbility::OnFireIntervalFinished()
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, false, false);
}

AMyWeapon* UMyFireAbility::ResolveWeapon(const FGameplayAbilityActorInfo* InActorInfo, FGameplayAbilitySpecHandle InHandle) const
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

void UMyFireAbility::BuildLocalTargetData(const FGameplayAbilityActorInfo* InActorInfo, const AMyWeapon* InWeapon,
	FGameplayAbilityTargetDataHandle& OutTargetDataHandle) const
{
	OutTargetDataHandle.Clear();
	if (InActorInfo == nullptr || IsValid(InWeapon) == false)
	{
		return;
	}

	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	ResolveActorEyesOrControllerViewPoint(InActorInfo, ViewLocation, ViewRotation);

	const AActor* AvatarActor = InActorInfo->AvatarActor.Get();
	const FName AttackRowName = InWeapon->ResolveWeaponAttackRowName();
	const int32 SpreadSeed = FMath::Rand();

	TArray<FHitResult> HitResultArray;
	if (const UMyWeaponAttackSubsystem* AttackSubsystem = UMyWeaponAttackSubsystem::Get(InWeapon))
	{
		AttackSubsystem->PerformLocalHitscanTraces(
			AttackRowName,
			InWeapon->GetMaxRange(),
			ViewLocation,
			ViewRotation.Vector(),
			AvatarActor,
			InWeapon,
			SpreadSeed,
			HitResultArray);
	}

	for (const FHitResult& HitResult : HitResultArray)
	{
		OutTargetDataHandle.Add(new FGameplayAbilityTargetData_SingleTargetHit(HitResult));
	}
}

void UMyFireAbility::ResolveActorEyesOrControllerViewPoint(
	const FGameplayAbilityActorInfo* InActorInfo, FVector& OutViewLocation, FRotator& OutViewRotation)
{
	OutViewLocation = FVector::ZeroVector;
	OutViewRotation = FRotator::ZeroRotator;
	if (InActorInfo == nullptr)
	{
		return;
	}

	if (InActorInfo->PlayerController.IsValid())
	{
		InActorInfo->PlayerController->GetPlayerViewPoint(OutViewLocation, OutViewRotation);
		return;
	}

	if (const APawn* AvatarPawn = Cast<APawn>(InActorInfo->AvatarActor.Get()))
	{
		AvatarPawn->GetActorEyesViewPoint(OutViewLocation, OutViewRotation);
	}
}
