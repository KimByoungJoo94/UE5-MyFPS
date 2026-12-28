#include "MyPlayerCharacter.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/SkeletalMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "Math/RotationMatrix.h"
#include "Math/UnrealMathUtility.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"

#include "Ability/MyEquipAbility.h"
#include "Ability/MyInteractAbility.h"
#include "Common/MyGameplayTags.h"
#include "Component/MyCharacterMovementComponent.h"
#include "Component/MyEquipmentComponent.h"
#include "Component/MyInventoryComponent.h"
#include "Data/DataAsset/MyPlayerInputDataAsset.h"
#include "Data/DataAsset/MyWeaponAnimDataAsset.h"
#include "Item/MyFieldItem.h"
#include "MyFPS.h"
#include "Player/MyPlayerController.h"
#include "Player/MyPlayerState.h"
#include "Subsystem/MyGameDataSubsystem.h"
#include "Weapon/MyWeapon.h"

AMyPlayerCharacter::AMyPlayerCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FirstPersonMesh"));
	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	FirstPersonMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FirstPersonMesh->SetGenerateOverlapEvents(false);
	FirstPersonMesh->SetCastShadow(false);

	static const ConstructorHelpers::FObjectFinder<USkeletalMesh> DefaultCharacterMeshAsset(
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Manny_Simple.SKM_Manny_Simple"));
	if (DefaultCharacterMeshAsset.Succeeded())
	{
		FirstPersonMesh->SetSkeletalMeshAsset(DefaultCharacterMeshAsset.Object);
	}

	static ConstructorHelpers::FClassFinder<UAnimInstance> DefaultFirstPersonAnimBPClass(
		TEXT("/Game/FirstPerson/Anims/ABP_FP_Copy"));
	if (DefaultFirstPersonAnimBPClass.Succeeded())
	{
		FirstPersonMesh->SetAnimInstanceClass(DefaultFirstPersonAnimBPClass.Class);
	}
	else
	{
		static ConstructorHelpers::FClassFinder<UAnimInstance> FallbackCharacterAnimBPClass(
			TEXT("/Game/MyFPS/Character/Animation/ABP_PlayerCharacter"));
		if (FallbackCharacterAnimBPClass.Succeeded())
		{
			FirstPersonMesh->SetAnimInstanceClass(FallbackCharacterAnimBPClass.Class);
		}
	}

	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	CameraComponent->SetupAttachment(FirstPersonMesh, FName(TEXT("head")));
	CameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
	CameraComponent->SetRelativeScale3D(FVector::OneVector);
	CameraComponent->SetAbsolute(false, false, false);
	CameraComponent->SetMobility(EComponentMobility::Movable);
	CameraComponent->SetAutoActivate(true);
	CameraComponent->SetVisibility(true);
	CameraComponent->SetHiddenInGame(false);
	CameraComponent->bUsePawnControlRotation = true;
	CameraComponent->bLockToHmd = true;

	CameraComponent->SetProjectionMode(ECameraProjectionMode::Perspective);
	CameraComponent->SetFieldOfView(90.0f);
	CameraComponent->SetEnableFirstPersonFieldOfView(true);
	CameraComponent->SetFirstPersonFieldOfView(70.0f);
	CameraComponent->SetEnableFirstPersonScale(true);
	CameraComponent->SetFirstPersonScale(0.6f);
	CameraComponent->SetAspectRatio(1.777778f);
	CameraComponent->SetConstraintAspectRatio(false);
	CameraComponent->SetAspectRatioAxisConstraint(EAspectRatioAxisConstraint::AspectRatio_MaintainXFOV);
	CameraComponent->bOverrideAspectRatioAxisConstraint = false;
	CameraComponent->SetUseFieldOfViewForLOD(true);
	CameraComponent->SetOverscan(0.0f);
	CameraComponent->SetAsymmetricOverscan(FVector4f::Zero());
	CameraComponent->SetScaleResolutionWithOverscan(false);
	CameraComponent->SetCropOverscan(false);

	CameraComponent->SetOrthoWidth(1536.0f);
	CameraComponent->SetAutoCalculateOrthoPlanes(true);
	CameraComponent->SetAutoPlaneShift(0.0f);
	CameraComponent->SetOrthoNearClipPlane(-768.0f);
	CameraComponent->SetOrthoFarClipPlane(2097152.0f);
	CameraComponent->SetUpdateOrthoPlanes(true);
	CameraComponent->SetUseCameraHeightAsViewTarget(true);
	CameraComponent->SetPostProcessBlendWeight(1.0f);
	CameraComponent->PostProcessSettings = FPostProcessSettings();

#if WITH_EDITORONLY_DATA
	CameraComponent->bDrawFrustumAllowed = true;
	CameraComponent->bCameraMeshHiddenInGame = true;
#endif

	InventoryComponent = CreateDefaultSubobject<UMyInventoryComponent>(TEXT("InventoryComponent"));
	EquipmentComponent = CreateDefaultSubobject<UMyEquipmentComponent>(TEXT("EquipmentComponent"));
}

