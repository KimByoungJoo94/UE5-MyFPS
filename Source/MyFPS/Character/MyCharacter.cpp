#include "MyCharacter.h"

#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Net/UnrealNetwork.h"

#include "Attribute/MyHealthAttributeSet.h"
#include "Component/MyCharacterMovementComponent.h"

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
}

void AMyCharacter::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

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

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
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

void AMyCharacter::InitializeHealthAttributes(UAbilitySystemComponent* InAbilitySystemComponent)
{
	if (HasAuthority() == false || InAbilitySystemComponent == nullptr)
	{
		return;
	}

	const float ClampedMaxHealth = FMath::Max(1.0f, DefaultMaxHealth);
	InAbilitySystemComponent->SetNumericAttributeBase(UMyHealthAttributeSet::GetMaxHealthAttribute(), ClampedMaxHealth);
	InAbilitySystemComponent->SetNumericAttributeBase(UMyHealthAttributeSet::GetHealthAttribute(), ClampedMaxHealth);
}
