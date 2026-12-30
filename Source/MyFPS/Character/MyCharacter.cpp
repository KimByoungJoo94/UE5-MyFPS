#include "MyCharacter.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Net/UnrealNetwork.h"
#include "Perception/AIPerceptionSystem.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "UObject/UnrealType.h"

#include "Attribute/MyHealthAttributeSet.h"
#include "Common/MyGameplayTags.h"
#include "Component/MyCharacterMovementComponent.h"
#include "Data/DataAsset/MyWeaponAnimDataAsset.h"
#include "Subsystem/MyGameDataSubsystem.h"
#include "Weapon/MyWeapon.h"

AMyCharacter::AMyCharacter(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UMyCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
	GetCapsuleComponent()->InitCapsuleSize(34.0f, 96.0f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	CrouchedEyeHeight = 48.0f;

	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -96.0f), FRotator(0.0f, -90.0f, 0.0f));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	ReplicatedTeamId = static_cast<uint8>(DefaultTeamId);
}

void AMyCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMyCharacter, ReplicatedTeamId);
	DOREPLIFETIME(AMyCharacter, bIsDead);
	DOREPLIFETIME_CONDITION(AMyCharacter, bReplicatedIsSprinting, COND_SimulatedOnly);
	DOREPLIFETIME_CONDITION(AMyCharacter, bReplicatedIsSliding, COND_SimulatedOnly);
}

void AMyCharacter::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnStartCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->UpdateComponentToWorld();
	}
}

void AMyCharacter::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{
	Super::OnEndCrouch(HalfHeightAdjust, ScaledHalfHeightAdjust);

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->UpdateComponentToWorld();
	}
}

void AMyCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (HasAuthority())
	{
		ReplicatedTeamId = static_cast<uint8>(DefaultTeamId);
	}

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
}

void AMyCharacter::BeginPlay()
{
	Super::BeginPlay();

	RefreshPerceptionStimuliRegistration();
}

void AMyCharacter::RefreshPerceptionStimuliRegistration()
{
	if (HasAuthority() == false)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (UAIPerceptionSystem* PerceptionSys = UAIPerceptionSystem::GetCurrent(*World))
		{
			PerceptionSys->UnregisterSource(*this);
		}

		UAIPerceptionSystem::RegisterPerceptionStimuliSource(this, UAISense_Sight::StaticClass(), this);
		UAIPerceptionSystem::RegisterPerceptionStimuliSource(this, UAISense_Hearing::StaticClass(), this);
	}
}

UMyCharacterMovementComponent* AMyCharacter::GetMyCharacterMovement() const
{
	return Cast<UMyCharacterMovementComponent>(GetCharacterMovement());
}

const UMyHealthAttributeSet* AMyCharacter::GetHealthAttributeSet() const
{
	const UAbilitySystemComponent* AbilitySystemComponent = GetAbilitySystemComponent();
	return AbilitySystemComponent ? AbilitySystemComponent->GetSet<UMyHealthAttributeSet>() : nullptr;
}

void AMyCharacter::SetTeamId(EMyTeamId InTeamId)
{
	DefaultTeamId = InTeamId;
	if (HasAuthority())
	{
		const uint8 NewTeamValue = static_cast<uint8>(InTeamId);
		const bool bChanged = (ReplicatedTeamId != NewTeamValue);
		ReplicatedTeamId = NewTeamValue;
		if (bChanged && HasActorBegunPlay())
		{
			RefreshPerceptionStimuliRegistration();
		}
	}
}

void AMyCharacter::SetGenericTeamId(const FGenericTeamId& InTeamID)
{
	if (HasAuthority())
	{
		const uint8 NewTeamValue = InTeamID.GetId();
		const bool bChanged = (ReplicatedTeamId != NewTeamValue);
		ReplicatedTeamId = NewTeamValue;
		if (bChanged && HasActorBegunPlay())
		{
			RefreshPerceptionStimuliRegistration();
		}
	}
}