AMyFieldItem* AMyPlayerCharacter::FindBestInteractableFieldItem() const
{
	if (IsAlive() == false)
	{
		return nullptr;
	}

	TArray<AActor*> OverlappingActorArray;
	GetOverlappingActors(OverlappingActorArray, AMyFieldItem::StaticClass());
	if (OverlappingActorArray.IsEmpty())
	{
		return nullptr;
	}

	FVector ViewLocation = GetActorLocation();
	FRotator ViewRotation = GetControlRotation();
	if (const APlayerController* PlayerController = GetController<APlayerController>())
	{
		PlayerController->GetPlayerViewPoint(ViewLocation, ViewRotation);
	}
	else
	{
		GetActorEyesViewPoint(ViewLocation, ViewRotation);
	}

	const FVector ViewDirection = ViewRotation.Vector().GetSafeNormal();
	AMyFieldItem* BestFieldItem = nullptr;
	float BestScore = -MAX_flt;

	for (AActor* CandidateActor : OverlappingActorArray)
	{
		AMyFieldItem* FieldItem = Cast<AMyFieldItem>(CandidateActor);
		if (IsValid(FieldItem) == false || FieldItem->CanInteract(this) == false)
		{
			continue;
		}

		const FVector ToItem = FieldItem->GetActorLocation() - ViewLocation;
		const float Distance = FMath::Max(1.0f, ToItem.Size());
		const FVector DirectionToItem = ToItem / Distance;
		const float LookAlignment = FVector::DotProduct(ViewDirection, DirectionToItem);
		const float DistancePenalty = Distance * 0.001f;
		const float CandidateScore = LookAlignment - DistancePenalty;

		if (CandidateScore > BestScore)
		{
			BestScore = CandidateScore;
			BestFieldItem = FieldItem;
		}
	}

	return BestFieldItem;
}

void AMyPlayerCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	const bool bCurrentlySliding = IsSliding();
	if (IsLocallyControlled() && FirstPersonMesh)
	{
		float TargetVerticalOffsetZ = 0.0f;
		if (bCurrentlySliding)
		{
			TargetVerticalOffsetZ = -FirstPersonSlideOffsetZ;
		}
		else if (bIsCrouched)
		{
			TargetVerticalOffsetZ = -FirstPersonCrouchOffsetZ;
		}

		CurrentFirstPersonCrouchOffsetZ = FMath::FInterpTo(
			CurrentFirstPersonCrouchOffsetZ,
			TargetVerticalOffsetZ,
			DeltaTime,
			FirstPersonCrouchInterpSpeed);
		FirstPersonMesh->SetRelativeLocation(FVector(0.0f, 0.0f, CurrentFirstPersonCrouchOffsetZ));
	}

	Super::CalcCamera(DeltaTime, OutResult);

	if (IsLocallyControlled() == false)
	{
		return;
	}

	AMyWeapon* EquippedWeapon = EquipmentComponent ? EquipmentComponent->GetEquippedWeapon() : nullptr;
	FTransform AdsSocketTransform = FTransform::Identity;
	const bool bHasValidAdsTarget = IsValid(EquippedWeapon) && EquippedWeapon->TryGetFirstPersonAimTransform(AdsSocketTransform);
	const bool bShouldAim = bWantsToAim && bHasValidAdsTarget && CanAimCurrently();

	SetAimingTagActive(bShouldAim);

	const UCharacterMovementComponent* MoveComponent = GetCharacterMovement();
	const bool bShouldApplySprintFOV = (bShouldAim == false) &&
		(bCurrentlySliding == false) &&
		IsSprinting() &&
		MoveComponent != nullptr &&
		GetVelocity().SizeSquared2D() > FMath::Square(MoveComponent->MaxWalkSpeed + 10.0f);
	CurrentSprintCameraAlpha = FMath::FInterpTo(
		CurrentSprintCameraAlpha,
		bShouldApplySprintFOV ? 1.0f : 0.0f,
		DeltaTime,
		SprintFieldOfViewInterpSpeed);

	CurrentSlideCameraAlpha = FMath::FInterpTo(
		CurrentSlideCameraAlpha,
		bCurrentlySliding ? 1.0f : 0.0f,
		DeltaTime,
		SlideCameraInterpSpeed);

	if (CurrentSprintCameraAlpha > KINDA_SMALL_NUMBER && SprintFieldOfViewOffset > KINDA_SMALL_NUMBER)
	{
		const float SmoothedSprintAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, CurrentSprintCameraAlpha, 1.5f);
		OutResult.FOV += SprintFieldOfViewOffset * SmoothedSprintAlpha;
	}

	if (CurrentSlideCameraAlpha > KINDA_SMALL_NUMBER)
	{
		const float SmoothedSlideAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, CurrentSlideCameraAlpha, 1.5f);
		if (bShouldAim == false && SlideFieldOfViewOffset > KINDA_SMALL_NUMBER)
		{
			OutResult.FOV += SlideFieldOfViewOffset * SmoothedSlideAlpha;
		}
		OutResult.Rotation.Roll += SlideCameraRollAngle * SmoothedSlideAlpha * (1.0f - CurrentAimAlpha);
	}

	const float TargetAlpha = bShouldAim ? 1.0f : 0.0f;
	const float InterpSpeed = IsValid(EquippedWeapon) ? EquippedWeapon->GetAimInterpSpeed() : 14.0f;
	CurrentAimAlpha = FMath::FInterpTo(CurrentAimAlpha, TargetAlpha, DeltaTime, InterpSpeed);

	if (CurrentAimAlpha <= KINDA_SMALL_NUMBER || bHasValidAdsTarget == false)
	{
		if (IsValid(EquippedWeapon))
		{
			EquippedWeapon->SetAimVisualAlpha(0.0f);
		}
		return;
	}

	const float SmoothedAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, CurrentAimAlpha, 1.5f);
	EquippedWeapon->SetAimVisualAlpha(SmoothedAlpha);

	OutResult.Location = FMath::Lerp(OutResult.Location, AdsSocketTransform.GetLocation(), SmoothedAlpha);

	FRotator TargetAdsRotation = AdsSocketTransform.Rotator();
	TargetAdsRotation.Roll = OutResult.Rotation.Roll;
	const FQuat BlendedRotation = FQuat::Slerp(OutResult.Rotation.Quaternion(), TargetAdsRotation.Quaternion(), SmoothedAlpha);
	OutResult.Rotation = BlendedRotation.Rotator();

	OutResult.FOV = FMath::Lerp(OutResult.FOV, EquippedWeapon->GetAimFieldOfView(), SmoothedAlpha);
	if (OutResult.bUseFirstPersonParameters)
	{
		OutResult.FirstPersonFOV = FMath::Lerp(
			OutResult.FirstPersonFOV,
			EquippedWeapon->GetAimFirstPersonFieldOfView(),
			SmoothedAlpha);
	}
}

