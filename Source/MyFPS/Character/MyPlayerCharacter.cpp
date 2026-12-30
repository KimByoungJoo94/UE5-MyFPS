#include "MyPlayerCharacter.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Camera/CameraTypes.h"
#include "CollisionQueryParams.h"
#include "Components/CapsuleComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "CoreGlobals.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "Math/RotationMatrix.h"
#include "Math/UnrealMathUtility.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"

#include "Ability/MyEquipAbility.h"
#include "Ability/MyHoldBreathAbility.h"
#include "Ability/MyInteractAbility.h"
#include "Ability/MyThrowGrenadeAbility.h"
#include "Attribute/MyHealthAttributeSet.h"
#include "Common/MyGameplayTags.h"
#include "Component/MyCharacterMovementComponent.h"
#include "Component/MyEquipmentComponent.h"
#include "Component/MyInventoryComponent.h"
#include "Data/DataAsset/MyPlayerInputDataAsset.h"
#include "Data/DataAsset/MyWeaponAnimDataAsset.h"
#include "Data/DataTable/MyWeaponRecoilTableRowData.h"
#include "GameMode/MyRespawnGameModeInterface.h"
#include "Item/MyFieldItem.h"
#include "MyFPS.h"
#include "Player/MyPlayerCameraManager.h"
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

	static const ConstructorHelpers::FObjectFinder<UAnimSequence> DefaultDeathFront01(
		TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_01.MM_Death_Front_01"));
	if (DefaultDeathFront01.Succeeded())
	{
		DeathFrontAnimArray.Add(DefaultDeathFront01.Object);
	}

	static const ConstructorHelpers::FObjectFinder<UAnimSequence> DefaultDeathFront02(
		TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_02.MM_Death_Front_02"));
	if (DefaultDeathFront02.Succeeded())
	{
		DeathFrontAnimArray.Add(DefaultDeathFront02.Object);
	}

	static const ConstructorHelpers::FObjectFinder<UAnimSequence> DefaultDeathFront03(
		TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Front_03.MM_Death_Front_03"));
	if (DefaultDeathFront03.Succeeded())
	{
		DeathFrontAnimArray.Add(DefaultDeathFront03.Object);
	}

	static const ConstructorHelpers::FObjectFinder<UAnimSequence> DefaultDeathBack01(
		TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Back_01.MM_Death_Back_01"));
	if (DefaultDeathBack01.Succeeded())
	{
		DeathBackAnim = DefaultDeathBack01.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UAnimSequence> DefaultDeathLeft01(
		TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Left_01.MM_Death_Left_01"));
	if (DefaultDeathLeft01.Succeeded())
	{
		DeathLeftAnim = DefaultDeathLeft01.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UAnimSequence> DefaultDeathRight01(
		TEXT("/Game/Characters/Mannequins/Anims/Death/MM_Death_Right_01.MM_Death_Right_01"));
	if (DefaultDeathRight01.Succeeded())
	{
		DeathRightAnim = DefaultDeathRight01.Object;
	}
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

void AMyPlayerCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (IsLocallyControlled())
	{
		UpdateHoldBreathState(DeltaSeconds);
		UpdateWeaponRecoil(DeltaSeconds);
	}
}

void AMyPlayerCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	if (bIsDead || bLocalDeathPresentationStarted)
	{
		Super::CalcCamera(DeltaTime, OutResult);
		if (IsLocallyControlled())
		{
			UpdateDeathFirstPersonCamera(DeltaTime, OutResult);
		}
		return;
	}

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

		if (DeltaTime > KINDA_SMALL_NUMBER && LastViewSwayUpdateFrame != GFrameCounter)
		{
			CurrentFirstPersonCrouchOffsetZ = FMath::FInterpTo(
				CurrentFirstPersonCrouchOffsetZ,
				TargetVerticalOffsetZ,
				DeltaTime,
				FirstPersonCrouchInterpSpeed);
		}
		FirstPersonMesh->SetRelativeLocationAndRotation(
			FVector(0.0f, 0.0f, CurrentFirstPersonCrouchOffsetZ),
			FRotator::ZeroRotator);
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

	const bool bHoldingBreathInAds = bShouldAim && IsHoldingBreath();
	const UAbilitySystemComponent* CurrentASC = GetAbilitySystemComponent();
	const bool bCurrentlyThrowingGrenade = CurrentASC != nullptr &&
		CurrentASC->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_ThrowingGrenade);

	const bool bCanAdvanceCameraState = (DeltaTime > KINDA_SMALL_NUMBER) && (LastViewSwayUpdateFrame != GFrameCounter);
	if (bCanAdvanceCameraState)
	{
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

		CurrentGrenadeThrowCameraAlpha = FMath::FInterpTo(
			CurrentGrenadeThrowCameraAlpha,
			bCurrentlyThrowingGrenade ? 1.0f : 0.0f,
			DeltaTime,
			GrenadeThrowCameraInterpSpeed);

		const float TargetAlpha = bShouldAim ? 1.0f : 0.0f;
		const float InterpSpeed = IsValid(EquippedWeapon) ? EquippedWeapon->GetAimInterpSpeed() : 14.0f;
		CurrentAimAlpha = FMath::FInterpTo(CurrentAimAlpha, TargetAlpha, DeltaTime, InterpSpeed);

		CurrentHoldBreathFocusAlpha = FMath::FInterpTo(
			CurrentHoldBreathFocusAlpha,
			bHoldingBreathInAds ? 1.0f : 0.0f,
			DeltaTime,
			HoldBreathInterpSpeed);
	}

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

	if (CurrentGrenadeThrowCameraAlpha > KINDA_SMALL_NUMBER)
	{
		const float SmoothedThrowAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, CurrentGrenadeThrowCameraAlpha, 1.5f);
		if (FMath::Abs(GrenadeThrowFieldOfViewOffset) > KINDA_SMALL_NUMBER)
		{
			OutResult.FOV += GrenadeThrowFieldOfViewOffset * SmoothedThrowAlpha;
		}
		if (OutResult.bUseFirstPersonParameters && FMath::Abs(GrenadeThrowFirstPersonFOVOffset) > KINDA_SMALL_NUMBER)
		{
			OutResult.FirstPersonFOV = FMath::Clamp(
				OutResult.FirstPersonFOV + (GrenadeThrowFirstPersonFOVOffset * SmoothedThrowAlpha),
				20.0f,
				120.0f);
		}
	}

	float SmoothedAimAlpha = 0.0f;
	if (CurrentAimAlpha > KINDA_SMALL_NUMBER && bHasValidAdsTarget)
	{
		SmoothedAimAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, CurrentAimAlpha, 1.5f);
		EquippedWeapon->SetAimVisualAlpha(SmoothedAimAlpha);

		OutResult.FOV = FMath::Lerp(OutResult.FOV, EquippedWeapon->GetAimFieldOfView(), SmoothedAimAlpha);
		if (CurrentHoldBreathFocusAlpha > KINDA_SMALL_NUMBER && FMath::Abs(HoldBreathFieldOfViewOffset) > KINDA_SMALL_NUMBER)
		{
			const float SmoothedFocusAlpha = FMath::InterpEaseInOut(0.0f, 1.0f, CurrentHoldBreathFocusAlpha, 1.5f);
			OutResult.FOV = FMath::Clamp(
				OutResult.FOV + (HoldBreathFieldOfViewOffset * SmoothedFocusAlpha * SmoothedAimAlpha),
				20.0f,
				120.0f);
		}
		if (OutResult.bUseFirstPersonParameters)
		{
			OutResult.FirstPersonFOV = FMath::Lerp(
				OutResult.FirstPersonFOV,
				EquippedWeapon->GetAimFirstPersonFieldOfView(),
				SmoothedAimAlpha);
		}
	}
	else if (IsValid(EquippedWeapon))
	{
		EquippedWeapon->SetAimVisualAlpha(0.0f);
	}

	ApplyFirstPersonBobAndCameraSway(
		DeltaTime,
		SmoothedAimAlpha,
		bHasValidAdsTarget,
		AdsSocketTransform,
		bCurrentlySliding,
		OutResult);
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

	CurrentBreathRemaining = MaxHoldBreathDuration;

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
		FirstPersonMesh->AddTickPrerequisiteActor(this);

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

UAnimMontage* AMyPlayerCharacter::ResolveGrenadeTossMontage() const
{
	if (GrenadeTossMontage != nullptr)
	{
		return GrenadeTossMontage;
	}

	static const TCHAR* DefaultGrenadeMontagePath = TEXT("/Game/MyFPS/Character/Animation/AM_GrenadeToss.AM_GrenadeToss");
	return LoadObject<UAnimMontage>(nullptr, DefaultGrenadeMontagePath);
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
	if (bIsRefreshingEquipmentAnimation || bIsDead || bLocalDeathPresentationStarted)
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
		ResetWeaponRecoilState();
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
	StopHoldBreath();
	SetBreathExhaustedTagActive(false);
	CurrentAimAlpha = 0.0f;
	CurrentHoldBreathFocusAlpha = 0.0f;
	CurrentSprintCameraAlpha = 0.0f;
	CurrentSlideCameraAlpha = 0.0f;
	CurrentGrenadeThrowCameraAlpha = 0.0f;
	CurrentGrenadeThrowWhipAlpha = 0.0f;
	bHasGrenadeThrowBoneBaseline = false;
	CurrentFirstPersonCrouchOffsetZ = 0.0f;
	ResetViewBobAndSwayState();
	ResetWeaponRecoilState();
	SetAimingTagActive(false);
	UnCrouch();

	if (UMyCharacterMovementComponent* MyMovementComponent = GetMyCharacterMovement())
	{
		MyMovementComponent->ResetMovementState();
	}

	if (FirstPersonMesh)
	{
		FirstPersonMesh->SetRelativeLocationAndRotation(FVector::ZeroVector, FRotator::ZeroRotator);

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
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DeathRagdollTimerHandle);
		World->GetTimerManager().ClearTimer(DeathSettleCheckTimerHandle);
	}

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
			EnhancedInputComponent->BindAction(InputDataAsset->SprintAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::StartSprintOrHoldBreathInput);
			EnhancedInputComponent->BindAction(InputDataAsset->SprintAction, ETriggerEvent::Triggered, this, &AMyPlayerCharacter::TriggeredHoldBreathInput);
			EnhancedInputComponent->BindAction(InputDataAsset->SprintAction, ETriggerEvent::Completed, this, &AMyPlayerCharacter::StopHoldBreathInput);
			EnhancedInputComponent->BindAction(InputDataAsset->SprintAction, ETriggerEvent::Canceled, this, &AMyPlayerCharacter::StopHoldBreathInput);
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

		if (InputDataAsset->ThrowGrenadeAction)
		{
			EnhancedInputComponent->BindAction(InputDataAsset->ThrowGrenadeAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::ThrowGrenadeInput);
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

			if (UMyHealthAttributeSet* HealthAttributeSet = MyPlayerState->GetHealthAttributeSet())
			{
				if (BoundHealthAttributeSet.Get() != HealthAttributeSet || OutOfHealthDelegateHandle.IsValid() == false)
				{
					if (UMyHealthAttributeSet* PrevHealthSet = BoundHealthAttributeSet.Get())
					{
						if (OutOfHealthDelegateHandle.IsValid())
						{
							PrevHealthSet->OnOutOfHealth.Remove(OutOfHealthDelegateHandle);
						}
					}

					BoundHealthAttributeSet = HealthAttributeSet;
					OutOfHealthDelegateHandle = HealthAttributeSet->OnOutOfHealth.AddUObject(
						this, &ThisClass::OnHealthAttributeSetOutOfHealth);
				}
			}

			if (AbilitySystemComponent->FindAbilitySpecFromClass(UMyEquipAbility::StaticClass()) == nullptr)
			{
				AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UMyEquipAbility::StaticClass(), 1));
			}

			if (AbilitySystemComponent->FindAbilitySpecFromClass(UMyInteractAbility::StaticClass()) == nullptr)
			{
				AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UMyInteractAbility::StaticClass(), 1));
			}

			if (AbilitySystemComponent->FindAbilitySpecFromClass(UMyHoldBreathAbility::StaticClass()) == nullptr)
			{
				AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UMyHoldBreathAbility::StaticClass(), 1));
			}

			if (AbilitySystemComponent->FindAbilitySpecFromClass(UMyThrowGrenadeAbility::StaticClass()) == nullptr)
			{
				AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UMyThrowGrenadeAbility::StaticClass(), 1));
			}
		}
	}
}

