#include "MyPlayerCharacter.h"

#include "Abilities/GameplayAbilityTypes.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputActionValue.h"
#include "InputMappingContext.h"
#include "Math/RotationMatrix.h"
#include "UObject/UnrealType.h"

#include "Ability/MyEquipAbility.h"
#include "Common/MyGameplayTags.h"
#include "Component/MyEquipmentComponent.h"
#include "Item/MyFieldItem.h"
#include "Player/MyPlayerState.h"

AMyPlayerCharacter::AMyPlayerCharacter()
{
	CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
	CameraComponent->SetupAttachment(GetMesh(), FName(TEXT("head")));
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

	EquipmentComponent = CreateDefaultSubobject<UMyEquipmentComponent>(TEXT("EquipmentComponent"));
}

void AMyPlayerCharacter::BeginPlay()
{
	Super::BeginPlay();

	EquipmentComponent->OnEquippedWeaponChanged.AddUObject(this, &ThisClass::RefreshEquipmentAnimation);
	GetMesh()->OnAnimInitialized.AddDynamic(this, &ThisClass::RefreshEquipmentAnimation);
	RefreshEquipmentAnimation();
}

void AMyPlayerCharacter::RefreshEquipmentAnimation()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (AnimInstance == nullptr)
	{
		return;
	}

	static const FName UseEquippedLocomotionPropertyName(TEXT("UseEquippedLocomotion"));
	if (const FBoolProperty* UseEquippedLocomotionProperty = FindFProperty<FBoolProperty>(
			AnimInstance->GetClass(), UseEquippedLocomotionPropertyName))
	{
		UseEquippedLocomotionProperty->SetPropertyValue_InContainer(AnimInstance, EquipmentComponent->GetEquippedWeapon() != nullptr);
	}
}

void AMyPlayerCharacter::RequestEquipItem(AMyFieldItem* InFieldItem)
{
	UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent();
	if (HasAuthority() == false ||
		IsValid(InFieldItem) == false ||
		AbilitySystemComponent == nullptr ||
		AbilitySystemComponent->GetAvatarActor() != this)
	{
		return;
	}

	FGameplayEventData EventData;
	EventData.EventTag = MyGameplayTags::Event_Equipment_Equip;
	EventData.Instigator = this;
	EventData.Target = this;
	EventData.TargetData = UAbilitySystemBlueprintLibrary::AbilityTargetDataFromActor(InFieldItem);
	AbilitySystemComponent->HandleGameplayEvent(EventData.EventTag, &EventData);
}

void AMyPlayerCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);
	
	InitializeAbilitySystem();
}

void AMyPlayerCharacter::UnPossessed()
{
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
	
	if (APlayerController* PlayerController = GetController<APlayerController>())
	{	
		if (UEnhancedInputLocalPlayerSubsystem* InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer()))
		{
			InputSubsystem->AddMappingContext(DefaultMappingContext, 0);
			InputSubsystem->AddMappingContext(MouseLookMappingContext, 0);
		}
	}
	
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMyPlayerCharacter::MoveInput);
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMyPlayerCharacter::LookInput);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AMyPlayerCharacter::LookInput);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Canceled, this, &ACharacter::StopJumping);
		EnhancedInputComponent->BindAction(PrimaryAttackAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::StartOrQueueUnarmedAttack);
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

		if (HasAuthority() && AbilitySystemComponent->FindAbilitySpecFromClass(UMyEquipAbility::StaticClass()) == nullptr)
		{
			AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UMyEquipAbility::StaticClass(), 1));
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

void AMyPlayerCharacter::StartOrQueueUnarmedAttack()
{
	UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
	if (UnarmedAttackMontage == nullptr || AnimInstance == nullptr)
	{
		return;
	}

	const FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(UnarmedAttackMontage);
	if (MontageInstance == nullptr)
	{
		BufferedUnarmedAttackSectionName = NAME_None;
		BufferedUnarmedAttackMontageInstanceID = INDEX_NONE;
		
		const FName& FirstUnarmedAttackSectionName(TEXT("Attack_01"));
		if (UnarmedAttackMontage->IsValidSectionName(FirstUnarmedAttackSectionName))
		{
			PlayAnimMontage(UnarmedAttackMontage, 1.0f, FirstUnarmedAttackSectionName);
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
	if (UnarmedAttackMontage == nullptr ||
		InAnimation != UnarmedAttackMontage ||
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

	const FAnimMontageInstance* MontageInstance = AnimInstance->GetActiveInstanceForMontage(UnarmedAttackMontage);
	if (MontageInstance == nullptr || 
		MontageInstance->GetInstanceID() != InMontageInstanceID || 
		MontageInstance->GetCurrentSection() != BufferedUnarmedAttackSectionName)
	{
		return;
	}

	const FName NextSectionName = GetNextUnarmedAttackSectionName(BufferedUnarmedAttackSectionName);
	BufferedUnarmedAttackSectionName = NAME_None;
	BufferedUnarmedAttackMontageInstanceID = INDEX_NONE;

	if (UnarmedAttackMontage->IsValidSectionName(NextSectionName))
	{
		AnimInstance->Montage_JumpToSection(NextSectionName, UnarmedAttackMontage);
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
