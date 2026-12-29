#include "Ability/MyThrowGrenadeAbility.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitDelay.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "CollisionQueryParams.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

#include "Character/MyCharacter.h"
#include "Character/MyPlayerCharacter.h"
#include "Common/MyGameplayTags.h"
#include "Component/MyInventoryComponent.h"
#include "Data/DataTable/MyItemTableRowData.h"
#include "Subsystem/MyGameDataSubsystem.h"
#include "Weapon/MyGrenadeProjectile.h"

UMyThrowGrenadeAbility::UMyThrowGrenadeAbility()
{
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::LocalPredicted;

	FGameplayTagContainer AssetTagContainer;
	AssetTagContainer.AddTag(MyGameplayTags::Ability_Weapon_ThrowGrenade);
	SetAssetTags(AssetTagContainer);

	ActivationOwnedTags.AddTag(MyGameplayTags::State_Weapon_ThrowingGrenade);
	CancelAbilitiesWithTag.AddTag(MyGameplayTags::Ability_Weapon_HoldBreath);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_ThrowingGrenade);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_Equipping);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_Reloading);
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Weapon_Firing);
}

bool UMyThrowGrenadeAbility::CanActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	if (Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags) == false)
	{
		return false;
	}

	const AMyCharacter* AvatarCharacter = ActorInfo ? Cast<AMyCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	return AvatarCharacter != nullptr && AvatarCharacter->IsAlive();
}

void UMyThrowGrenadeAbility::ActivateAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AMyCharacter* AvatarCharacter = ActorInfo ? Cast<AMyCharacter>(ActorInfo->AvatarActor.Get()) : nullptr;
	if (ActorInfo == nullptr || AvatarCharacter == nullptr || AvatarCharacter->IsAlive() == false ||
		CommitAbility(Handle, ActorInfo, ActivationInfo) == false)
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	bReleaseHandled = false;
	PlayingFirstPersonMontage.Reset();

	const AMyPlayerCharacter* PlayerCharacter = Cast<AMyPlayerCharacter>(AvatarCharacter);
	UAnimMontage* ThrowMontage = PlayerCharacter ? PlayerCharacter->ResolveGrenadeTossMontage() : nullptr;
	if (ThrowMontage == nullptr)
	{
		TryConsumeAndSpawnGrenade();
		const bool bReplicateEndAbility = ActorInfo->IsNetAuthority();
		EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, false);
		return;
	}

	if (UAbilityTask_WaitDelay* ReleaseDelayTask = UAbilityTask_WaitDelay::WaitDelay(this, SpawnDelaySeconds))
	{
		ReleaseDelayTask->OnFinish.AddDynamic(this, &ThisClass::OnReleaseDelayTaskFinished);
		ReleaseDelayTask->ReadyForActivation();
	}
	else
	{
		TryConsumeAndSpawnGrenade();
	}

	if (ActorInfo->IsLocallyControlled())
	{
		if (USkeletalMeshComponent* FirstPersonMesh = AvatarCharacter->GetFirstPersonMesh())
		{
			if (UAnimInstance* FirstPersonAnimInstance = FirstPersonMesh->GetAnimInstance())
			{
				FirstPersonAnimInstance->Montage_Play(ThrowMontage, 1.0f);
				PlayingFirstPersonMontage = ThrowMontage;
			}
		}
	}

	if (UAbilityTask_PlayMontageAndWait* MontageTask = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(
			this, NAME_None, ThrowMontage, 1.0f, NAME_None, true))
	{
		MontageTask->OnCompleted.AddDynamic(this, &ThisClass::OnMontageTaskCompleted);
		MontageTask->OnBlendOut.AddDynamic(this, &ThisClass::OnMontageTaskCompleted);
		MontageTask->OnInterrupted.AddDynamic(this, &ThisClass::OnMontageTaskCancelled);
		MontageTask->OnCancelled.AddDynamic(this, &ThisClass::OnMontageTaskCancelled);
		MontageTask->ReadyForActivation();
		return;
	}

	TryConsumeAndSpawnGrenade();
	const bool bReplicateEndAbility = ActorInfo->IsNetAuthority();
	EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, false);
}

void UMyThrowGrenadeAbility::EndAbility(const FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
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

	PlayingFirstPersonMontage.Reset();
	bReleaseHandled = false;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMyThrowGrenadeAbility::OnReleaseDelayTaskFinished()
{
	TryConsumeAndSpawnGrenade();
}

void UMyThrowGrenadeAbility::OnMontageTaskCompleted()
{
	if (CurrentActorInfo == nullptr)
	{
		return;
	}

	TryConsumeAndSpawnGrenade();

	const bool bReplicateEndAbility = CurrentActorInfo->IsNetAuthority();
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, bReplicateEndAbility, false);
}