void AMyPlayerCharacter::UninitializeAbilitySystem()
{
	if (UMyHealthAttributeSet* HealthAttributeSet = BoundHealthAttributeSet.Get())
	{
		if (OutOfHealthDelegateHandle.IsValid())
		{
			HealthAttributeSet->OnOutOfHealth.Remove(OutOfHealthDelegateHandle);
		}
	}
	OutOfHealthDelegateHandle.Reset();
	BoundHealthAttributeSet.Reset();

	if (UAbilitySystemComponent* AbilitySystemComponent = InitializedAbilitySystemComponent.Get())
	{
		AbilitySystemComponent->RemoveLooseGameplayTag(MyGameplayTags::State_Character_Dead);
		AbilitySystemComponent->RemoveLooseGameplayTag(MyGameplayTags::State_Weapon_Aiming);
		AbilitySystemComponent->RemoveLooseGameplayTag(MyGameplayTags::State_Weapon_BreathExhausted);

		if (AbilitySystemComponent->GetAvatarActor() == this)
		{
			AbilitySystemComponent->SetAvatarActor(nullptr);
		}
	}

	bAimingTagApplied = false;
	bBreathExhaustedTagApplied = false;
	InitializedAbilitySystemComponent.Reset();
}

void AMyPlayerCharacter::MoveInput(const FInputActionValue& InValue)
{
	if (IsAlive() == false)
	{
		return;
	}

	const FVector2D& MoveAxis = InValue.Get<FVector2D>();
	const FRotator ControlYaw(0.0f, GetControlRotation().Yaw, 0.0f);
	const FRotationMatrix ControlRotationMatrix(ControlYaw);

	AddMovementInput(ControlRotationMatrix.GetUnitAxis(EAxis::X), MoveAxis.Y);
	AddMovementInput(ControlRotationMatrix.GetUnitAxis(EAxis::Y), MoveAxis.X);
}

void AMyPlayerCharacter::LookInput(const FInputActionValue& InValue)
{
	if (IsAlive() == false)
	{
		return;
	}

	const FVector2D& LookAxis = InValue.Get<FVector2D>();
	const FRotator ControlRotBefore = GetControlRotation();

	AddControllerYawInput(LookAxis.X);
	AddControllerPitchInput(LookAxis.Y);

	const FRotator ControlRotAfter = GetControlRotation();
	const float UserPitchDelta = FRotator::NormalizeAxis(ControlRotAfter.Pitch - ControlRotBefore.Pitch);
	const float UserYawDelta = FRotator::NormalizeAxis(ControlRotAfter.Yaw - ControlRotBefore.Yaw);

	if (UserPitchDelta < 0.0f && RecoverableRecoilOffset.Y > 0.0f)
	{
		RecoverableRecoilOffset.Y = FMath::Max(0.0f, RecoverableRecoilOffset.Y + UserPitchDelta);
	}

	if (FMath::Abs(RecoverableRecoilOffset.X) > KINDA_SMALL_NUMBER &&
		(UserYawDelta * RecoverableRecoilOffset.X) < 0.0f)
	{
		if (FMath::Abs(UserYawDelta) >= FMath::Abs(RecoverableRecoilOffset.X))
		{
			RecoverableRecoilOffset.X = 0.0f;
		}
		else
		{
			RecoverableRecoilOffset.X += UserYawDelta;
		}
	}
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

void AMyPlayerCharacter::StartSprintOrHoldBreathInput()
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

	if (bWantsToAim && CanAimCurrently())
	{
		StopSprinting();
		bWantsToHoldBreath = true;
		TryActivateHoldBreath();
		return;
	}

	bWantsToHoldBreath = false;
	ToggleSprintInput();
}

void AMyPlayerCharacter::TriggeredHoldBreathInput()
{
	if (bWantsToHoldBreath == false)
	{
		return;
	}

	if (bWantsToAim == false || CanAimCurrently() == false)
	{
		if (bWantsToAim == false)
		{
			bWantsToHoldBreath = false;
		}
		return;
	}

	if (IsHoldingBreath() == false && IsBreathExhausted() == false)
	{
		TryActivateHoldBreath();
	}
}

void AMyPlayerCharacter::StopHoldBreathInput()
{
	StopHoldBreath();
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
		if (AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Reloading) ||
			AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_ThrowingGrenade))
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

bool AMyPlayerCharacter::IsHoldingBreath() const
{
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent();
	return AbilitySystemComponent != nullptr &&
		AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_HoldingBreath);
}

float AMyPlayerCharacter::GetHoldBreathRatio() const
{
	return MaxHoldBreathDuration > KINDA_SMALL_NUMBER
		? FMath::Clamp(CurrentBreathRemaining / MaxHoldBreathDuration, 0.0f, 1.0f)
		: 0.0f;
}

bool AMyPlayerCharacter::CanHoldBreathCurrently() const
{
	if (bWantsToAim == false || CanAimCurrently() == false || bBreathExhaustedTagApplied)
	{
		return false;
	}

	if (IsSliding() || IsSprinting())
	{
		return false;
	}

	return CurrentBreathRemaining >= MinHoldBreathStartDuration;
}

bool AMyPlayerCharacter::TryActivateHoldBreath()
{
	if (CanHoldBreathCurrently() == false)
	{
		return false;
	}

	SetAimingTagActive(true);

	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent();
	if (AbilitySystemComponent == nullptr)
	{
		return false;
	}

	FGameplayTagContainer HoldBreathAbilityTagContainer;
	HoldBreathAbilityTagContainer.AddTag(MyGameplayTags::Ability_Weapon_HoldBreath);
	return AbilitySystemComponent->TryActivateAbilitiesByTag(HoldBreathAbilityTagContainer);
}

void AMyPlayerCharacter::StopHoldBreath()
{
	bWantsToHoldBreath = false;

	if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
	{
		if (AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_HoldingBreath))
		{
			FGameplayTagContainer HoldBreathAbilityTagContainer;
			HoldBreathAbilityTagContainer.AddTag(MyGameplayTags::Ability_Weapon_HoldBreath);
			AbilitySystemComponent->CancelAbilities(&HoldBreathAbilityTagContainer);
		}
	}
}

void AMyPlayerCharacter::NotifyHoldBreathDepleted()
{
	CurrentBreathRemaining = 0.0f;
	CurrentExhaustionPenaltyAlpha = 1.0f;
	bWantsToHoldBreath = false;
	SetBreathExhaustedTagActive(true);
}