void AMyPlayerCharacter::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	EnsureDualMeshSetup();
}

void AMyPlayerCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	EnsureDualMeshSetup();
}

void AMyPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	EnsureDualMeshSetup();

	if (FirstPersonMesh)
	{
		FirstPersonMesh->VisibilityBasedAnimTickOption = IsLocallyControlled()
			? EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones
			: EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
	}

	CachedDefaultThirdPersonAnimClass = GetMesh() ? TSubclassOf<UAnimInstance>(GetMesh()->GetAnimClass()) : nullptr;
	CachedDefaultFirstPersonAnimClass = (FirstPersonMesh && FirstPersonMesh->GetAnimClass())
		? TSubclassOf<UAnimInstance>(FirstPersonMesh->GetAnimClass())
		: CachedDefaultThirdPersonAnimClass;

	if (FirstPersonMesh && FirstPersonMesh->GetAnimClass() == nullptr && CachedDefaultFirstPersonAnimClass)
	{
		FirstPersonMesh->SetAnimInstanceClass(CachedDefaultFirstPersonAnimClass);
	}

	EquipmentComponent->OnEquippedWeaponChanged.AddUObject(this, &ThisClass::OnEquippedWeaponChanged);
	if (GetMesh())
	{
		GetMesh()->OnAnimInitialized.AddUniqueDynamic(this, &ThisClass::OnMeshAnimInitialized);
	}
	if (FirstPersonMesh)
	{
		FirstPersonMesh->OnAnimInitialized.AddUniqueDynamic(this, &ThisClass::OnFirstPersonMeshAnimInitialized);
	}
	RefreshEquipmentAnimation();
}

void AMyPlayerCharacter::EnsureDualMeshSetup()
{
	if (USkeletalMeshComponent* ThirdPersonMesh = GetMesh())
	{
		ThirdPersonMesh->SetOwnerNoSee(true);
		ThirdPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;
	}

	if (FirstPersonMesh)
	{
		if (GetMesh() && FirstPersonMesh->GetAttachParent() != GetMesh())
		{
			FirstPersonMesh->AttachToComponent(GetMesh(), FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}
		FirstPersonMesh->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, CurrentFirstPersonCrouchOffsetZ), FRotator::ZeroRotator);
		FirstPersonMesh->SetOnlyOwnerSee(true);
		FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
		FirstPersonMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		FirstPersonMesh->SetGenerateOverlapEvents(false);
		FirstPersonMesh->SetCastShadow(false);

		if (FirstPersonMesh->GetSkeletalMeshAsset() == nullptr && GetMesh() && GetMesh()->GetSkeletalMeshAsset() != nullptr)
		{
			FirstPersonMesh->SetSkeletalMeshAsset(GetMesh()->GetSkeletalMeshAsset());
		}

		if (FirstPersonMesh->GetAnimClass() == nullptr && GetMesh() && GetMesh()->GetAnimClass())
		{
			FirstPersonMesh->SetAnimInstanceClass(GetMesh()->GetAnimClass());
		}
	}

	if (CameraComponent && FirstPersonMesh)
	{
		static const FName HeadSocketName(TEXT("head"));
		if (CameraComponent->GetAttachParent() != FirstPersonMesh || CameraComponent->GetAttachSocketName() != HeadSocketName)
		{
			CameraComponent->AttachToComponent(FirstPersonMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, HeadSocketName);
			CameraComponent->SetRelativeLocationAndRotation(FVector(-2.8f, 5.89f, 0.0f), FRotator(0.0f, 90.0f, -90.0f));
		}
	}
}

UAnimMontage* AMyPlayerCharacter::ResolveUnarmedAttackMontage() const
{
	if (const UMyWeaponAnimDataAsset* WeaponAnimDataAsset = UMyGameDataSubsystem::FindDataAsset<UMyWeaponAnimDataAsset>(this))
	{
		if (const FMyWeaponAnimSet* UnarmedSet = WeaponAnimDataAsset->FindAnimSet(MyGameplayTags::Weapon_Type_Unarmed))
		{
			if (UnarmedSet->ThirdPersonFireMontage)
			{
				return UnarmedSet->ThirdPersonFireMontage;
			}
		}
	}

	return UnarmedAttackMontage;
}

