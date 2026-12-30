#include "Ability/MyThrowGrenadeAbility.h"

#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "CollisionQueryParams.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Math/RotationMatrix.h"

#include "Character/MyCharacter.h"
#include "Character/MyPlayerCharacter.h"
#include "Common/MyGameplayTags.h"
#include "Component/MyEquipmentComponent.h"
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
	ActivationBlockedTags.AddTag(MyGameplayTags::State_Character_Dead);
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

	bSpawnNotifyHandled = false;
	bThrowNotifyHandled = false;
	LockedThrowableRowName = NAME_None;
	HeldGrenadeProjectile.Reset();
	PlayingFirstPersonMontage.Reset();

	const AMyPlayerCharacter* PlayerCharacter = Cast<AMyPlayerCharacter>(AvatarCharacter);
	UAnimMontage* ThrowMontage = PlayerCharacter ? PlayerCharacter->ResolveGrenadeTossMontage() : nullptr;
	if (ThrowMontage == nullptr)
	{
		OnAnimNotifySpawnGrenade();
		OnAnimNotifyThrowGrenade();
		const bool bReplicateEndAbility = ActorInfo->IsNetAuthority();
		EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, false);
		return;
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

	OnAnimNotifySpawnGrenade();
	OnAnimNotifyThrowGrenade();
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

	CleanupUnlaunchedHeldGrenade();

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
	HeldGrenadeProjectile.Reset();
	LockedThrowableRowName = NAME_None;
	bSpawnNotifyHandled = false;
	bThrowNotifyHandled = false;

	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void UMyThrowGrenadeAbility::OnAnimNotifySpawnGrenade()
{
	if (bSpawnNotifyHandled || bThrowNotifyHandled || CurrentActorInfo == nullptr)
	{
		return;
	}

	bSpawnNotifyHandled = true;

	if (CurrentActorInfo->IsNetAuthority() == false)
	{
		return;
	}

	AMyCharacter* AvatarCharacter = Cast<AMyCharacter>(CurrentActorInfo->AvatarActor.Get());
	const UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent(CurrentActorInfo);
	const UMyEquipmentComponent* EquipmentComponent = AvatarCharacter
		? AvatarCharacter->FindComponentByClass<UMyEquipmentComponent>()
		: nullptr;
	if (IsValid(AvatarCharacter) == false || AvatarCharacter->IsAlive() == false ||
		InventoryComponent == nullptr || EquipmentComponent == nullptr)
	{
		return;
	}

	const FName EquippedRowName = EquipmentComponent->GetThrowableSlotRowName();
	if (EquippedRowName.IsNone() || InventoryComponent->GetItemCountByRowName(EquippedRowName) <= 0)
	{
		return;
	}

	UWorld* World = AvatarCharacter->GetWorld();
	if (World == nullptr)
	{
		return;
	}

	LockedThrowableRowName = EquippedRowName;
	const TSubclassOf<AMyGrenadeProjectile> ProjectileClass = ResolveThrowableProjectileClass(AvatarCharacter, EquippedRowName);

	FTransform SpawnTransform = AvatarCharacter->GetActorTransform();
	if (const USkeletalMeshComponent* ThirdPersonMesh = AvatarCharacter->GetMesh())
	{
		const FName HandSocketName(TEXT("HandGrip_L"));
		if (ThirdPersonMesh->DoesSocketExist(HandSocketName))
		{
			SpawnTransform = ThirdPersonMesh->GetSocketTransform(HandSocketName);
		}
	}

	AMyGrenadeProjectile* SpawnedProjectile = World->SpawnActorDeferred<AMyGrenadeProjectile>(
		ProjectileClass,
		SpawnTransform,
		AvatarCharacter,
		AvatarCharacter,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (SpawnedProjectile)
	{
		SpawnedProjectile->InitializeHeldInHand(AvatarCharacter, EquippedRowName);
		SpawnedProjectile->FinishSpawning(SpawnTransform);
		HeldGrenadeProjectile = SpawnedProjectile;
	}
}

void UMyThrowGrenadeAbility::OnAnimNotifyThrowGrenade()
{
	if (bThrowNotifyHandled || CurrentActorInfo == nullptr)
	{
		return;
	}

	bThrowNotifyHandled = true;

	if (CurrentActorInfo->IsNetAuthority() == false)
	{
		return;
	}

	AMyCharacter* AvatarCharacter = Cast<AMyCharacter>(CurrentActorInfo->AvatarActor.Get());
	UMyInventoryComponent* InventoryComponent = ResolveInventoryComponent(CurrentActorInfo);
	const UMyEquipmentComponent* EquipmentComponent = AvatarCharacter
		? AvatarCharacter->FindComponentByClass<UMyEquipmentComponent>()
		: nullptr;
	if (IsValid(AvatarCharacter) == false || AvatarCharacter->IsAlive() == false ||
		InventoryComponent == nullptr || EquipmentComponent == nullptr)
	{
		CleanupUnlaunchedHeldGrenade();
		return;
	}

	const FName TargetRowName = LockedThrowableRowName.IsNone() == false
		? LockedThrowableRowName
		: EquipmentComponent->GetThrowableSlotRowName();
	if (TargetRowName.IsNone() || InventoryComponent->ConsumeItemByRowName(TargetRowName, 1) == false)
	{
		CleanupUnlaunchedHeldGrenade();
		return;
	}

	FVector LaunchLocation = AvatarCharacter->GetActorLocation();
	FVector LaunchDirection = AvatarCharacter->GetControlRotation().Vector();
	ComputeCrosshairThrowBallistics(AvatarCharacter, LaunchLocation, LaunchDirection);

	if (AMyGrenadeProjectile* ExistingHeldProjectile = HeldGrenadeProjectile.Get())
	{
		if (IsValid(ExistingHeldProjectile))
		{
			ExistingHeldProjectile->LaunchFromHand(LaunchLocation, LaunchDirection, AvatarCharacter);
			HeldGrenadeProjectile.Reset();
			return;
		}
	}

	UWorld* World = AvatarCharacter->GetWorld();
	if (World == nullptr)
	{
		return;
	}

	const TSubclassOf<AMyGrenadeProjectile> ProjectileClass = ResolveThrowableProjectileClass(AvatarCharacter, TargetRowName);
	const FTransform SpawnTransform(LaunchDirection.Rotation(), LaunchLocation);
	AMyGrenadeProjectile* FallbackProjectile = World->SpawnActorDeferred<AMyGrenadeProjectile>(
		ProjectileClass,
		SpawnTransform,
		AvatarCharacter,
		AvatarCharacter,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (FallbackProjectile)
	{
		FallbackProjectile->InitializeHeldInHand(AvatarCharacter, TargetRowName);
		FallbackProjectile->FinishSpawning(SpawnTransform);
		FallbackProjectile->LaunchFromHand(LaunchLocation, LaunchDirection, AvatarCharacter);
	}
}

void UMyThrowGrenadeAbility::OnMontageTaskCompleted()
{
	if (CurrentActorInfo == nullptr)
	{
		return;
	}

	// 노티파이가 프레임 스킵 등으로 누락되었을 때 손에 생성된 투척물이 남아 있으면 안전하게 발사 처리한다.
	if (bThrowNotifyHandled == false && HeldGrenadeProjectile.IsValid())
	{
		OnAnimNotifyThrowGrenade();
	}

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

TSubclassOf<AMyGrenadeProjectile> UMyThrowGrenadeAbility::ResolveThrowableProjectileClass(
	const AMyCharacter* InAvatarCharacter, FName InThrowableRowName) const
{
	if (InAvatarCharacter && InThrowableRowName.IsNone() == false)
	{
		if (const FMyItemTableRowData* RowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(InAvatarCharacter, InThrowableRowName))
		{
			if (RowData->ThrowableData.ProjectileClass != nullptr)
			{
				return RowData->ThrowableData.ProjectileClass;
			}
		}
	}

	return AMyGrenadeProjectile::StaticClass();
}

void UMyThrowGrenadeAbility::ComputeCrosshairThrowBallistics(
	const AMyCharacter* InAvatarCharacter, FVector& OutLaunchLocation, FVector& OutLaunchDirection) const
{
	if (IsValid(InAvatarCharacter) == false)
	{
		return;
	}

	const UWorld* World = InAvatarCharacter->GetWorld();
	if (World == nullptr)
	{
		return;
	}

	FVector ViewLocation = InAvatarCharacter->GetActorLocation();
	FRotator ViewRotation = InAvatarCharacter->GetControlRotation();
	if (const APlayerController* PlayerController = InAvatarCharacter->GetController<APlayerController>())
	{
		PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	else
	{
		InAvatarCharacter->GetActorEyesViewPoint(ViewLocation, ViewRotation);
	}

	const FRotationMatrix ViewMatrix(ViewRotation);
	const FVector ForwardVector = ViewMatrix.GetUnitAxis(EAxis::X);
	const FVector RightVector = ViewMatrix.GetUnitAxis(EAxis::Y);
	const FVector UpVector = ViewMatrix.GetUnitAxis(EAxis::Z);

	const FVector DesiredLaunchLocation = ViewLocation + (ForwardVector * 44.0f) - (RightVector * 10.0f) - (UpVector * 6.0f);
	OutLaunchLocation = DesiredLaunchLocation;

	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(GrenadeThrowBallistics), false, InAvatarCharacter);
	if (const AMyGrenadeProjectile* HeldProjectile = HeldGrenadeProjectile.Get())
	{
		TraceParams.AddIgnoredActor(HeldProjectile);
	}

	FHitResult SpawnClearanceHit;
	if (World->SweepSingleByChannel(
			SpawnClearanceHit,
			ViewLocation,
			DesiredLaunchLocation,
			FQuat::Identity,
			ECC_Visibility,
			FCollisionShape::MakeSphere(8.0f),
			TraceParams))
	{
		OutLaunchLocation = SpawnClearanceHit.Location - (ForwardVector * 4.0f);
	}

	const float SafeAimTraceDistance = FMath::Max(MinAimConvergenceDistance, CrosshairAimTraceDistance);
	const FVector AimTraceEnd = ViewLocation + (ForwardVector * SafeAimTraceDistance);
	FVector AimPoint = AimTraceEnd;

	FHitResult AimHit;
	if (World->LineTraceSingleByChannel(AimHit, ViewLocation, AimTraceEnd, ECC_Visibility, TraceParams))
	{
		const float HitDistance = FVector::Dist(ViewLocation, AimHit.ImpactPoint);
		AimPoint = (HitDistance >= MinAimConvergenceDistance)
			? AimHit.ImpactPoint
			: (ViewLocation + ForwardVector * MinAimConvergenceDistance);
	}

	const FVector DirectionToAimPoint = (AimPoint - OutLaunchLocation).GetSafeNormal();
	FRotator LaunchRotation = DirectionToAimPoint.IsNearlyZero() ? ViewRotation : DirectionToAimPoint.Rotation();
	LaunchRotation.Pitch = FMath::ClampAngle(LaunchRotation.Pitch + ThrowUpwardPitchOffset, -85.0f, 85.0f);
	OutLaunchDirection = LaunchRotation.Vector().GetSafeNormal();
}

void UMyThrowGrenadeAbility::CleanupUnlaunchedHeldGrenade()
{
	if (CurrentActorInfo && CurrentActorInfo->IsNetAuthority())
	{
		if (AMyGrenadeProjectile* UnlaunchedProjectile = HeldGrenadeProjectile.Get())
		{
			if (IsValid(UnlaunchedProjectile) && UnlaunchedProjectile->IsLaunched() == false)
			{
				UnlaunchedProjectile->Destroy();
			}
		}
	}

	HeldGrenadeProjectile.Reset();
}

UMyInventoryComponent* UMyThrowGrenadeAbility::ResolveInventoryComponent(const FGameplayAbilityActorInfo* InActorInfo) const
{
	const AActor* AvatarActor = InActorInfo ? InActorInfo->AvatarActor.Get() : nullptr;
	return AvatarActor ? AvatarActor->FindComponentByClass<UMyInventoryComponent>() : nullptr;
}