void UMyThrowGrenadeAbility::OnMontageTaskCancelled()
{
	if (CurrentActorInfo == nullptr)
	{
		return;
	}

	const bool bReplicateEndAbility = CurrentActorInfo->IsNetAuthority();
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, bReplicateEndAbility, true);
}

void UMyThrowGrenadeAbility::TryConsumeAndSpawnGrenade()
{
	if (bReleaseHandled || CurrentActorInfo == nullptr)
	{
		return;
	}

	bReleaseHandled = true;

	if (CurrentActorInfo->IsNetAuthority() == false)
	{
		return;
	}

	AMyCharacter* AvatarCharacter = Cast<AMyCharacter>(CurrentActorInfo->AvatarActor.Get());
	UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent(CurrentActorInfo);
	if (IsValid(AvatarCharacter) == false || AvatarCharacter->IsAlive() == false || InventoryComponent == nullptr)
	{
		return;
	}

	FName ConsumedRowName = NAME_None;
	if (InventoryComponent->ConsumeFirstThrowable(ConsumedRowName) == false)
	{
		// 수류탄이 0개일 때는 몽타주만 재생하고 투사체는 생성하지 않는다.
		return;
	}

	UWorld* World = AvatarCharacter->GetWorld();
	if (World == nullptr)
	{
		return;
	}

	TSubclassOf<AMyGrenadeProjectile> ProjectileClass = AMyGrenadeProjectile::StaticClass();
	if (const FMyItemTableRowData* RowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(AvatarCharacter, ConsumedRowName))
	{
		if (RowData->ThrowableData.ProjectileClass != nullptr)
		{
			ProjectileClass = RowData->ThrowableData.ProjectileClass;
		}
	}

	FVector ViewLocation = AvatarCharacter->GetActorLocation();
	FRotator ViewRotation = AvatarCharacter->GetControlRotation();
	if (const APlayerController* PlayerController = AvatarCharacter->GetController<APlayerController>())
	{
		PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	else
	{
		AvatarCharacter->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	}

	const FRotationMatrix ViewMatrix(ViewRotation);
	const FVector ForwardVector = ViewMatrix.GetUnitAxis(EAxis::X);
	const FVector RightVector = ViewMatrix.GetUnitAxis(EAxis::Y);
	const FVector UpVector = ViewMatrix.GetUnitAxis(EAxis::Z);

	const FVector DesiredSpawnLocation = ViewLocation + (ForwardVector * 45.0f) - (RightVector * 14.0f) - (UpVector * 10.0f);
	FVector FinalSpawnLocation = DesiredSpawnLocation;

	FCollisionQueryParams SafeSpawnTraceParams(SCENE_QUERY_STAT(GrenadeSpawnClearance), false, AvatarCharacter);
	FHitResult SpawnClearanceHit;
	if (World->SweepSingleByChannel(
			SpawnClearanceHit,
			ViewLocation,
			DesiredSpawnLocation,
			FQuat::Identity,
			ECC_Visibility,
			FCollisionShape::MakeSphere(8.0f),
			SafeSpawnTraceParams))
	{
		FinalSpawnLocation = SpawnClearanceHit.Location - (ForwardVector * 4.0f);
	}

	FRotator LaunchRotation = ViewRotation;
	LaunchRotation.Pitch = FMath::ClampAngle(LaunchRotation.Pitch + ThrowUpwardPitchOffset, -85.0f, 85.0f);
	const FVector ThrowDirection = LaunchRotation.Vector().GetSafeNormal();

	const FTransform SpawnTransform(LaunchRotation, FinalSpawnLocation);
	AMyGrenadeProjectile* SpawnedProjectile = World->SpawnActorDeferred<AMyGrenadeProjectile>(
		ProjectileClass,
		SpawnTransform,
		AvatarCharacter,
		AvatarCharacter,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);

	if (SpawnedProjectile)
	{
		SpawnedProjectile->InitializeThrow(ThrowDirection, AvatarCharacter);
		SpawnedProjectile->FinishSpawning(SpawnTransform);
	}
}

UMyInventoryComponent* UMyThrowGrenadeAbility::ResolveInventoryComponent(const FGameplayAbilityActorInfo* InActorInfo) const
{
	const AActor* AvatarActor = InActorInfo ? InActorInfo->AvatarActor.Get() : nullptr;
	return AvatarActor ? AvatarActor->FindComponentByClass<UMyInventoryComponent>() : nullptr;
}