void AMyPlayerCharacter::ApplyEquippedLocomotionFlag(UAnimInstance* InAnimInstance, bool bInEquipped)
{
	if (InAnimInstance == nullptr)
	{
		return;
	}

	static const FName UseEquippedLocomotionPropertyName(TEXT("UseEquippedLocomotion"));
	if (const FBoolProperty* UseEquippedLocomotionProperty = FindFProperty<FBoolProperty>(
			InAnimInstance->GetClass(), UseEquippedLocomotionPropertyName))
	{
		UseEquippedLocomotionProperty->SetPropertyValue_InContainer(InAnimInstance, bInEquipped);
	}
}

void AMyPlayerCharacter::OnEquippedWeaponChanged()
{
	RefreshEquipmentAnimation();
}

void AMyPlayerCharacter::OnMeshAnimInitialized()
{
	RefreshEquipmentAnimation();
}

void AMyPlayerCharacter::OnFirstPersonMeshAnimInitialized()
{
	RefreshEquipmentAnimation();
}

void AMyPlayerCharacter::RefreshEquipmentAnimation()
{
	if (bIsRefreshingEquipmentAnimation)
	{
		return;
	}

	TGuardValue<bool> RefreshGuard(bIsRefreshingEquipmentAnimation, true);

	AMyWeapon* EquippedWeapon = EquipmentComponent ? EquipmentComponent->GetEquippedWeapon() : nullptr;
	const bool bHasEquippedWeapon = IsValid(EquippedWeapon);
	const bool bWeaponActorChanged = (PreviousEquippedWeapon.Get() != EquippedWeapon);
	if (bWeaponActorChanged)
	{
		if (AMyWeapon* PrevWeapon = PreviousEquippedWeapon.Get())
		{
			PrevWeapon->SetAimVisualAlpha(0.0f);
		}
	}
	PreviousEquippedWeapon = EquippedWeapon;

	if (bHasEquippedWeapon)
	{
		EquippedWeapon->AttachMeshesToCharacter(this);
	}

	const UMyWeaponAnimDataAsset* WeaponAnimDataAsset = UMyGameDataSubsystem::FindDataAsset<UMyWeaponAnimDataAsset>(this);
	const FGameplayTag ActiveWeaponTag = bHasEquippedWeapon
		? EquippedWeapon->GetWeaponTypeTag()
		: MyGameplayTags::Weapon_Type_Unarmed;
	const FMyWeaponAnimSet* ActiveAnimSet = WeaponAnimDataAsset ? WeaponAnimDataAsset->FindAnimSet(ActiveWeaponTag) : nullptr;

	const TSubclassOf<UAnimInstance> TargetThirdPersonAnimClass =
		(ActiveAnimSet && ActiveAnimSet->ThirdPersonAnimClass)
			? ActiveAnimSet->ThirdPersonAnimClass
			: CachedDefaultThirdPersonAnimClass;

	const TSubclassOf<UAnimInstance> TargetFirstPersonAnimClass =
		(ActiveAnimSet && ActiveAnimSet->FirstPersonAnimClass)
			? ActiveAnimSet->FirstPersonAnimClass
			: CachedDefaultFirstPersonAnimClass;

	if (GetMesh() && TargetThirdPersonAnimClass && GetMesh()->GetAnimClass() != TargetThirdPersonAnimClass)
	{
		GetMesh()->SetAnimInstanceClass(TargetThirdPersonAnimClass);
	}

	if (FirstPersonMesh && TargetFirstPersonAnimClass && FirstPersonMesh->GetAnimClass() != TargetFirstPersonAnimClass)
	{
		FirstPersonMesh->SetAnimInstanceClass(TargetFirstPersonAnimClass);
	}

	UAnimInstance* ThirdPersonAnimInstance = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr;
	UAnimInstance* FirstPersonAnimInstance = FirstPersonMesh ? FirstPersonMesh->GetAnimInstance() : nullptr;

	UAnimMontage* ActiveUnarmedMontage = ResolveUnarmedAttackMontage();
	if (bHasEquippedWeapon && ActiveUnarmedMontage != nullptr)
	{
		if (ThirdPersonAnimInstance && ThirdPersonAnimInstance->Montage_IsPlaying(ActiveUnarmedMontage))
		{
			StopAnimMontage(ActiveUnarmedMontage);
		}
		if (FirstPersonAnimInstance && FirstPersonAnimInstance->Montage_IsPlaying(ActiveUnarmedMontage))
		{
			FirstPersonAnimInstance->Montage_Stop(0.15f, ActiveUnarmedMontage);
		}
		BufferedUnarmedAttackSectionName = NAME_None;
		BufferedUnarmedAttackMontageInstanceID = INDEX_NONE;
	}

	ApplyEquippedLocomotionFlag(ThirdPersonAnimInstance, bHasEquippedWeapon);
	ApplyEquippedLocomotionFlag(FirstPersonAnimInstance, bHasEquippedWeapon);

	if (bWeaponActorChanged)
	{
		CurrentAimAlpha = 0.0f;
	}

	if (bWeaponActorChanged && bHasEquippedWeapon)
	{
		if (ThirdPersonAnimInstance)
		{
			if (UAnimMontage* ThirdPersonEquipMontage = EquippedWeapon->GetThirdPersonEquipMontage())
			{
				ThirdPersonAnimInstance->Montage_Play(ThirdPersonEquipMontage, 1.0f);
			}
		}

		if (IsLocallyControlled() && FirstPersonAnimInstance)
		{
			if (UAnimMontage* FirstPersonEquipMontage = EquippedWeapon->GetFirstPersonEquipMontage())
			{
				FirstPersonAnimInstance->Montage_Play(FirstPersonEquipMontage, 1.0f);
			}
		}
	}
}

void AMyPlayerCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();

	EnsureDualMeshSetup();
	if (FirstPersonMesh)
	{
		FirstPersonMesh->VisibilityBasedAnimTickOption = IsLocallyControlled()
			? EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones
			: EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;

		if (AController* CurrentController = GetController())
		{
			FirstPersonMesh->AddTickPrerequisiteActor(CurrentController);
		}
	}
}

void AMyPlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (FirstPersonMesh)
	{
		FirstPersonMesh->VisibilityBasedAnimTickOption = IsLocallyControlled()
			? EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones
			: EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;

		if (NewController)
		{
			FirstPersonMesh->AddTickPrerequisiteActor(NewController);
		}
	}

	InitializeAbilitySystem();
}

void AMyPlayerCharacter::UnPossessed()
{
	bWantsToPrimaryAttack = false;
	bWantsToAim = false;
	CurrentAimAlpha = 0.0f;
	CurrentSprintCameraAlpha = 0.0f;
	CurrentSlideCameraAlpha = 0.0f;
	CurrentFirstPersonCrouchOffsetZ = 0.0f;
	SetAimingTagActive(false);
	UnCrouch();

	if (UMyCharacterMovementComponent* MyMovementComponent = GetMyCharacterMovement())
	{
		MyMovementComponent->ResetMovementState();
	}

	if (FirstPersonMesh)
	{
		FirstPersonMesh->SetRelativeLocation(FVector::ZeroVector);

		if (AController* PlayerController = GetController())
		{
			FirstPersonMesh->RemoveTickPrerequisiteActor(PlayerController);
		}
	}

	UninitializeAbilitySystem();

	Super::UnPossessed();
}

void AMyPlayerCharacter::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	InitializeAbilitySystem();
}

void AMyPlayerCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UninitializeAbilitySystem();

	Super::EndPlay(EndPlayReason);
}

void AMyPlayerCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	const UMyPlayerInputDataAsset* InputDataAsset = UMyGameDataSubsystem::FindDataAsset<UMyPlayerInputDataAsset>(this);
	if (InputDataAsset == nullptr)
	{
		UE_LOG(LogMyFPS, Warning, TEXT("AMyPlayerCharacter::SetupPlayerInputComponent: UMyPlayerInputDataAsset not found in GameDataSubsystem."));
		return;
	}

	if (APlayerController* PlayerController = GetController<APlayerController>())
	{
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			if (InputDataAsset->DefaultMappingContext)
			{
				InputSubsystem->AddMappingContext(InputDataAsset->DefaultMappingContext, 0);
			}

			if (InputDataAsset->MouseLookMappingContext)
			{
				InputSubsystem->AddMappingContext(InputDataAsset->MouseLookMappingContext, 0);
			}
		}
	}

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (InputDataAsset->MoveAction)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->MoveAction, ETriggerEvent::Triggered, this, &AMyPlayerCharacter::MoveInput);
		}

		if (InputDataAsset->LookAction)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->LookAction, ETriggerEvent::Triggered, this, &AMyPlayerCharacter::LookInput);
		}

		if (InputDataAsset->MouseLookAction)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->MouseLookAction, ETriggerEvent::Triggered, this, &AMyPlayerCharacter::LookInput);
		}

		if (InputDataAsset->JumpAction)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->JumpAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::StartJumpInput);
			EnhancedInputComponent->BindAction(InputDataAsset->JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
			EnhancedInputComponent->BindAction(InputDataAsset->JumpAction, ETriggerEvent::Canceled, this, &ACharacter::StopJumping);
		}

		if (InputDataAsset->SprintAction)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->SprintAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::ToggleSprintInput);
		}

		if (InputDataAsset->CrouchAction)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->CrouchAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::ToggleCrouchInput);
		}

		if (InputDataAsset->PrimaryAttackAction)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->PrimaryAttackAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::StartPrimaryAttackInput);
			EnhancedInputComponent->BindAction(InputDataAsset->PrimaryAttackAction, ETriggerEvent::Triggered, this, &AMyPlayerCharacter::TriggeredPrimaryAttackInput);
			EnhancedInputComponent->BindAction(InputDataAsset->PrimaryAttackAction, ETriggerEvent::Completed, this, &AMyPlayerCharacter::StopPrimaryAttackInput);
			EnhancedInputComponent->BindAction(InputDataAsset->PrimaryAttackAction, ETriggerEvent::Canceled, this, &AMyPlayerCharacter::StopPrimaryAttackInput);
		}

		if (InputDataAsset->AimAction)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->AimAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::StartAimInput);
			EnhancedInputComponent->BindAction(InputDataAsset->AimAction, ETriggerEvent::Completed, this, &AMyPlayerCharacter::StopAimInput);
			EnhancedInputComponent->BindAction(InputDataAsset->AimAction, ETriggerEvent::Canceled, this, &AMyPlayerCharacter::StopAimInput);
		}

		if (InputDataAsset->ReloadAction)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->ReloadAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::ReloadInput);
		}

		if (InputDataAsset->ToggleFireModeAction)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->ToggleFireModeAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::ToggleFireModeInput);
		}

		if (InputDataAsset->InteractAction)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->InteractAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::InteractInput);
		}

		if (InputDataAsset->InventoryAction)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->InventoryAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::InventoryInput);
		}

		if (InputDataAsset->WeaponSlot1Action)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->WeaponSlot1Action, ETriggerEvent::Started, this, &AMyPlayerCharacter::WeaponSlot1Input);
		}

		if (InputDataAsset->WeaponSlot2Action)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->WeaponSlot2Action, ETriggerEvent::Started, this, &AMyPlayerCharacter::WeaponSlot2Input);
		}

		if (InputDataAsset->WeaponSlot3Action)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->WeaponSlot3Action, ETriggerEvent::Started, this, &AMyPlayerCharacter::WeaponSlot3Input);
		}

		if (InputDataAsset->WeaponSlot4Action)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->WeaponSlot4Action, ETriggerEvent::Started, this, &AMyPlayerCharacter::WeaponSlot4Input);
		}
	}
}