void AMyPlayerCharacter::UpdateHoldBreathState(float InDeltaSeconds)
{
	if (InDeltaSeconds <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	if (IsAlive() == false)
	{
		StopHoldBreath();
		SetBreathExhaustedTagActive(false);
		CurrentBreathRemaining = MaxHoldBreathDuration;
		CurrentExhaustionPenaltyAlpha = 0.0f;
		return;
	}

	if (IsHoldingBreath())
	{
		if (bWantsToAim == false || CanAimCurrently() == false || IsSliding())
		{
			StopHoldBreath();
			return;
		}

		CurrentBreathRemaining = FMath::Max(0.0f, CurrentBreathRemaining - InDeltaSeconds);
		if (CurrentBreathRemaining <= KINDA_SMALL_NUMBER)
		{
			NotifyHoldBreathDepleted();
			StopHoldBreath();
		}
		return;
	}

	CurrentBreathRemaining = FMath::Min(
		MaxHoldBreathDuration,
		CurrentBreathRemaining + (InDeltaSeconds * HoldBreathRecoveryRate));

	if (CurrentExhaustionPenaltyAlpha > 0.0f)
	{
		const float SafeCalmDuration = FMath::Max(0.2f, ExhaustedBreathCalmDownDuration);
		CurrentExhaustionPenaltyAlpha = FMath::Max(0.0f, CurrentExhaustionPenaltyAlpha - (InDeltaSeconds / SafeCalmDuration));
	}

	if (bBreathExhaustedTagApplied)
	{
		const float RequiredRecoveryAmount = FMath::Min(
			MaxHoldBreathDuration,
			BreathExhaustedRecoveryDuration * HoldBreathRecoveryRate);
		if (CurrentBreathRemaining >= RequiredRecoveryAmount)
		{
			SetBreathExhaustedTagActive(false);
		}
	}
}

void AMyPlayerCharacter::SetBreathExhaustedTagActive(bool bInActive)
{
	if (bBreathExhaustedTagApplied == bInActive)
	{
		return;
	}

	if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
	{
		if (bInActive)
		{
			AbilitySystemComponent->AddLooseGameplayTag(MyGameplayTags::State_Weapon_BreathExhausted);
		}
		else
		{
			AbilitySystemComponent->RemoveLooseGameplayTag(MyGameplayTags::State_Weapon_BreathExhausted);
		}

		bBreathExhaustedTagApplied = bInActive;
	}
	else if (bInActive == false)
	{
		bBreathExhaustedTagApplied = false;
	}
}

void AMyPlayerCharacter::ToggleCrouchInput()
{
	if (IsAlive() == false)
	{
		return;
	}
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

	if (const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
	{
		if (AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_ThrowingGrenade))
		{
			bWantsToPrimaryAttack = false;
			return;
		}
	}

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
		AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Reloading) ||
		AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_ThrowingGrenade))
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

	const AMyWeapon* EquippedWeapon = EquipmentComponent ? EquipmentComponent->GetEquippedWeapon() : nullptr;
	FTransform TempAdsTransform = FTransform::Identity;
	if (IsValid(EquippedWeapon) && EquippedWeapon->TryGetFirstPersonAimTransform(TempAdsTransform))
	{
		SetAimingTagActive(true);
	}
}

void AMyPlayerCharacter::StopAimInput()
{
	bWantsToAim = false;
	StopHoldBreath();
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
	StopHoldBreath();
	StopSprinting();
	PendingRecoilKick = FVector2D::ZeroVector;
	RecoverableRecoilOffset = FVector2D::ZeroVector;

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

void AMyPlayerCharacter::ThrowGrenadeInput()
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

	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent();
	if (AbilitySystemComponent == nullptr)
	{
		return;
	}

	if (AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_ThrowingGrenade) ||
		AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Equipping) ||
		AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Reloading) ||
		AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Firing))
	{
		return;
	}

	bWantsToPrimaryAttack = false;
	StopAimInput();
	StopSprinting();
	ResetWeaponRecoilState();

	if (UAnimMontage* ActiveUnarmedMontage = ResolveUnarmedAttackMontage())
	{
		if (UAnimInstance* ThirdPersonAnim = GetMesh() ? GetMesh()->GetAnimInstance() : nullptr)
		{
			if (ThirdPersonAnim->Montage_IsPlaying(ActiveUnarmedMontage))
			{
				StopAnimMontage(ActiveUnarmedMontage);
			}
		}
		BufferedUnarmedAttackSectionName = NAME_None;
		BufferedUnarmedAttackMontageInstanceID = INDEX_NONE;
	}

	FGameplayTagContainer ThrowAbilityTagContainer;
	ThrowAbilityTagContainer.AddTag(MyGameplayTags::Ability_Weapon_ThrowGrenade);
	AbilitySystemComponent->TryActivateAbilitiesByTag(ThrowAbilityTagContainer);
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
	if (IsAlive() == false)
	{
		return;
	}

	bWantsToPrimaryAttack = false;
	bWantsToAim = false;
	StopHoldBreath();
	ResetWeaponRecoilState();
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

	if (const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
	{
		if (AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_ThrowingGrenade))
		{
			return;
		}
	}

	bWantsToPrimaryAttack = false;
	StopHoldBreath();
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
			AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Reloading) ||
			AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_ThrowingGrenade))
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

