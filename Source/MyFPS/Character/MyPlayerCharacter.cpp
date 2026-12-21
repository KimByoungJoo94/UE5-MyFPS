#include "MyPlayerCharacter.h"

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
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Math/RotationMatrix.h"
#include "Math/UnrealMathUtility.h"
#include "UObject/ConstructorHelpers.h"
#include "UObject/UnrealType.h"

#include "Ability/MyEquipAbility.h"
#include "Ability/MyInteractAbility.h"
#include "Common/MyGameplayTags.h"
#include "Component/MyEquipmentComponent.h"
#include "Component/MyInventoryComponent.h"
#include "Item/MyFieldItem.h"
#include "Player/MyPlayerController.h"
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

	InventoryComponent = CreateDefaultSubobject<UMyInventoryComponent>(TEXT("InventoryComponent"));
	EquipmentComponent = CreateDefaultSubobject<UMyEquipmentComponent>(TEXT("EquipmentComponent"));

	static const ConstructorHelpers::FObjectFinder<UInputMappingContext> DefaultMappingContextAsset(TEXT("/Game/Input/IMC_Default.IMC_Default"));
	if (DefaultMappingContextAsset.Succeeded())
	{
		InputConfig.DefaultMappingContext = DefaultMappingContextAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UInputMappingContext> MouseLookMappingContextAsset(TEXT("/Game/Input/IMC_MouseLook.IMC_MouseLook"));
	if (MouseLookMappingContextAsset.Succeeded())
	{
		InputConfig.MouseLookMappingContext = MouseLookMappingContextAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UInputAction> MoveActionAsset(TEXT("/Game/Input/Actions/IA_Move.IA_Move"));
	if (MoveActionAsset.Succeeded())
	{
		InputConfig.MoveAction = MoveActionAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UInputAction> LookActionAsset(TEXT("/Game/Input/Actions/IA_Look.IA_Look"));
	if (LookActionAsset.Succeeded())
	{
		InputConfig.LookAction = LookActionAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UInputAction> MouseLookActionAsset(TEXT("/Game/Input/Actions/IA_MouseLook.IA_MouseLook"));
	if (MouseLookActionAsset.Succeeded())
	{
		InputConfig.MouseLookAction = MouseLookActionAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UInputAction> JumpActionAsset(TEXT("/Game/Input/Actions/IA_Jump.IA_Jump"));
	if (JumpActionAsset.Succeeded())
	{
		InputConfig.JumpAction = JumpActionAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UInputAction> PrimaryAttackActionAsset(TEXT("/Game/MyFPS/Input/IA_PrimaryAttack.IA_PrimaryAttack"));
	if (PrimaryAttackActionAsset.Succeeded())
	{
		InputConfig.PrimaryAttackAction = PrimaryAttackActionAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UInputAction> InteractActionAsset(TEXT("/Game/MyFPS/Input/IA_Interact.IA_Interact"));
	if (InteractActionAsset.Succeeded())
	{
		InputConfig.InteractAction = InteractActionAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UInputAction> InventoryActionAsset(TEXT("/Game/MyFPS/Input/IA_Inventory.IA_Inventory"));
	if (InventoryActionAsset.Succeeded())
	{
		InputConfig.InventoryAction = InventoryActionAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UInputAction> WeaponSlot1ActionAsset(TEXT("/Game/MyFPS/Input/IA_WeaponSlot1.IA_WeaponSlot1"));
	if (WeaponSlot1ActionAsset.Succeeded())
	{
		InputConfig.WeaponSlot1Action = WeaponSlot1ActionAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UInputAction> WeaponSlot2ActionAsset(TEXT("/Game/MyFPS/Input/IA_WeaponSlot2.IA_WeaponSlot2"));
	if (WeaponSlot2ActionAsset.Succeeded())
	{
		InputConfig.WeaponSlot2Action = WeaponSlot2ActionAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UInputAction> WeaponSlot3ActionAsset(TEXT("/Game/MyFPS/Input/IA_WeaponSlot3.IA_WeaponSlot3"));
	if (WeaponSlot3ActionAsset.Succeeded())
	{
		InputConfig.WeaponSlot3Action = WeaponSlot3ActionAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<UInputAction> WeaponSlot4ActionAsset(TEXT("/Game/MyFPS/Input/IA_WeaponSlot4.IA_WeaponSlot4"));
	if (WeaponSlot4ActionAsset.Succeeded())
	{
		InputConfig.WeaponSlot4Action = WeaponSlot4ActionAsset.Object;
	}
}

AMyFieldItem* AMyPlayerCharacter::FindBestInteractableFieldItem() const
{
	if (IsAlive() == false)
	{
		return nullptr;
	}

	TArray<AActor*> OverlappingActors;
	GetOverlappingActors(OverlappingActors, AMyFieldItem::StaticClass());
	if (OverlappingActors.IsEmpty())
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

	for (AActor* CandidateActor : OverlappingActors)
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

	const bool bHasEquippedWeapon = EquipmentComponent && EquipmentComponent->GetEquippedWeapon() != nullptr;
	if (bHasEquippedWeapon && UnarmedAttackMontage != nullptr && AnimInstance->Montage_IsPlaying(UnarmedAttackMontage))
	{
		StopAnimMontage(UnarmedAttackMontage);
		BufferedUnarmedAttackSectionName = NAME_None;
		BufferedUnarmedAttackMontageInstanceID = INDEX_NONE;
	}

	static const FName UseEquippedLocomotionPropertyName(TEXT("UseEquippedLocomotion"));
	if (const FBoolProperty* UseEquippedLocomotionProperty = FindFProperty<FBoolProperty>(
			AnimInstance->GetClass(), UseEquippedLocomotionPropertyName))
	{
		UseEquippedLocomotionProperty->SetPropertyValue_InContainer(AnimInstance, bHasEquippedWeapon);
	}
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
			if (InputConfig.DefaultMappingContext)
			{
				if (InputConfig.InteractAction &&
					InputConfig.DefaultMappingContext->HasMappingForInputAction(InputConfig.InteractAction) == false)
				{
					InputConfig.DefaultMappingContext->MapKey(InputConfig.InteractAction, EKeys::E);
				}

				if (InputConfig.InventoryAction &&
					InputConfig.DefaultMappingContext->HasMappingForInputAction(InputConfig.InventoryAction) == false)
				{
					InputConfig.DefaultMappingContext->MapKey(InputConfig.InventoryAction, EKeys::Tab);
				}

				if (InputConfig.WeaponSlot1Action &&
					InputConfig.DefaultMappingContext->HasMappingForInputAction(InputConfig.WeaponSlot1Action) == false)
				{
					InputConfig.DefaultMappingContext->MapKey(InputConfig.WeaponSlot1Action, EKeys::One);
				}

				if (InputConfig.WeaponSlot2Action &&
					InputConfig.DefaultMappingContext->HasMappingForInputAction(InputConfig.WeaponSlot2Action) == false)
				{
					InputConfig.DefaultMappingContext->MapKey(InputConfig.WeaponSlot2Action, EKeys::Two);
				}

				if (InputConfig.WeaponSlot3Action &&
					InputConfig.DefaultMappingContext->HasMappingForInputAction(InputConfig.WeaponSlot3Action) == false)
				{
					InputConfig.DefaultMappingContext->MapKey(InputConfig.WeaponSlot3Action, EKeys::Three);
				}

				if (InputConfig.WeaponSlot4Action &&
					InputConfig.DefaultMappingContext->HasMappingForInputAction(InputConfig.WeaponSlot4Action) == false)
				{
					InputConfig.DefaultMappingContext->MapKey(InputConfig.WeaponSlot4Action, EKeys::Four);
				}

				InputSubsystem->AddMappingContext(InputConfig.DefaultMappingContext, 0);
			}

			if (InputConfig.MouseLookMappingContext)
			{
				InputSubsystem->AddMappingContext(InputConfig.MouseLookMappingContext, 0);
			}
		}
	}

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		if (InputConfig.MoveAction)
		{
			EnhancedInputComponent->BindAction(InputConfig.MoveAction, ETriggerEvent::Triggered, this, &AMyPlayerCharacter::MoveInput);
		}

		if (InputConfig.LookAction)
		{
			EnhancedInputComponent->BindAction(InputConfig.LookAction, ETriggerEvent::Triggered, this, &AMyPlayerCharacter::LookInput);
		}

		if (InputConfig.MouseLookAction)
		{
			EnhancedInputComponent->BindAction(InputConfig.MouseLookAction, ETriggerEvent::Triggered, this, &AMyPlayerCharacter::LookInput);
		}

		if (InputConfig.JumpAction)
		{
			EnhancedInputComponent->BindAction(InputConfig.JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
			EnhancedInputComponent->BindAction(InputConfig.JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
			EnhancedInputComponent->BindAction(InputConfig.JumpAction, ETriggerEvent::Canceled, this, &ACharacter::StopJumping);
		}

		if (InputConfig.PrimaryAttackAction)
		{
			EnhancedInputComponent->BindAction(InputConfig.PrimaryAttackAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::PrimaryAttackInput);
		}

		if (InputConfig.InteractAction)
		{
			EnhancedInputComponent->BindAction(InputConfig.InteractAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::InteractInput);
		}

		if (InputConfig.InventoryAction)
		{
			EnhancedInputComponent->BindAction(InputConfig.InventoryAction, ETriggerEvent::Started, this, &AMyPlayerCharacter::InventoryInput);
		}

		if (InputConfig.WeaponSlot1Action)
		{
			EnhancedInputComponent->BindAction(InputConfig.WeaponSlot1Action, ETriggerEvent::Started, this, &AMyPlayerCharacter::WeaponSlot1Input);
		}

		if (InputConfig.WeaponSlot2Action)
		{
			EnhancedInputComponent->BindAction(InputConfig.WeaponSlot2Action, ETriggerEvent::Started, this, &AMyPlayerCharacter::WeaponSlot2Input);
		}

		if (InputConfig.WeaponSlot3Action)
		{
			EnhancedInputComponent->BindAction(InputConfig.WeaponSlot3Action, ETriggerEvent::Started, this, &AMyPlayerCharacter::WeaponSlot3Input);
		}

		if (InputConfig.WeaponSlot4Action)
		{
			EnhancedInputComponent->BindAction(InputConfig.WeaponSlot4Action, ETriggerEvent::Started, this, &AMyPlayerCharacter::WeaponSlot4Input);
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

void AMyPlayerCharacter::PrimaryAttackInput()
{
	if (IsAlive() == false)
	{
		return;
	}

	if (EquipmentComponent && EquipmentComponent->GetEquippedWeapon() != nullptr)
	{
		if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
		{
			FGameplayTagContainer FireAbilityTags;
			FireAbilityTags.AddTag(MyGameplayTags::Ability_Weapon_Fire);
			AbilitySystemComponent->TryActivateAbilitiesByTag(FireAbilityTags);
		}

		return;
	}

	StartOrQueueUnarmedAttack();
}

void AMyPlayerCharacter::InteractInput()
{
	if (IsAlive() == false)
	{
		return;
	}

	if (UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent())
	{
		FGameplayTagContainer InteractAbilityTags;
		InteractAbilityTags.AddTag(MyGameplayTags::Ability_Interaction);
		AbilitySystemComponent->TryActivateAbilitiesByTag(InteractAbilityTags);
	}
}

void AMyPlayerCharacter::InventoryInput()
{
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

	EquipmentComponent->RequestActivateSlot(InSlotIndex);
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
