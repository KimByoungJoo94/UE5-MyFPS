#include "MyCharacter.h"

#include "AbilitySystemComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"

#include "Attribute/MyHealthAttributeSet.h"

AMyCharacter::AMyCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(34.0f, 96.0f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);

	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -96.0f), FRotator(0.0f, -90.0f, 0.0f));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	GetMesh()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
}

void AMyCharacter::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (USkeletalMeshComponent* MeshComponent = GetMesh())
	{
		MeshComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	}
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