ETeamAttitude::Type AMyCharacter::GetTeamAttitudeTowards(const AActor& Other) const
{
	if (&Other == this)
	{
		return ETeamAttitude::Friendly;
	}

	return EvaluateAttitudeBetweenActors(this, &Other);
}

ETeamAttitude::Type AMyCharacter::EvaluateAttitudeBetweenTeams(FGenericTeamId InTeamA, FGenericTeamId InTeamB)
{
	const uint8 TeamAValue = InTeamA.GetId();
	const uint8 TeamBValue = InTeamB.GetId();

	if (TeamAValue == static_cast<uint8>(EMyTeamId::Neutral) ||
		TeamBValue == static_cast<uint8>(EMyTeamId::Neutral))
	{
		return ETeamAttitude::Neutral;
	}

	if (TeamAValue == static_cast<uint8>(EMyTeamId::FreeForAll) ||
		TeamBValue == static_cast<uint8>(EMyTeamId::FreeForAll))
	{
		return ETeamAttitude::Hostile;
	}

	return (TeamAValue == TeamBValue) ? ETeamAttitude::Friendly : ETeamAttitude::Hostile;
}

ETeamAttitude::Type AMyCharacter::EvaluateAttitudeBetweenActors(const AActor* InActorA, const AActor* InActorB)
{
	if (InActorA == nullptr || InActorB == nullptr)
	{
		return ETeamAttitude::Neutral;
	}

	if (InActorA == InActorB)
	{
		return ETeamAttitude::Friendly;
	}

	auto ResolveActorTeam = [](const AActor* InActor, FGenericTeamId& OutTeamId) -> bool
	{
		if (const IGenericTeamAgentInterface* DirectTeamAgent = Cast<IGenericTeamAgentInterface>(InActor))
		{
			OutTeamId = DirectTeamAgent->GetGenericTeamId();
			return true;
		}

		if (const APawn* AsPawn = Cast<APawn>(InActor))
		{
			if (const IGenericTeamAgentInterface* ControllerTeamAgent = Cast<IGenericTeamAgentInterface>(AsPawn->GetController()))
			{
				OutTeamId = ControllerTeamAgent->GetGenericTeamId();
				return true;
			}
		}

		return false;
	};

	FGenericTeamId TeamAId;
	FGenericTeamId TeamBId;
	if (ResolveActorTeam(InActorA, TeamAId) == false || ResolveActorTeam(InActorB, TeamBId) == false)
	{
		return ETeamAttitude::Neutral;
	}

	return EvaluateAttitudeBetweenTeams(TeamAId, TeamBId);
}

float AMyCharacter::GetHealth() const
{
	const UMyHealthAttributeSet* HealthAttributeSet = GetHealthAttributeSet();
	return HealthAttributeSet ? HealthAttributeSet->GetHealth() : 0.0f;
}

float AMyCharacter::GetMaxHealth() const
{
	const UMyHealthAttributeSet* HealthAttributeSet = GetHealthAttributeSet();
	return HealthAttributeSet ? HealthAttributeSet->GetMaxHealth() : 0.0f;
}

bool AMyCharacter::IsSprinting() const
{
	const UMyCharacterMovementComponent* MyMovementComponent = GetMyCharacterMovement();
	return MyMovementComponent != nullptr && MyMovementComponent->IsSprinting();
}

void AMyCharacter::SetReplicatedIsSprinting(bool bInSprinting)
{
	if (HasAuthority())
	{
		bReplicatedIsSprinting = bInSprinting;
	}
}

bool AMyCharacter::IsSliding() const
{
	const UMyCharacterMovementComponent* MyMovementComponent = GetMyCharacterMovement();
	return MyMovementComponent != nullptr && MyMovementComponent->IsSliding();
}

