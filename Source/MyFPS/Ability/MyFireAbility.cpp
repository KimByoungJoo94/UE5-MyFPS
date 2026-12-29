#include "Ability/MyFireAbility.h"

#include "Abilities/GameplayAbilityTargetTypes.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "CollisionQueryParams.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

#include "Character/MyCharacter.h"
#include "Character/MyPlayerCharacter.h"
#include "Common/MyGameplayTags.h"
#include "Component/MyEquipmentComponent.h"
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
		const FHitResult LocalHitResult = PerformLocalLineTrace(ActorInfo, Weapon);

		FGameplayAbilityTargetDataHandle TargetDataHandle;
		TargetDataHandle.Add(new FGameplayAbilityTargetData_SingleTargetHit(LocalHitResult));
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
	const FGameplayAbilityTargetData* FirstTargetData = LocalTargetData.Get(0);
	const FHitResult* ClientHitResult = FirstTargetData ? FirstTargetData->GetHitResult() : nullptr;

	if (IsValid(Weapon) == false || Weapon->HasAmmo() == false || ClientHitResult == nullptr ||
		CommitAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo) == false)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
		return;
	}

	if (UAnimMontage* FireMontage = Weapon->GetCharacterFireMontage())
	{
		UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
			this, NAME_None, FireMontage, 1.0f, NAME_None, false);
		if (MontageTask)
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
		const bool bPredictedCharacterHit = Cast<AMyCharacter>(ClientHitResult->GetActor()) != nullptr;
		const FVector PredictedImpactPoint = ClientHitResult->bBlockingHit
			? FVector(ClientHitResult->ImpactPoint)
			: FVector(ClientHitResult->TraceEnd);
		Weapon->PlayFireFXLocal(PredictedImpactPoint, bPredictedCharacterHit);
	}

	if (CurrentActorInfo->IsNetAuthority())
	{
		const FHitResult AuthoritativeHit = CurrentActorInfo->IsLocallyControlled()
			? *ClientHitResult
			: PerformServerValidatedTrace(CurrentActorInfo, Weapon, *ClientHitResult);

		if (Weapon->ConsumeAmmo(1))
		{
			AActor* AvatarActor = CurrentActorInfo->AvatarActor.Get();
			ApplyHitDamage(AbilitySystemComponent, AvatarActor, Weapon, AuthoritativeHit);

			const bool bHitCharacter = Cast<AMyCharacter>(AuthoritativeHit.GetActor()) != nullptr;
			const FVector ImpactPoint = AuthoritativeHit.bBlockingHit
				? FVector(AuthoritativeHit.ImpactPoint)
				: FVector(AuthoritativeHit.TraceEnd);
			Weapon->MulticastPlayFireFX(ImpactPoint, bHitCharacter);
		}
	}

	const bool bIsRemoteServerExecution = CurrentActorInfo &&
		CurrentActorInfo->IsNetAuthority() &&
		CurrentActorInfo->IsLocallyControlled() == false;
	const float EffectiveFireInterval = bIsRemoteServerExecution
		? FMath::Max(0.01f, Weapon->GetFireInterval() * 0.85f)
		: Weapon->GetFireInterval();

	UAbilityTask_WaitDelay* FireDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, EffectiveFireInterval);
	if (FireDelayTask)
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

FHitResult UMyFireAbility::PerformLocalLineTrace(const FGameplayAbilityActorInfo* InActorInfo, const AMyWeapon* InWeapon) const
{
	APawn* AvatarPawn = InActorInfo ? Cast<APawn>(InActorInfo->AvatarActor.Get()) : nullptr;
	UWorld* World = AvatarPawn ? AvatarPawn->GetWorld() : nullptr;

	FVector ViewLocation = FVector::ZeroVector;
	FRotator ViewRotation = FRotator::ZeroRotator;
	if (InActorInfo && InActorInfo->PlayerController.IsValid())
	{
		InActorInfo->PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	else if (AvatarPawn)
	{
		AvatarPawn->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	}

	const FVector TraceStart = ViewLocation;
	const FVector TraceEnd = TraceStart + (ViewRotation.Vector() * InWeapon->GetMaxRange());

	FHitResult HitResult(TraceStart, TraceEnd);
	if (World)
	{
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MyWeaponFireLocalTrace), false, AvatarPawn);
		QueryParams.AddIgnoredActor(InWeapon);
		QueryParams.bReturnPhysicalMaterial = true;

		const bool bHit = World->LineTraceSingleByChannel(HitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
		if (bHit == false)
		{
			HitResult.TraceStart = TraceStart;
			HitResult.TraceEnd = TraceEnd;
			HitResult.Location = TraceEnd;
			HitResult.ImpactPoint = TraceEnd;
		}
	}

	return HitResult;
}