void AMyPlayerCharacter::ApplyFirstPersonBobAndCameraSway(
	float InDeltaTime,
	float InSmoothedAimAlpha,
	bool bInHasValidAdsTarget,
	const FTransform& InAdsSocketWorldTransform,
	bool bInCurrentlySliding,
	FMinimalViewInfo& InOutCameraView)
{
	if (IsAlive() == false || FirstPersonMesh == nullptr)
	{
		return;
	}

	const FTransform BaseCamTransform(InOutCameraView.Rotation, InOutCameraView.Location);
	const FTransform BaseMeshWorldTransform = FirstPersonMesh->GetComponentTransform();

	const UCharacterMovementComponent* MoveComponent = GetCharacterMovement();
	const UMyCharacterMovementComponent* MyMoveComponent = GetMyCharacterMovement();
	const bool bMovingOnGround = MoveComponent != nullptr &&
		MoveComponent->IsMovingOnGround() &&
		(bInCurrentlySliding == false);

	const FVector CurrentVelocity = GetVelocity();
	const float GroundSpeed = bMovingOnGround ? CurrentVelocity.Size2D() : 0.0f;
	const float WalkSpeed = (MoveComponent && MoveComponent->MaxWalkSpeed > 1.0f) ? MoveComponent->MaxWalkSpeed : 300.0f;
	const float SprintSpeed = (MyMoveComponent && MyMoveComponent->GetMaxSprintSpeed() > WalkSpeed)
		? MyMoveComponent->GetMaxSprintSpeed()
		: 620.0f;

	if (InDeltaTime > KINDA_SMALL_NUMBER && LastViewSwayUpdateFrame != GFrameCounter)
	{
		LastViewSwayUpdateFrame = GFrameCounter;

		const float TargetMoveAlpha = FMath::GetMappedRangeValueClamped(
			FVector2D(10.0f, WalkSpeed),
			FVector2D(0.0f, 1.0f),
			GroundSpeed);
		const float TargetSprintRatio = FMath::GetMappedRangeValueClamped(
			FVector2D(WalkSpeed, SprintSpeed),
			FVector2D(0.0f, 1.0f),
			GroundSpeed);

		CurrentMoveBobAlpha = FMath::FInterpTo(CurrentMoveBobAlpha, TargetMoveAlpha, InDeltaTime, 10.0f);
		CurrentSprintBobRatio = FMath::FInterpTo(CurrentSprintBobRatio, TargetSprintRatio, InDeltaTime, 8.0f);

		if (GroundSpeed > 10.0f && bMovingOnGround)
		{
			const float StepFrequency = FMath::Lerp(6.2f, 9.6f, TargetMoveAlpha) + (4.6f * TargetSprintRatio);
			LocomotionBobTime = FMath::Fmod(LocomotionBobTime + (InDeltaTime * StepFrequency), PI * 200.0f);
		}

		const bool bHoldingBreathNow = IsHoldingBreath();
		const float SmoothedExhaustion = FMath::InterpEaseOut(0.0f, 1.0f, CurrentExhaustionPenaltyAlpha, 1.5f);
		const float TargetBreathSwayScale = bHoldingBreathNow
			? 0.0f
			: (1.0f + (ExhaustedBreathSwayBonus * SmoothedExhaustion));
		CurrentBreathSwayScale = FMath::FInterpTo(
			CurrentBreathSwayScale,
			TargetBreathSwayScale,
			InDeltaTime,
			HoldBreathInterpSpeed);

		const float ExhaustionRateBonus = bHoldingBreathNow ? 0.0f : (0.85f * SmoothedExhaustion);
		const float BreathRateMultiplier = FMath::Lerp(1.0f, 1.35f, CurrentMoveBobAlpha) +
			(0.35f * CurrentSprintBobRatio) +
			ExhaustionRateBonus;
		BreathSwayTime += static_cast<double>(InDeltaTime * BreathRateMultiplier);

		const FRotator CurrentControlRotation = GetControlRotation();
		if (bHasPreviousSwayControlRotation == false)
		{
			PreviousSwayControlRotation = CurrentControlRotation;
			bHasPreviousSwayControlRotation = true;
		}

		const FRotator DeltaControlRotation = (CurrentControlRotation - PreviousSwayControlRotation).GetNormalized();
		PreviousSwayControlRotation = CurrentControlRotation;

		const float SafeDeltaTime = FMath::Max(InDeltaTime, 0.001f);
		const float YawAngularVelocity = FMath::Clamp(DeltaControlRotation.Yaw / SafeDeltaTime, -360.0f, 360.0f);
		const float PitchAngularVelocity = FMath::Clamp(DeltaControlRotation.Pitch / SafeDeltaTime, -360.0f, 360.0f);
		const FVector2D TargetLookSway(
			FMath::Clamp(-YawAngularVelocity / 180.0f, -1.0f, 1.0f),
			FMath::Clamp(-PitchAngularVelocity / 180.0f, -1.0f, 1.0f));
		CurrentLookSway = FMath::Vector2DInterpTo(CurrentLookSway, TargetLookSway, InDeltaTime, WeaponLookSwayInterpSpeed);

		const float RightSpeed = FVector::DotProduct(CurrentVelocity, GetActorRightVector());
		const float TargetStrafeRatio = bMovingOnGround ? FMath::Clamp(RightSpeed / WalkSpeed, -1.0f, 1.0f) : 0.0f;
		CurrentStrafeSwayRatio = FMath::FInterpTo(CurrentStrafeSwayRatio, TargetStrafeRatio, InDeltaTime, 8.0f);

		const float TargetVerticalRatio = FMath::Clamp(-CurrentVelocity.Z / 450.0f, -1.0f, 1.0f);
		CurrentVerticalSwayRatio = FMath::FInterpTo(CurrentVerticalSwayRatio, TargetVerticalRatio, InDeltaTime, 10.0f);
	}

	// 1. 호흡에 따른 미세 카메라·조준점 흔들림 (조준 시에도 유지, 추후 숨참기로 CurrentBreathSwayScale 제어)
	const float BreathPitchWave =
		(FMath::Sin(static_cast<float>(BreathSwayTime * 1.55)) * 0.72f) +
		(FMath::Sin(static_cast<float>((BreathSwayTime * 0.68) + 0.9)) * 0.28f);
	const float BreathYawWave =
		(FMath::Cos(static_cast<float>(BreathSwayTime * 0.82)) * 0.70f) +
		(FMath::Sin(static_cast<float>((BreathSwayTime * 1.93) + 1.7)) * 0.30f);
	const float BreathRollWave = FMath::Sin(static_cast<float>((BreathSwayTime * 0.82) + 0.4));

	const float StanceBreathMultiplier = (bIsCrouched && bInCurrentlySliding == false) ? CrouchBreathSwayMultiplier : 1.0f;
	const float MovementBreathMultiplier = FMath::Lerp(1.0f, MovingBreathSwayMultiplier, CurrentMoveBobAlpha);
	const float AimBreathWeight = FMath::Lerp(HipFireCameraBreathScale, 1.0f, InSmoothedAimAlpha);
	const float EffectiveBreathScale = CurrentBreathSwayScale * StanceBreathMultiplier * MovementBreathMultiplier * AimBreathWeight;

	FRotator CameraDeltaRotation = FRotator::ZeroRotator;
	CameraDeltaRotation.Pitch += BreathPitchWave * CameraBreathPitchAmplitude * EffectiveBreathScale;
	CameraDeltaRotation.Yaw += BreathYawWave * CameraBreathYawAmplitude * EffectiveBreathScale;
	CameraDeltaRotation.Roll += BreathRollWave * CameraBreathRollAmplitude * EffectiveBreathScale;

	// 이동 시 발걸음에 맞춘 미세 카메라 흔들림 (레일 카메라 느낌 해소, ADS 시 감쇠)
	const float StepHorizWave = FMath::Sin(LocomotionBobTime);
	const float StepVertWave = 0.5f * (FMath::Cos((LocomotionBobTime * 2.0f) - 0.35f) - FMath::Cos(-0.35f));
	const float StepPitchWave = FMath::Sin(LocomotionBobTime * 2.0f);

	const float CameraStepAdsAttenuation = FMath::Lerp(1.0f, 0.15f, InSmoothedAimAlpha);
	const float CamBobVertAmp = FMath::Lerp(CameraWalkBobVertical, CameraSprintBobVertical, CurrentSprintBobRatio);
	const float CamBobHorizAmp = FMath::Lerp(CameraWalkBobHorizontal, CameraSprintBobHorizontal, CurrentSprintBobRatio);
	const float CamBobPitchAmp = FMath::Lerp(CameraWalkBobPitch, CameraSprintBobPitch, CurrentSprintBobRatio);
	const float CamBobRollAmp = FMath::Lerp(CameraWalkBobRoll, CameraSprintBobRoll, CurrentSprintBobRatio);
	const float CamStepWeight = CurrentMoveBobAlpha * CameraStepAdsAttenuation;

	const FVector CameraLocalStepOffset(
		0.0f,
		StepHorizWave * CamBobHorizAmp * CamStepWeight,
		StepVertWave * CamBobVertAmp * CamStepWeight);
	CameraDeltaRotation.Pitch += StepPitchWave * CamBobPitchAmp * CamStepWeight;
	CameraDeltaRotation.Roll += StepHorizWave * CamBobRollAmp * CamStepWeight;

	const float SmoothedGrenadeThrowAlpha = (CurrentGrenadeThrowCameraAlpha > KINDA_SMALL_NUMBER)
		? FMath::InterpEaseInOut(0.0f, 1.0f, CurrentGrenadeThrowCameraAlpha, 1.5f)
		: 0.0f;

	const UAbilitySystemComponent* ThrowASC = GetAbilitySystemComponent();
	const bool bThrowingGrenadeNow = ThrowASC != nullptr &&
		ThrowASC->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_ThrowingGrenade);
	if (bThrowingGrenadeNow == false && SmoothedGrenadeThrowAlpha <= KINDA_SMALL_NUMBER)
	{
		bHasGrenadeThrowBoneBaseline = false;
		CurrentGrenadeThrowWhipAlpha = 0.0f;
	}

	FVector ThrowCameraWorldOffset = FVector::ZeroVector;
	if (SmoothedGrenadeThrowAlpha > KINDA_SMALL_NUMBER)
	{
		FVector HeadFromPelvisDelta = FVector::ZeroVector;
		FRotator AnimEyeRotDelta = FRotator::ZeroRotator;
		float TargetBoneWhipAlpha = 0.0f;

		if (const USkeletalMeshComponent* ThirdPersonMesh = GetMesh())
		{
			static const FName PelvisBoneName(TEXT("pelvis"));
			static const FName Spine03BoneName(TEXT("spine_03"));
			static const FName HeadBoneName(TEXT("head"));
			static const FName LeftHandBoneName(TEXT("hand_l"));

			if (ThirdPersonMesh->DoesSocketExist(HeadBoneName) &&
				ThirdPersonMesh->DoesSocketExist(PelvisBoneName) &&
				ThirdPersonMesh->DoesSocketExist(Spine03BoneName) &&
				ThirdPersonMesh->DoesSocketExist(LeftHandBoneName))
			{
				const FTransform MeshRelTransform = ThirdPersonMesh->GetRelativeTransform();
				const FQuat MeshRelRotation = MeshRelTransform.GetRotation();
				const FTransform PelvisComp = ThirdPersonMesh->GetSocketTransform(PelvisBoneName, RTS_Component);
				const FTransform Spine03Comp = ThirdPersonMesh->GetSocketTransform(Spine03BoneName, RTS_Component);
				const FTransform HeadComp = ThirdPersonMesh->GetSocketTransform(HeadBoneName, RTS_Component);
				const FTransform LeftHandComp = ThirdPersonMesh->GetSocketTransform(LeftHandBoneName, RTS_Component);

				const FVector CurrentHeadFromPelvisChar = MeshRelRotation.RotateVector(HeadComp.GetLocation() - PelvisComp.GetLocation());
				const FVector CurrentHandFromChestChar = MeshRelRotation.RotateVector(LeftHandComp.GetLocation() - Spine03Comp.GetLocation());
				const FTransform HeadToEyeTransform(FRotator(0.0f, 90.0f, -90.0f), FVector(-2.8f, 5.89f, 0.0f));
				const FRotator CurrentAnimEyeCharRot = (HeadToEyeTransform * HeadComp * MeshRelTransform).Rotator();

				if (bHasGrenadeThrowBoneBaseline == false)
				{
					ThrowBaselineHeadFromPelvisChar = CurrentHeadFromPelvisChar;
					ThrowBaselineAnimEyeCharRot = CurrentAnimEyeCharRot;
					ThrowLowestHandFromChestChar = CurrentHandFromChestChar;
					bHasGrenadeThrowBoneBaseline = true;
				}
				else if (bThrowingGrenadeNow)
				{
					ThrowLowestHandFromChestChar.X = FMath::Min(ThrowLowestHandFromChestChar.X, CurrentHandFromChestChar.X);
					ThrowLowestHandFromChestChar.Z = FMath::Min(ThrowLowestHandFromChestChar.Z, CurrentHandFromChestChar.Z);
				}

				HeadFromPelvisDelta = CurrentHeadFromPelvisChar - ThrowBaselineHeadFromPelvisChar;
				AnimEyeRotDelta = (CurrentAnimEyeCharRot - ThrowBaselineAnimEyeCharRot).GetNormalized();

				const float HandWhipUp = FMath::Max(0.0f, CurrentHandFromChestChar.Z - ThrowLowestHandFromChestChar.Z);
				const float HandWhipFwd = FMath::Max(0.0f, CurrentHandFromChestChar.X - ThrowLowestHandFromChestChar.X);
				const float RawBoneWhip = FMath::Clamp((HandWhipUp / 28.0f) * 0.65f + (HandWhipFwd / 40.0f) * 0.35f, 0.0f, 1.0f);

				float RecoveryEnvelope = bThrowingGrenadeNow ? 1.0f : 0.0f;
				if (bThrowingGrenadeNow)
				{
					if (const UAnimInstance* ThirdPersonAnim = ThirdPersonMesh->GetAnimInstance())
					{
						if (const UAnimMontage* ActiveThrowMontage = ResolveGrenadeTossMontage())
						{
							const float MontageLength = ActiveThrowMontage->GetPlayLength();
							if (MontageLength > KINDA_SMALL_NUMBER && ThirdPersonAnim->Montage_IsPlaying(ActiveThrowMontage))
							{
								const float NormPos = FMath::Clamp(
									ThirdPersonAnim->Montage_GetPosition(ActiveThrowMontage) / MontageLength,
									0.0f,
									1.0f);
								RecoveryEnvelope = 1.0f - FMath::SmoothStep(0.60f, 0.94f, NormPos);
							}
						}
					}
				}

				TargetBoneWhipAlpha = RawBoneWhip * RecoveryEnvelope;
			}
		}

		if (InDeltaTime > KINDA_SMALL_NUMBER)
		{
			CurrentGrenadeThrowWhipAlpha = FMath::FInterpTo(CurrentGrenadeThrowWhipAlpha, TargetBoneWhipAlpha, InDeltaTime, 16.0f);
		}

		const float WhipDrive = CurrentGrenadeThrowWhipAlpha * SmoothedGrenadeThrowAlpha;
		const float CancelHeadBackwardX = FMath::Max(0.0f, -HeadFromPelvisDelta.X) * SmoothedGrenadeThrowAlpha;
		const FVector DynamicBoneCharOffset(
			CancelHeadBackwardX + (GrenadeThrowCameraLocationOffset.X * WhipDrive),
			(HeadFromPelvisDelta.Y * (0.30f * GrenadeThrowBoneRotationScale) * SmoothedGrenadeThrowAlpha) + (GrenadeThrowCameraLocationOffset.Y * WhipDrive),
			(FMath::Min(0.0f, HeadFromPelvisDelta.Z) * (0.30f * GrenadeThrowBoneRotationScale) * (1.0f - CurrentGrenadeThrowWhipAlpha) * SmoothedGrenadeThrowAlpha) +
				(GrenadeThrowCameraLocationOffset.Z * WhipDrive));

		const FRotator ControlYawRotation(0.0f, InOutCameraView.Rotation.Yaw, 0.0f);
		ThrowCameraWorldOffset = ControlYawRotation.RotateVector(DynamicBoneCharOffset);

		CameraDeltaRotation.Pitch += (AnimEyeRotDelta.Pitch * GrenadeThrowBoneRotationScale * SmoothedGrenadeThrowAlpha) +
			(GrenadeThrowCameraPitchOffset * WhipDrive);
		CameraDeltaRotation.Yaw += AnimEyeRotDelta.Yaw * (GrenadeThrowBoneRotationScale * 0.65f) * SmoothedGrenadeThrowAlpha;
		CameraDeltaRotation.Roll += (AnimEyeRotDelta.Roll * GrenadeThrowBoneRotationScale * SmoothedGrenadeThrowAlpha) +
			(GrenadeThrowCameraRollOffset * WhipDrive);
	}

	InOutCameraView.Location += BaseCamTransform.TransformVectorNoScale(CameraLocalStepOffset) + ThrowCameraWorldOffset;
	InOutCameraView.Rotation.Pitch = FMath::ClampAngle(InOutCameraView.Rotation.Pitch + CameraDeltaRotation.Pitch, -89.0f, 89.0f);
	InOutCameraView.Rotation.Yaw = FRotator::NormalizeAxis(InOutCameraView.Rotation.Yaw + CameraDeltaRotation.Yaw);
	InOutCameraView.Rotation.Roll = FRotator::NormalizeAxis(InOutCameraView.Rotation.Roll + CameraDeltaRotation.Roll);

	// 2. 1인칭 손·총기 흔들림 (기본 상태에서 뚜렷한 8자 보행/질주 흔들림 + 시선 지연 + 스트레이프/점프 반동, ADS 시 정렬 고정)
	const float HipFireHandWeight = 1.0f - InSmoothedAimAlpha;
	FVector HandLocalOffsetLocation = FVector::ZeroVector;
	FRotator HandLocalOffsetRotation = FRotator::ZeroRotator;

	if (HipFireHandWeight > KINDA_SMALL_NUMBER)
	{
		const float IdleAlpha = (1.0f - CurrentMoveBobAlpha) * HipFireHandWeight;
		HandLocalOffsetLocation.Y += BreathYawWave * WeaponIdleBreathHorizontal * IdleAlpha;
		HandLocalOffsetLocation.Z += BreathPitchWave * WeaponIdleBreathVertical * IdleAlpha;
		HandLocalOffsetRotation.Pitch += BreathPitchWave * WeaponIdleBreathPitch * IdleAlpha;

		const float HandHorizAmp = FMath::Lerp(WeaponWalkBobHorizontal, WeaponSprintBobHorizontal, CurrentSprintBobRatio);
		const float HandVertAmp = FMath::Lerp(WeaponWalkBobVertical, WeaponSprintBobVertical, CurrentSprintBobRatio);
		const float HandFwdAmp = FMath::Lerp(WeaponWalkBobForward, WeaponSprintBobForward, CurrentSprintBobRatio);
		const float HandRollAmp = FMath::Lerp(WeaponWalkBobRoll, WeaponSprintBobRoll, CurrentSprintBobRatio);
		const float HandPitchAmp = FMath::Lerp(WeaponWalkBobPitch, WeaponSprintBobPitch, CurrentSprintBobRatio);
		const float HandYawAmp = FMath::Lerp(WeaponWalkBobYaw, WeaponSprintBobYaw, CurrentSprintBobRatio);
		const float HandLocomotionWeight = CurrentMoveBobAlpha * HipFireHandWeight;

		HandLocalOffsetLocation.X += StepPitchWave * HandFwdAmp * HandLocomotionWeight;
		HandLocalOffsetLocation.Y += StepHorizWave * HandHorizAmp * HandLocomotionWeight;
		HandLocalOffsetLocation.Z += StepVertWave * HandVertAmp * HandLocomotionWeight;

		HandLocalOffsetRotation.Roll += StepHorizWave * HandRollAmp * HandLocomotionWeight;
		HandLocalOffsetRotation.Pitch += StepPitchWave * HandPitchAmp * HandLocomotionWeight;
		HandLocalOffsetRotation.Yaw += FMath::Cos(LocomotionBobTime) * HandYawAmp * HandLocomotionWeight;

		if (CurrentSprintCameraAlpha > KINDA_SMALL_NUMBER)
		{
			const float SprintPoseWeight = FMath::InterpEaseInOut(0.0f, 1.0f, CurrentSprintCameraAlpha, 1.5f) * HipFireHandWeight;
			HandLocalOffsetLocation += FVector(-0.4f, -0.7f, -0.6f) * SprintPoseWeight;
			HandLocalOffsetRotation += FRotator(-2.0f, -3.0f, -2.5f) * SprintPoseWeight;
		}

		HandLocalOffsetLocation.Y += CurrentLookSway.X * WeaponLookSwayLocationMax * HipFireHandWeight;
		HandLocalOffsetLocation.Z += CurrentLookSway.Y * WeaponLookSwayLocationMax * HipFireHandWeight;
		HandLocalOffsetRotation.Yaw += CurrentLookSway.X * WeaponLookSwayRotationMax * HipFireHandWeight;
		HandLocalOffsetRotation.Pitch += CurrentLookSway.Y * WeaponLookSwayRotationMax * HipFireHandWeight;

		HandLocalOffsetRotation.Roll += CurrentStrafeSwayRatio * WeaponStrafeRollAngle * HipFireHandWeight;

		HandLocalOffsetLocation.Z += CurrentVerticalSwayRatio * WeaponAirVerticalOffsetMax * HipFireHandWeight;
		HandLocalOffsetRotation.Pitch += CurrentVerticalSwayRatio * WeaponAirPitchAngleMax * HipFireHandWeight;

		HandLocalOffsetRotation.Pitch += CurrentWeaponRecoilPitch * HipFireHandWeight;
		HandLocalOffsetRotation.Roll += CurrentWeaponRecoilRoll * HipFireHandWeight;

		if (SmoothedGrenadeThrowAlpha > KINDA_SMALL_NUMBER)
		{
			const float HandThrowDrive = CurrentGrenadeThrowWhipAlpha * SmoothedGrenadeThrowAlpha * HipFireHandWeight;
			HandLocalOffsetLocation += GrenadeThrowMeshOffsetLocation * HandThrowDrive;
			HandLocalOffsetRotation += GrenadeThrowMeshOffsetRotation * HandThrowDrive;
		}
	}

	if (CurrentWeaponRecoilKickback > KINDA_SMALL_NUMBER)
	{
		HandLocalOffsetLocation.X -= CurrentWeaponRecoilKickback;
	}

	const FTransform FinalCamTransform(InOutCameraView.Rotation, InOutCameraView.Location);
	const FTransform HandOffsetTransform(HandLocalOffsetRotation, HandLocalOffsetLocation);
	const FTransform HipMeshInCamSpace = BaseMeshWorldTransform.GetRelativeTransform(BaseCamTransform);
	FTransform BlendedMeshInCamSpace = HipMeshInCamSpace;
	if (bInHasValidAdsTarget && InSmoothedAimAlpha > KINDA_SMALL_NUMBER)
	{
		const FTransform AdsMeshInCamSpace = BaseMeshWorldTransform.GetRelativeTransform(InAdsSocketWorldTransform);
		if (InSmoothedAimAlpha >= (1.0f - KINDA_SMALL_NUMBER))
		{
			BlendedMeshInCamSpace = AdsMeshInCamSpace;
		}
		else
		{
			BlendedMeshInCamSpace.SetLocation(
				FMath::Lerp(HipMeshInCamSpace.GetLocation(), AdsMeshInCamSpace.GetLocation(), InSmoothedAimAlpha));
			BlendedMeshInCamSpace.SetRotation(
				FQuat::Slerp(HipMeshInCamSpace.GetRotation(), AdsMeshInCamSpace.GetRotation(), InSmoothedAimAlpha));
			BlendedMeshInCamSpace.SetScale3D(HipMeshInCamSpace.GetScale3D());
		}
	}

	const FTransform FinalMeshWorldTransform = BlendedMeshInCamSpace * HandOffsetTransform * FinalCamTransform;

	FirstPersonMesh->SetWorldLocationAndRotation(
		FinalMeshWorldTransform.GetLocation(),
		FinalMeshWorldTransform.GetRotation());
}