void AMyCharacter::SetReplicatedIsSliding(bool bInSliding)
{
	if (HasAuthority())
	{
		bReplicatedIsSliding = bInSliding;
	}
}

void AMyCharacter::InitializeHealthAttributes(UAbilitySystemComponent* InAbilitySystemComponent, float InOverrideMaxHealth)
{
	if (HasAuthority() == false || InAbilitySystemComponent == nullptr)
	{
		return;
	}

	const float DesiredMax = (InOverrideMaxHealth > 0.0f) ? InOverrideMaxHealth : DefaultMaxHealth;
	const float ClampedMaxHealth = FMath::Max(1.0f, DesiredMax);
	InAbilitySystemComponent->SetNumericAttributeBase(UMyHealthAttributeSet::GetMaxHealthAttribute(), ClampedMaxHealth);
	InAbilitySystemComponent->SetNumericAttributeBase(UMyHealthAttributeSet::GetHealthAttribute(), ClampedMaxHealth);
}

void AMyCharacter::ApplyEquippedAnimInstanceFlag(UAnimInstance* InAnimInstance, bool bInEquipped)
{
	if (InAnimInstance == nullptr)
	{
		return;
	}

	static const FName EquippedVarNames[] = { FName(TEXT("bEquipped")), FName(TEXT("IsEquipped")) };
	for (const FName& PropName : EquippedVarNames)
	{
		if (FBoolProperty* BoolProp = FindFProperty<FBoolProperty>(InAnimInstance->GetClass(), PropName))
		{
			BoolProp->SetPropertyValue_InContainer(InAnimInstance, bInEquipped);
		}
	}
}

void AMyCharacter::RefreshThirdPersonWeaponAnimLayer(
	AMyWeapon* InEquippedWeapon, TSubclassOf<UAnimInstance> InFallbackAnimClass, bool bInPlayEquipMontage)
{
	USkeletalMeshComponent* ThirdPersonMesh = GetMesh();
	if (ThirdPersonMesh == nullptr)
	{
		return;
	}

	const bool bHasEquippedWeapon = IsValid(InEquippedWeapon);
	if (bHasEquippedWeapon)
	{
		InEquippedWeapon->AttachMeshesToCharacter(this);
	}

	const UMyWeaponAnimDataAsset* WeaponAnimDataAsset = UMyGameDataSubsystem::FindDataAsset<UMyWeaponAnimDataAsset>(this);
	const FGameplayTag ActiveWeaponTag = bHasEquippedWeapon
		? InEquippedWeapon->GetWeaponTypeTag()
		: MyGameplayTags::Weapon_Type_Unarmed;
	const FMyWeaponAnimSet* ActiveAnimSet = WeaponAnimDataAsset ? WeaponAnimDataAsset->FindAnimSet(ActiveWeaponTag) : nullptr;

	const TSubclassOf<UAnimInstance> TargetThirdPersonAnimClass =
		(ActiveAnimSet && ActiveAnimSet->ThirdPersonAnimClass)
			? ActiveAnimSet->ThirdPersonAnimClass
			: InFallbackAnimClass;

	if (TargetThirdPersonAnimClass && ThirdPersonMesh->GetAnimClass() != TargetThirdPersonAnimClass)
	{
		ThirdPersonMesh->SetAnimInstanceClass(TargetThirdPersonAnimClass);
	}

	UAnimInstance* ThirdPersonAnimInstance = ThirdPersonMesh->GetAnimInstance();
	ApplyEquippedAnimInstanceFlag(ThirdPersonAnimInstance, bHasEquippedWeapon);

	if (bInPlayEquipMontage && bHasEquippedWeapon && ThirdPersonAnimInstance)
	{
		if (UAnimMontage* ThirdPersonEquipMontage = InEquippedWeapon->GetThirdPersonEquipMontage())
		{
			ThirdPersonAnimInstance->Montage_Play(ThirdPersonEquipMontage, 1.0f);
		}
	}
}