void AMyPlayerCharacter::InitializeAbilitySystem()
{
	AMyPlayerState* MyPlayerState = GetPlayerState<AMyPlayerState>();
	UAbilitySystemComponent* AbilitySystemComponent = MyPlayerState ? MyPlayerState->GetAbilitySystemComponent() : nullptr;
	if (InitializedAbilitySystemComponent.Get() != AbilitySystemComponent)
	{
		UninitializeAbilitySystem();
	}

	if (AbilitySystemComponent)
	{
		InitializedAbilitySystemComponent = AbilitySystemComponent;
		AbilitySystemComponent->InitAbilityActorInfo(MyPlayerState, this);

		if (HasAuthority())
		{
			if (bHealthInitialized == false)
			{
				InitializeHealthAttributes(AbilitySystemComponent);
				bHealthInitialized = true;
			}

			if (AbilitySystemComponent->FindAbilitySpecFromClass(UMyEquipAbility::StaticClass()) == nullptr)
			{
				AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UMyEquipAbility::StaticClass(), 1));
			}

			if (AbilitySystemComponent->FindAbilitySpecFromClass(UMyInteractAbility::StaticClass()) == nullptr)
			{
				AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UMyInteractAbility::StaticClass(), 1));
			}
		}
	}
}

void AMyPlayerCharacter::UninitializeAbilitySystem()
{
	if (UAbilitySystemComponent* AbilitySystemComponent = InitializedAbilitySystemComponent.Get())
	{
		if (AbilitySystemComponent->GetAvatarActor() == this)
		{
			AbilitySystemComponent->SetAvatarActor(nullptr);
		}
	}

	InitializedAbilitySystemComponent.Reset();
}

void AMyPlayerCharacter::MoveInput(const FInputActionValue& InValue)
{
	const FVector2D& MoveAxis = InValue.Get<FVector2D>();
	const FRotator ControlYaw(0.0f, GetControlRotation().Yaw, 0.0f);
	const FRotationMatrix ControlRotationMatrix(ControlYaw);

	AddMovementInput(ControlRotationMatrix.GetUnitAxis(EAxis::X), MoveAxis.Y);
	AddMovementInput(ControlRotationMatrix.GetUnitAxis(EAxis::Y), MoveAxis.X);
}

void AMyPlayerCharacter::LookInput(const FInputActionValue& InValue)
{
	const FVector2D& LookAxis = InValue.Get<FVector2D>();

	AddControllerYawInput(LookAxis.X);
	AddControllerPitchInput(LookAxis.Y);
}

void AMyPlayerCharacter::StartJumpInput()
{
	if (IsAlive() == false)
	{
		return;
	}

	if (const AMyPlayerController* MyPlayerController = GetController<AMyPlayerController>())
	{
		if (MyPlayerController->IsInventoryOpen())
		{
			return;
		}
	}

	UMyCharacterMovementComponent* MyMovementComponent = GetMyCharacterMovement();
	if (MyMovementComponent && MyMovementComponent->IsSliding())
	{
		MyMovementComponent->CancelSlide();
		UnCrouch();
		return;
	}

	if (bIsCrouched || (MyMovementComponent && MyMovementComponent->bWantsToCrouch))
	{
		UnCrouch();
		return;
	}

	Jump();
}

void AMyPlayerCharacter::ToggleSprintInput()
{
	if (IsAlive() == false)
	{
		return;
	}

	if (const AMyPlayerController* MyPlayerController = GetController<AMyPlayerController>())
	{
		if (MyPlayerController->IsInventoryOpen())
		{
			return;
		}
	}

	UMyCharacterMovementComponent* MyMovementComponent = GetMyCharacterMovement();
	if (MyMovementComponent == nullptr)
	{
		return;
	}

	if (MyMovementComponent->WantsToSprint())
	{
		StopSprinting();
		return;
	}

	if (const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
	{
		if (AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Reloading))
		{
			return;
		}
	}

	bWantsToPrimaryAttack = false;
	StopAimInput();
	if (MyMovementComponent->IsSliding())
	{
		MyMovementComponent->CancelSlide();
	}
	if (bIsCrouched || MyMovementComponent->bWantsToCrouch)
	{
		UnCrouch();
	}
	MyMovementComponent->SetSprintRequested(true);
}