void AMyPlayerCharacter::ResetViewBobAndSwayState()
{
	BreathSwayTime = 0.0;
	LocomotionBobTime = 0.0f;
	CurrentMoveBobAlpha = 0.0f;
	CurrentSprintBobRatio = 0.0f;
	CurrentBreathSwayScale = 1.0f;
	CurrentBreathRemaining = MaxHoldBreathDuration;
	CurrentExhaustionPenaltyAlpha = 0.0f;
	CurrentHoldBreathFocusAlpha = 0.0f;
	CurrentGrenadeThrowCameraAlpha = 0.0f;
	CurrentGrenadeThrowWhipAlpha = 0.0f;
	bHasGrenadeThrowBoneBaseline = false;
	CurrentLookSway = FVector2D::ZeroVector;
	CurrentStrafeSwayRatio = 0.0f;
	CurrentVerticalSwayRatio = 0.0f;
	PreviousSwayControlRotation = FRotator::ZeroRotator;
	bHasPreviousSwayControlRotation = false;
	LastViewSwayUpdateFrame = 0;
}

void AMyPlayerCharacter::ApplyWeaponFireRecoil(const AMyWeapon* InWeapon)
{
	if (IsLocallyControlled() == false || IsAlive() == false || IsValid(InWeapon) == false)
	{
		return;
	}

	static const FMyWeaponRecoilTableRowData DefaultRecoilData;
	const FMyWeaponRecoilTableRowData* ResolvedRecoil = InWeapon->ResolveWeaponRecoilData(GetAbilitySystemComponent());
	const FMyWeaponRecoilTableRowData& RecoilData = ResolvedRecoil ? *ResolvedRecoil : DefaultRecoilData;

	const float MinVert = FMath::Min(RecoilData.VerticalRecoilMin, RecoilData.VerticalRecoilMax);
	const float MaxVert = FMath::Max(RecoilData.VerticalRecoilMin, RecoilData.VerticalRecoilMax);
	const float MinHoriz = FMath::Min(RecoilData.HorizontalRecoilMin, RecoilData.HorizontalRecoilMax);
	const float MaxHoriz = FMath::Max(RecoilData.HorizontalRecoilMin, RecoilData.HorizontalRecoilMax);

	const float VerticalKick = FMath::FRandRange(MinVert, MaxVert);
	const float HorizontalKick = FMath::FRandRange(MinHoriz, MaxHoriz);
	const FVector2D RecoilImpulse(HorizontalKick, VerticalKick);

	PendingRecoilKick += RecoilImpulse;
	RecoverableRecoilOffset += RecoilImpulse * FMath::Clamp(RecoilData.RecoveryRatio, 0.0f, 1.0f);

	CurrentWeaponRecoilKickback = FMath::Min(5.0f, CurrentWeaponRecoilKickback + RecoilData.WeaponKickbackDistance);
	CurrentWeaponRecoilPitch = FMath::Min(6.0f, CurrentWeaponRecoilPitch + RecoilData.WeaponKickPitch);
	CurrentWeaponRecoilRoll = FMath::Clamp(CurrentWeaponRecoilRoll + (HorizontalKick * 1.25f), -4.0f, 4.0f);

	ActiveRecoilRecoveryDelay = FMath::Max(0.02f, RecoilData.RecoveryDelay);
	ActiveRecoilKickInterpSpeed = FMath::Max(1.0f, RecoilData.KickInterpSpeed);
	ActiveRecoilRecoveryInterpSpeed = FMath::Max(1.0f, RecoilData.RecoveryInterpSpeed);
	TimeSinceLastRecoilShot = 0.0f;
}