FHitResult UMyFireAbility::PerformServerValidatedTrace(const FGameplayAbilityActorInfo* InActorInfo, const AMyWeapon* InWeapon,
	const FHitResult& InClientHit) const
{
	APawn* AvatarPawn = InActorInfo ? Cast<APawn>(InActorInfo->AvatarActor.Get()) : nullptr;
	UWorld* World = AvatarPawn ? AvatarPawn->GetWorld() : nullptr;

	FVector ServerViewLocation = FVector::ZeroVector;
	FRotator ServerViewRotation = FRotator::ZeroRotator;
	if (InActorInfo && InActorInfo->PlayerController.IsValid())
	{
		InActorInfo->PlayerController->GetPlayerViewPoint(ServerViewLocation, ServerViewRotation);
	}
	else if (AvatarPawn)
	{
		AvatarPawn->GetActorEyesViewPoint(ServerViewLocation, ServerViewRotation);
	}

	const FVector ClientTraceStart(InClientHit.TraceStart);
	const bool bOriginWithinTolerance = FVector::DistSquared(ClientTraceStart, ServerViewLocation) <= FMath::Square(250.0f);
	const FVector TraceStart = bOriginWithinTolerance ? ClientTraceStart : ServerViewLocation;

	const FVector ClientTargetPoint = InClientHit.bBlockingHit
		? FVector(InClientHit.ImpactPoint)
		: FVector(InClientHit.TraceEnd);
	FVector AimDirection = (ClientTargetPoint - TraceStart).GetSafeNormal();
	if (AimDirection.IsNearlyZero())
	{
		AimDirection = ServerViewRotation.Vector();
	}

	const FVector TraceEnd = TraceStart + (AimDirection * InWeapon->GetMaxRange());

	FHitResult ServerHitResult(TraceStart, TraceEnd);
	if (World)
	{
		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MyWeaponFireServerTrace), false, AvatarPawn);
		QueryParams.AddIgnoredActor(InWeapon);
		QueryParams.bReturnPhysicalMaterial = true;

		const bool bHit = World->LineTraceSingleByChannel(ServerHitResult, TraceStart, TraceEnd, ECC_Visibility, QueryParams);
		if (bHit == false)
		{
			ServerHitResult.TraceStart = TraceStart;
			ServerHitResult.TraceEnd = TraceEnd;
			ServerHitResult.Location = TraceEnd;
			ServerHitResult.ImpactPoint = TraceEnd;
		}
	}

	return ServerHitResult;
}

void UMyFireAbility::ApplyHitDamage(UAbilitySystemComponent* InSourceASC, AActor* InAvatarActor, AMyWeapon* InWeapon,
	const FHitResult& InServerHit) const
{
	if (InSourceASC == nullptr || IsValid(InWeapon) == false || InServerHit.bBlockingHit == false)
	{
		return;
	}

	AActor* HitActor = InServerHit.GetActor();
	if (IsValid(HitActor) == false || HitActor == InAvatarActor)
	{
		return;
	}

	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(HitActor);
	const TSubclassOf<UGameplayEffect> DamageEffectClass = InWeapon->GetDamageGameplayEffectClass();
	if (TargetASC == nullptr || DamageEffectClass == nullptr)
	{
		return;
	}

	APawn* AvatarPawn = Cast<APawn>(InAvatarActor);
	FGameplayEffectContextHandle EffectContext = InSourceASC->MakeEffectContext();
	EffectContext.AddSourceObject(InWeapon);
	EffectContext.AddInstigator(InAvatarActor, AvatarPawn ? AvatarPawn->GetController() : nullptr);
	EffectContext.AddHitResult(InServerHit);

	const FGameplayEffectSpecHandle DamageSpecHandle = InSourceASC->MakeOutgoingSpec(DamageEffectClass, GetAbilityLevel(), EffectContext);
	if (DamageSpecHandle.IsValid())
	{
		DamageSpecHandle.Data->SetSetByCallerMagnitude(MyGameplayTags::Data_Damage, InWeapon->GetBaseDamage());
		InSourceASC->ApplyGameplayEffectSpecToTarget(*DamageSpecHandle.Data.Get(), TargetASC);
	}
}