void AMyPlayerCharacter::StopSprinting()
{
	if (UMyCharacterMovementComponent* MyMovementComponent = GetMyCharacterMovement())
	{
		MyMovementComponent->SetSprintRequested(false);
	}
}

void AMyPlayerCharacter::ToggleCrouchInput()
{
	if (IsAlive() == false)
	{
		return;
	}

	if (const AMyPlayerController* MyPlayerController = GetController<AMyPlayerController>())
	{
		if (MyPlayerController->IsInventoryOpen())
		{
			return;
		}
	}

	UMyCharacterMovementComponent* MyMovementComponent = GetMyCharacterMovement();
	if (MyMovementComponent == nullptr)
	{
		return;
	}

	if (MyMovementComponent->IsSliding())
	{
		MyMovementComponent->CancelSlide();
		return;
	}

	if (bIsCrouched || MyMovementComponent->bWantsToCrouch)
	{
		UnCrouch();
		return;
	}

	if (MyMovementComponent->TryStartSlide())
	{
		Crouch();
		return;
	}

	if (MyMovementComponent->IsMovingOnGround())
	{
		StopSprinting();
		Crouch();
	}
}

void AMyPlayerCharacter::StartPrimaryAttackInput()
{
	if (IsAlive() == false)
	{
		bWantsToPrimaryAttack = false;
		return;
	}

	if (const AMyPlayerController* MyPlayerController = GetController<AMyPlayerController>())
	{
		if (MyPlayerController->IsInventoryOpen())
		{
			bWantsToPrimaryAttack = false;
			return;
		}
	}

	StopSprinting();

	if (EquipmentComponent && EquipmentComponent->GetEquippedWeapon() != nullptr)
	{
		bWantsToPrimaryAttack = true;
		TryActivateEquippedWeaponFire();
		return;
	}

	bWantsToPrimaryAttack = false;
	StartOrQueueUnarmedAttack();
}

void AMyPlayerCharacter::TriggeredPrimaryAttackInput()
{
	if (bWantsToPrimaryAttack == false)
	{
		return;
	}

	if (IsAlive() == false)
	{
		bWantsToPrimaryAttack = false;
		return;
	}

	if (const AMyPlayerController* MyPlayerController = GetController<AMyPlayerController>())
	{
		if (MyPlayerController->IsInventoryOpen())
		{
			bWantsToPrimaryAttack = false;
			return;
		}
	}

	const AMyWeapon* EquippedWeapon = EquipmentComponent ? EquipmentComponent->GetEquippedWeapon() : nullptr;
	if (IsValid(EquippedWeapon) == false || EquippedWeapon->IsAutomaticFireMode() == false || EquippedWeapon->HasAmmo() == false)
	{
		return;
	}

	TryActivateEquippedWeaponFire();
}

void AMyPlayerCharacter::StopPrimaryAttackInput()
{
	bWantsToPrimaryAttack = false;
}

bool AMyPlayerCharacter::TryActivateEquippedWeaponFire()
{
	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent();
	if (AbilitySystemComponent == nullptr)
	{
		return false;
	}

	if (AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Firing) ||
		AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Equipping) ||
		AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Reloading))
	{
		return false;
	}

	FGameplayTagContainer FireAbilityTagContainer;
	FireAbilityTagContainer.AddTag(MyGameplayTags::Ability_Weapon_Fire);
	return AbilitySystemComponent->TryActivateAbilitiesByTag(FireAbilityTagContainer);
}

void AMyPlayerCharacter::StartAimInput()
{
	if (CanAimCurrently() == false)
	{
		return;
	}

	StopSprinting();
	bWantsToAim = true;
}

void AMyPlayerCharacter::StopAimInput()
{
	bWantsToAim = false;
	SetAimingTagActive(false);
}

void AMyPlayerCharacter::ReloadInput()
{
	if (IsAlive() == false || EquipmentComponent == nullptr || EquipmentComponent->GetEquippedWeapon() == nullptr)
	{
		return;
	}

	if (const AMyPlayerController* MyPlayerController = GetController<AMyPlayerController>())
	{
		if (MyPlayerController->IsInventoryOpen())
		{
			return;
		}
	}

	bWantsToPrimaryAttack = false;
	StopSprinting();

	if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
	{
		FGameplayTagContainer ReloadAbilityTagContainer;
		ReloadAbilityTagContainer.AddTag(MyGameplayTags::Ability_Weapon_Reload);
		AbilitySystemComponent->TryActivateAbilitiesByTag(ReloadAbilityTagContainer);
	}
}

void AMyPlayerCharacter::ToggleFireModeInput()
{
	if (IsAlive() == false || EquipmentComponent == nullptr || EquipmentComponent->GetEquippedWeapon() == nullptr)
	{
		return;
	}

	if (const AMyPlayerController* MyPlayerController = GetController<AMyPlayerController>())
	{
		if (MyPlayerController->IsInventoryOpen())
		{
			return;
		}
	}

	bWantsToPrimaryAttack = false;
	EquipmentComponent->RequestToggleFireMode();
}

void AMyPlayerCharacter::InteractInput()
{
	if (IsAlive() == false)
	{
		return;
	}

	if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
	{
		FGameplayTagContainer InteractAbilityTagContainer;
		InteractAbilityTagContainer.AddTag(MyGameplayTags::Ability_Interaction);
		AbilitySystemComponent->TryActivateAbilitiesByTag(InteractAbilityTagContainer);
	}
}