void AMyPlayerCharacter::UpdateWeaponRecoil(float InDeltaSeconds)
{
	if (InDeltaSeconds <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	TimeSinceLastRecoilShot += InDeltaSeconds;

	if (PendingRecoilKick.IsNearlyZero(0.001f) == false)
	{
		const FVector2D RemainingKick = FMath::Vector2DInterpTo(
			PendingRecoilKick,
			FVector2D::ZeroVector,
			InDeltaSeconds,
			ActiveRecoilKickInterpSpeed);
		const FVector2D StepKick = PendingRecoilKick - RemainingKick;
		PendingRecoilKick = RemainingKick;

		ApplyRecoilControlRotationDelta(StepKick.Y, StepKick.X);
	}
	else
	{
		PendingRecoilKick = FVector2D::ZeroVector;

		if (TimeSinceLastRecoilShot >= ActiveRecoilRecoveryDelay &&
			RecoverableRecoilOffset.IsNearlyZero(0.001f) == false)
		{
			const FVector2D RemainingRecover = FMath::Vector2DInterpTo(
				RecoverableRecoilOffset,
				FVector2D::ZeroVector,
				InDeltaSeconds,
				ActiveRecoilRecoveryInterpSpeed);
			const FVector2D StepRecover = RecoverableRecoilOffset - RemainingRecover;
			RecoverableRecoilOffset = RemainingRecover;

			ApplyRecoilControlRotationDelta(-StepRecover.Y, -StepRecover.X);
		}
		else if (RecoverableRecoilOffset.IsNearlyZero(0.001f))
		{
			RecoverableRecoilOffset = FVector2D::ZeroVector;
		}
	}

	CurrentWeaponRecoilKickback = FMath::FInterpTo(CurrentWeaponRecoilKickback, 0.0f, InDeltaSeconds, 16.0f);
	CurrentWeaponRecoilPitch = FMath::FInterpTo(CurrentWeaponRecoilPitch, 0.0f, InDeltaSeconds, 16.0f);
	CurrentWeaponRecoilRoll = FMath::FInterpTo(CurrentWeaponRecoilRoll, 0.0f, InDeltaSeconds, 16.0f);
}

void AMyPlayerCharacter::ApplyRecoilControlRotationDelta(float InPitchDelta, float InYawDelta)
{
	if (FMath::IsNearlyZero(InPitchDelta, KINDA_SMALL_NUMBER) &&
		FMath::IsNearlyZero(InYawDelta, KINDA_SMALL_NUMBER))
	{
		return;
	}

	APlayerController* PlayerController = GetController<APlayerController>();
	if (PlayerController == nullptr)
	{
		return;
	}

	const FRotator OldRotation = PlayerController->GetControlRotation();
	FRotator NewRotation = OldRotation;
	NewRotation.Pitch = FRotator::NormalizeAxis(NewRotation.Pitch + InPitchDelta);
	NewRotation.Yaw = FRotator::NormalizeAxis(NewRotation.Yaw + InYawDelta);

	if (const APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager)
	{
		NewRotation.Pitch = FMath::ClampAngle(NewRotation.Pitch, CameraManager->ViewPitchMin, CameraManager->ViewPitchMax);
	}
	else
	{
		NewRotation.Pitch = FMath::ClampAngle(NewRotation.Pitch, -89.0f, 89.0f);
	}

	PlayerController->SetControlRotation(NewRotation);

	if (bHasPreviousSwayControlRotation)
	{
		const FRotator AppliedDelta = (NewRotation - OldRotation).GetNormalized();
		PreviousSwayControlRotation.Pitch = FRotator::NormalizeAxis(PreviousSwayControlRotation.Pitch + AppliedDelta.Pitch);
		PreviousSwayControlRotation.Yaw = FRotator::NormalizeAxis(PreviousSwayControlRotation.Yaw + AppliedDelta.Yaw);
	}
}

void AMyPlayerCharacter::ResetWeaponRecoilState()
{
	PendingRecoilKick = FVector2D::ZeroVector;
	RecoverableRecoilOffset = FVector2D::ZeroVector;
	CurrentWeaponRecoilKickback = 0.0f;
	CurrentWeaponRecoilPitch = 0.0f;
	CurrentWeaponRecoilRoll = 0.0f;
	TimeSinceLastRecoilShot = 99.0f;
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

void AMyPlayerCharacter::OnHealthAttributeSetOutOfHealth(AActor* InInstigator, AActor* InCauser, float InDamageMagnitude)
{
	if (HasAuthority() == false || bIsDead)
	{
		return;
	}

	bIsDead = true;

	if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
	{
		AbilitySystemComponent->CancelAllAbilities();
		AbilitySystemComponent->AddLooseGameplayTag(MyGameplayTags::State_Character_Dead);
	}

	if (EquipmentComponent)
	{
		EquipmentComponent->SyncEquippedStateToInventory();
	}

	if (AMyPlayerState* MyPlayerState = GetPlayerState<AMyPlayerState>())
	{
		MyPlayerState->SaveLoadoutFromCharacter(this);
	}

	FVector HitOrigin = GetActorLocation() + GetActorForwardVector() * 100.0f;
	if (IsValid(InCauser))
	{
		HitOrigin = InCauser->GetActorLocation();
	}
	else if (IsValid(InInstigator))
	{
		HitOrigin = InInstigator->GetActorLocation();
	}

	FVector IncomingHitDir = (GetActorLocation() - HitOrigin).GetSafeNormal2D();
	if (IncomingHitDir.IsNearlyZero())
	{
		IncomingHitDir = -GetActorForwardVector();
	}

	const FVector HitSourceFromActorDir = -IncomingHitDir;
	const EMyPlayerDeathMotion ChosenMotion = SelectDeathMotionFromHitDirection(HitSourceFromActorDir);
	bServerRespawnRequested = false;
	MulticastOnPlayerDeath(ChosenMotion, IncomingHitDir);
}

void AMyPlayerCharacter::PrepareCorpseBeforeRespawn(float InCorpseLifeSpan)
{
	if (HasAuthority() == false)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DeathRagdollTimerHandle);
		World->GetTimerManager().ClearTimer(DeathSettleCheckTimerHandle);
	}

	if (EquipmentComponent)
	{
		EquipmentComponent->ReleaseEquippedWeaponForDeathCleanup();
	}

	UninitializeAbilitySystem();

	if (InCorpseLifeSpan > 0.0f)
	{
		SetLifeSpan(InCorpseLifeSpan);
	}
}

EMyPlayerDeathMotion AMyPlayerCharacter::SelectDeathMotionFromHitDirection(const FVector& InHitSourceDirection) const
{
	const FVector SafeDir = InHitSourceDirection.GetSafeNormal2D();
	if (SafeDir.IsNearlyZero())
	{
		return EMyPlayerDeathMotion::Front0;
	}

	const float ForwardDot = FVector::DotProduct(GetActorForwardVector(), SafeDir);
	const float RightDot = FVector::DotProduct(GetActorRightVector(), SafeDir);

	if (ForwardDot >= 0.45f)
	{
		const int32 VariantIndex = FMath::RandRange(0, 2);
		if (VariantIndex == 1)
		{
			return EMyPlayerDeathMotion::Front1;
		}
		if (VariantIndex == 2)
		{
			return EMyPlayerDeathMotion::Front2;
		}
		return EMyPlayerDeathMotion::Front0;
	}

	if (ForwardDot <= -0.45f)
	{
		return EMyPlayerDeathMotion::Back;
	}

	return (RightDot < 0.0f) ? EMyPlayerDeathMotion::Left : EMyPlayerDeathMotion::Right;
}

UAnimSequence* AMyPlayerCharacter::ResolveDeathAnimSequence(EMyPlayerDeathMotion InDeathMotion) const
{
	switch (InDeathMotion)
	{
	case EMyPlayerDeathMotion::Front0:
		return DeathFrontAnimArray.IsValidIndex(0) ? DeathFrontAnimArray[0].Get() : nullptr;
	case EMyPlayerDeathMotion::Front1:
		return DeathFrontAnimArray.IsValidIndex(1)
			? DeathFrontAnimArray[1].Get()
			: (DeathFrontAnimArray.IsValidIndex(0) ? DeathFrontAnimArray[0].Get() : nullptr);
	case EMyPlayerDeathMotion::Front2:
		return DeathFrontAnimArray.IsValidIndex(2)
			? DeathFrontAnimArray[2].Get()
			: (DeathFrontAnimArray.IsValidIndex(0) ? DeathFrontAnimArray[0].Get() : nullptr);
	case EMyPlayerDeathMotion::Back:
		return DeathBackAnim ? DeathBackAnim.Get() : (DeathFrontAnimArray.IsValidIndex(0) ? DeathFrontAnimArray[0].Get() : nullptr);
	case EMyPlayerDeathMotion::Left:
		return DeathLeftAnim ? DeathLeftAnim.Get() : (DeathFrontAnimArray.IsValidIndex(0) ? DeathFrontAnimArray[0].Get() : nullptr);
	case EMyPlayerDeathMotion::Right:
		return DeathRightAnim ? DeathRightAnim.Get() : (DeathFrontAnimArray.IsValidIndex(0) ? DeathFrontAnimArray[0].Get() : nullptr);
	default:
		return DeathFrontAnimArray.IsValidIndex(0) ? DeathFrontAnimArray[0].Get() : nullptr;
	}
}

void AMyPlayerCharacter::MulticastOnPlayerDeath_Implementation(EMyPlayerDeathMotion InDeathMotion, FVector InHitDirection)
{
	if (bLocalDeathPresentationStarted)
	{
		return;
	}

	bIsDead = true;
	bLocalDeathPresentationStarted = true;
	bDeathRagdollActive = false;
	bDeathRagdollSettled = false;
	bHasDeathCameraHeadBaseline = false;
	DeathCameraElapsedSeconds = 0.0f;
	ServerRagdollElapsedSeconds = 0.0f;
	ServerRagdollStillAccumulatedSeconds = 0.0f;
	LastDeathHitDirection = InHitDirection.GetSafeNormal();

	bWantsToPrimaryAttack = false;
	bWantsToAim = false;
	bWantsToHoldBreath = false;
	StopJumping();
	StopHoldBreath();
	StopSprinting();
	SetAimingTagActive(false);
	SetBreathExhaustedTagActive(false);
	ResetWeaponRecoilState();

	if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
	{
		AbilitySystemComponent->CancelAllAbilities();
		AbilitySystemComponent->AddLooseGameplayTag(MyGameplayTags::State_Character_Dead);
	}

	if (IsLocallyControlled())
	{
		DeathCameraStartLocation = GetPawnViewLocation();
		DeathCameraStartQuat = GetControlRotation().Quaternion();
		CurrentDeathCameraFOV = CameraComponent ? CameraComponent->FieldOfView : 90.0f;

		if (AMyPlayerController* MyPlayerController = GetController<AMyPlayerController>())
		{
			if (MyPlayerController->PlayerCameraManager)
			{
				DeathCameraStartLocation = MyPlayerController->PlayerCameraManager->GetCameraLocation();
				DeathCameraStartQuat = MyPlayerController->PlayerCameraManager->GetCameraRotation().Quaternion();
				CurrentDeathCameraFOV = MyPlayerController->PlayerCameraManager->GetFOVAngle();
			}

			MyPlayerController->CloseInventory();
			MyPlayerController->FlushPressedKeys();
			DisableInput(MyPlayerController);
			MyPlayerController->SetIgnoreMoveInput(true);
			MyPlayerController->SetIgnoreLookInput(true);
		}

		CurrentDeathCameraLocation = DeathCameraStartLocation;
		CurrentDeathCameraQuat = DeathCameraStartQuat;
	}

	if (UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
	{
		CapsuleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->DisableMovement();
	}

	if (FirstPersonMesh)
	{
		FirstPersonMesh->SetVisibility(false, true);
		FirstPersonMesh->SetHiddenInGame(true);
		FirstPersonMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::OnlyTickPoseWhenRendered;
		FirstPersonMesh->SetComponentTickEnabled(false);
	}

	if (AMyWeapon* EquippedWeapon = EquipmentComponent ? EquipmentComponent->GetEquippedWeapon() : nullptr)
	{
		EquippedWeapon->SetAimVisualAlpha(0.0f);
		if (USkeletalMeshComponent* WeaponFPMesh = EquippedWeapon->GetFirstPersonMeshComponent())
		{
			WeaponFPMesh->SetVisibility(false, true);
			WeaponFPMesh->SetHiddenInGame(true);
		}
	}

	USkeletalMeshComponent* ThirdPersonMesh = GetMesh();
	if (ThirdPersonMesh && CameraComponent && IsLocallyControlled())
	{
		CameraComponent->bUsePawnControlRotation = false;
		CameraComponent->AttachToComponent(
			ThirdPersonMesh,
			FAttachmentTransformRules::SnapToTargetNotIncludingScale,
			FName(TEXT("head")));
		CameraComponent->SetRelativeLocationAndRotation(
			FVector(-2.8f, 5.89f, 0.0f),
			FRotator(0.0f, 90.0f, -90.0f));
	}

	if (ThirdPersonMesh)
	{
		ThirdPersonMesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
		ThirdPersonMesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		ThirdPersonMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		ThirdPersonMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

		if (UAnimSequence* DeathSequence = ResolveDeathAnimSequence(InDeathMotion))
		{
			ThirdPersonMesh->PlayAnimation(DeathSequence, false);
			ThirdPersonMesh->TickAnimation(0.0f, false);
			ThirdPersonMesh->RefreshBoneTransforms();

			if (ThirdPersonMesh->DoesSocketExist(FName(TEXT("head"))))
			{
				const FTransform HeadToEyeTransform(FRotator(0.0f, 90.0f, -90.0f), FVector(-2.8f, 5.89f, 0.0f));
				const FTransform InitialHeadEyeWorld = HeadToEyeTransform * ThirdPersonMesh->GetSocketTransform(FName(TEXT("head")), RTS_World);
				DeathInitialHeadEyeWorldQuat = InitialHeadEyeWorld.GetRotation();
				bHasDeathCameraHeadBaseline = true;
			}

			const float BlendDelay = FMath::Max(0.15f, DeathSequence->GetPlayLength() * DeathRagdollBlendRatio);
			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().SetTimer(
					DeathRagdollTimerHandle,
					this,
					&ThisClass::OnDeathRagdollTimerElapsed,
					BlendDelay,
					false);
			}
			return;
		}
	}

	OnDeathRagdollTimerElapsed();
}