void AMyPlayerCharacter::InventoryInput()
{
	bWantsToPrimaryAttack = false;
	bWantsToAim = false;
	SetAimingTagActive(false);
	StopSprinting();

	if (AMyPlayerController* MyPlayerController = GetController<AMyPlayerController>())
	{
		MyPlayerController->ToggleInventory();
	}
}

void AMyPlayerCharacter::WeaponSlot1Input()
{
	SelectWeaponSlotInput(0);
}

void AMyPlayerCharacter::WeaponSlot2Input()
{
	SelectWeaponSlotInput(1);
}

void AMyPlayerCharacter::WeaponSlot3Input()
{
	SelectWeaponSlotInput(2);
}

void AMyPlayerCharacter::WeaponSlot4Input()
{
	SelectWeaponSlotInput(3);
}

void AMyPlayerCharacter::SelectWeaponSlotInput(int32 InSlotIndex)
{
	if (IsAlive() == false || EquipmentComponent == nullptr)
	{
		return;
	}

	if (const AMyPlayerController* MyPlayerController = GetController<AMyPlayerController>())
	{
		if (MyPlayerController->IsInventoryOpen())
		{
			return;
		}
	}

	bWantsToPrimaryAttack = false;
	EquipmentComponent->RequestActivateSlot(InSlotIndex);
}

bool AMyPlayerCharacter::CanAimCurrently() const
{
	if (IsAlive() == false || EquipmentComponent == nullptr || EquipmentComponent->GetEquippedWeapon() == nullptr)
	{
		return false;
	}

	if (const AMyPlayerController* MyPlayerController = GetController<AMyPlayerController>())
	{
		if (MyPlayerController->IsInventoryOpen())
		{
			return false;
		}
	}

	if (const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
	{
		if (AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Equipping) ||
			AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Reloading))
		{
			return false;
		}
	}

	return true;
}

void AMyPlayerCharacter::SetAimingTagActive(bool bInActive)
{
	if (bAimingTagApplied == bInActive)
	{
		return;
	}

	if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
	{
		if (bInActive)
		{
			AbilitySystemComponent->AddLooseGameplayTag(MyGameplayTags::State_Weapon_Aiming);
		}
		else
		{
			AbilitySystemComponent->RemoveLooseGameplayTag(MyGameplayTags::State_Weapon_Aiming);
		}

		bAimingTagApplied = bInActive;
	}
	else if (bInActive == false)
	{
		bAimingTagApplied = false;
	}
}

void AMyPlayerCharacter::StartOrQueueUnarmedAttack()
{
	UAnimMontage* ActiveUnarmedMontage = ResolveUnarmedAttackMontage();
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (ActiveUnarmedMontage == nullptr || AnimInstance == nullptr)
	{
		return;
	}

	const FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(ActiveUnarmedMontage);
	if (MontageInstance == nullptr)
	{
		BufferedUnarmedAttackSectionName = NAME_None;
		BufferedUnarmedAttackMontageInstanceID = INDEX_NONE;

		const FName& FirstUnarmedAttackSectionName(TEXT("Attack_01"));
		if (ActiveUnarmedMontage->IsValidSectionName(FirstUnarmedAttackSectionName))
		{
			PlayAnimMontage(ActiveUnarmedMontage, 1.0f, FirstUnarmedAttackSectionName);
		}

		return;
	}

	const FName& CurrentSectionName = MontageInstance->GetCurrentSection();
	if (GetNextUnarmedAttackSectionName(CurrentSectionName).IsNone() == false)
	{
		BufferedUnarmedAttackSectionName = CurrentSectionName;
		BufferedUnarmedAttackMontageInstanceID = MontageInstance->GetInstanceID();
	}
}

void AMyPlayerCharacter::TryAdvanceUnarmedCombo(const UAnimSequenceBase* InAnimation, int32 InMontageInstanceID)
{
	UAnimMontage* ActiveUnarmedMontage = ResolveUnarmedAttackMontage();
	if (ActiveUnarmedMontage == nullptr ||
		InAnimation != ActiveUnarmedMontage ||
		BufferedUnarmedAttackMontageInstanceID != InMontageInstanceID ||
		BufferedUnarmedAttackSectionName.IsNone())
	{
		return;
	}

	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance == nullptr)
	{
		return;
	}

	const FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(ActiveUnarmedMontage);
	if (MontageInstance == nullptr ||
		MontageInstance->GetInstanceID() != InMontageInstanceID ||
		MontageInstance->GetCurrentSection() != BufferedUnarmedAttackSectionName)
	{
		return;
	}

	const FName NextSectionName = GetNextUnarmedAttackSectionName(BufferedUnarmedAttackSectionName);
	BufferedUnarmedAttackSectionName = NAME_None;
	BufferedUnarmedAttackMontageInstanceID = INDEX_NONE;

	if (ActiveUnarmedMontage->IsValidSectionName(NextSectionName))
	{
		AnimInstance->Montage_JumpToSection(NextSectionName, ActiveUnarmedMontage);
	}
}

FName AMyPlayerCharacter::GetNextUnarmedAttackSectionName(FName InCurrentSectionName)
{
	if (InCurrentSectionName.IsEqual(TEXT("Attack_01")))
	{
		return FName(TEXT("Attack_02"));
	}

	if (InCurrentSectionName.IsEqual(TEXT("Attack_02")))
	{
		return FName(TEXT("Attack_03"));
	}

	return NAME_None;
}