void AMyPlayerCharacter::OnDeathRagdollTimerElapsed()
{
	if (bDeathRagdollActive)
	{
		return;
	}

	bDeathRagdollActive = true;

	if (USkeletalMeshComponent* ThirdPersonMesh = GetMesh())
	{
		ThirdPersonMesh->SetCollisionProfileName(TEXT("Ragdoll"));
		ThirdPersonMesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		ThirdPersonMesh->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		ThirdPersonMesh->SetAllBodiesSimulatePhysics(true);
		ThirdPersonMesh->SetSimulatePhysics(true);
		ThirdPersonMesh->WakeAllRigidBodies();

		if (LastDeathHitDirection.IsNearlyZero() == false && DeathRagdollImpulseStrength > KINDA_SMALL_NUMBER)
		{
			ThirdPersonMesh->AddImpulse(
				LastDeathHitDirection * DeathRagdollImpulseStrength,
				FName(TEXT("spine_02")),
				true);
		}
	}

	if (HasAuthority())
	{
		ServerRagdollElapsedSeconds = 0.0f;
		ServerRagdollStillAccumulatedSeconds = 0.0f;
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().SetTimer(
				DeathSettleCheckTimerHandle,
				this,
				&ThisClass::OnServerDeathSettleCheckTimerTick,
				0.05f,
				true);
		}
		else
		{
			FinalizeServerDeathSettledAndRequestRespawn();
		}
	}
}

void AMyPlayerCharacter::OnServerDeathSettleCheckTimerTick()
{
	if (HasAuthority() == false || bServerRespawnRequested)
	{
		if (UWorld* World = GetWorld())
		{
			World->GetTimerManager().ClearTimer(DeathSettleCheckTimerHandle);
		}
		return;
	}

	constexpr float CheckInterval = 0.05f;
	ServerRagdollElapsedSeconds += CheckInterval;

	if (ServerRagdollElapsedSeconds >= MaxRagdollSettleWaitSeconds)
	{
		FinalizeServerDeathSettledAndRequestRespawn();
		return;
	}

	if (ServerRagdollElapsedSeconds < MinRagdollSettleCheckDelay)
	{
		return;
	}

	const USkeletalMeshComponent* ThirdPersonMesh = GetMesh();
	if (ThirdPersonMesh == nullptr)
	{
		FinalizeServerDeathSettledAndRequestRespawn();
		return;
	}

	static const FName PelvisBoneName(TEXT("pelvis"));
	static const FName HeadBoneName(TEXT("head"));

	const FVector PelvisLinVel = ThirdPersonMesh->GetPhysicsLinearVelocity(PelvisBoneName);
	const FVector HeadLinVel = ThirdPersonMesh->GetPhysicsLinearVelocity(HeadBoneName);
	const FVector HeadAngVelDeg = ThirdPersonMesh->GetPhysicsAngularVelocityInDegrees(HeadBoneName);

	const float LinearThresholdSq = FMath::Square(RagdollSettleLinearSpeedThreshold);
	const float AngularThresholdSq = FMath::Square(RagdollSettleAngularSpeedThresholdDeg);

	const bool bIsNearlyStill =
		(PelvisLinVel.SizeSquared() <= LinearThresholdSq) &&
		(HeadLinVel.SizeSquared() <= LinearThresholdSq) &&
		(HeadAngVelDeg.SizeSquared() <= AngularThresholdSq);

	if (bIsNearlyStill)
	{
		ServerRagdollStillAccumulatedSeconds += CheckInterval;
		if (ServerRagdollStillAccumulatedSeconds >= RagdollSettleHoldDuration)
		{
			FinalizeServerDeathSettledAndRequestRespawn();
		}
	}
	else
	{
		ServerRagdollStillAccumulatedSeconds = 0.0f;
	}
}

void AMyPlayerCharacter::FinalizeServerDeathSettledAndRequestRespawn()
{
	if (HasAuthority() == false || bServerRespawnRequested)
	{
		return;
	}

	bServerRespawnRequested = true;
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(DeathSettleCheckTimerHandle);
	}

	MulticastOnPlayerDeathSettled();

	if (UWorld* World = GetWorld())
	{
		if (IMyRespawnGameModeInterface* RespawnGameMode = Cast<IMyRespawnGameModeInterface>(World->GetAuthGameMode()))
		{
			RespawnGameMode->RequestPlayerRespawnAfterDeath(GetController(), this);
		}
	}
}

void AMyPlayerCharacter::MulticastOnPlayerDeathSettled_Implementation()
{
	bDeathRagdollSettled = true;

	if (USkeletalMeshComponent* ThirdPersonMesh = GetMesh())
	{
		ThirdPersonMesh->PutAllRigidBodiesToSleep();
		ThirdPersonMesh->SetSimulatePhysics(false);
	}
}

void AMyPlayerCharacter::UpdateDeathFirstPersonCamera(float InDeltaTime, FMinimalViewInfo& InOutCameraView)
{
	const float SafeDeltaTime = FMath::Max(InDeltaTime, 0.0f);
	DeathCameraElapsedSeconds += SafeDeltaTime;

	if (bDeathRagdollSettled)
	{
		CurrentDeathCameraFOV = FMath::FInterpTo(CurrentDeathCameraFOV, 90.0f, SafeDeltaTime, 10.0f);
		InOutCameraView.Location = CurrentDeathCameraLocation;
		InOutCameraView.Rotation = CurrentDeathCameraQuat.Rotator();
		InOutCameraView.FOV = CurrentDeathCameraFOV;
		InOutCameraView.bUseFirstPersonParameters = false;
		return;
	}

	FVector DesiredLocation = CurrentDeathCameraLocation;
	FQuat DesiredQuat = CurrentDeathCameraQuat;

	if (const USkeletalMeshComponent* ThirdPersonMesh = GetMesh())
	{
		static const FName HeadBoneName(TEXT("head"));
		if (ThirdPersonMesh->DoesSocketExist(HeadBoneName))
		{
			const FTransform HeadToEyeTransform(FRotator(0.0f, 90.0f, -90.0f), FVector(-2.8f, 5.89f, 0.0f));
			const FTransform CurrentHeadEyeWorld = HeadToEyeTransform * ThirdPersonMesh->GetSocketTransform(HeadBoneName, RTS_World);

			if (bHasDeathCameraHeadBaseline == false)
			{
				DeathInitialHeadEyeWorldQuat = CurrentHeadEyeWorld.GetRotation();
				bHasDeathCameraHeadBaseline = true;
			}

			DesiredLocation = CurrentHeadEyeWorld.GetLocation();

			const FQuat HeadDeltaQuat = CurrentHeadEyeWorld.GetRotation() * DeathInitialHeadEyeWorldQuat.Inverse();
			DesiredQuat = (HeadDeltaQuat * DeathCameraStartQuat).GetNormalized();

			if (bDeathRagdollActive)
			{
				FRotator ClampedRot = DesiredQuat.Rotator();
				ClampedRot.Pitch = FMath::Clamp(FRotator::NormalizeAxis(ClampedRot.Pitch), -80.0f, 80.0f);
				ClampedRot.Roll = FMath::Clamp(FRotator::NormalizeAxis(ClampedRot.Roll), -75.0f, 75.0f);
				DesiredQuat = ClampedRot.Quaternion();
			}
		}
	}

	if (const UWorld* World = GetWorld())
	{
		FCollisionQueryParams FloorTraceParams(SCENE_QUERY_STAT(PlayerDeathCameraFloorTrace), false, this);
		if (const AMyWeapon* EquippedWeapon = EquipmentComponent ? EquipmentComponent->GetEquippedWeapon() : nullptr)
		{
			FloorTraceParams.AddIgnoredActor(EquippedWeapon);
		}

		FHitResult FloorHit;
		const FVector TraceStart = DesiredLocation + FVector(0.0f, 0.0f, 55.0f);
		const FVector TraceEnd = DesiredLocation - FVector(0.0f, 0.0f, 95.0f);
		if (World->LineTraceSingleByChannel(FloorHit, TraceStart, TraceEnd, ECC_Visibility, FloorTraceParams))
		{
			DesiredLocation.Z = FMath::Max(DesiredLocation.Z, FloorHit.ImpactPoint.Z + DeathCameraMinGroundClearance);
		}
	}

	const float StartBlendAlpha = FMath::InterpEaseInOut(
		0.0f,
		1.0f,
		FMath::Clamp(DeathCameraElapsedSeconds / 0.16f, 0.0f, 1.0f),
		1.5f);
	const FVector BlendedTargetLocation = FMath::Lerp(DeathCameraStartLocation, DesiredLocation, StartBlendAlpha);

	if (SafeDeltaTime > KINDA_SMALL_NUMBER)
	{
		const float LocationInterpSpeed = bDeathRagdollActive ? 14.0f : 28.0f;
		const float RotationInterpSpeed = bDeathRagdollActive ? 7.0f : 16.0f;
		CurrentDeathCameraLocation = FMath::VInterpTo(CurrentDeathCameraLocation, BlendedTargetLocation, SafeDeltaTime, LocationInterpSpeed);
		CurrentDeathCameraQuat = FMath::QInterpTo(CurrentDeathCameraQuat, DesiredQuat, SafeDeltaTime, RotationInterpSpeed);
		CurrentDeathCameraFOV = FMath::FInterpTo(CurrentDeathCameraFOV, 90.0f, SafeDeltaTime, 10.0f);
	}
	else
	{
		CurrentDeathCameraLocation = BlendedTargetLocation;
		CurrentDeathCameraQuat = DesiredQuat;
	}

	InOutCameraView.Location = CurrentDeathCameraLocation;
	InOutCameraView.Rotation = CurrentDeathCameraQuat.Rotator();
	InOutCameraView.FOV = CurrentDeathCameraFOV;
	InOutCameraView.bUseFirstPersonParameters = false;
}
