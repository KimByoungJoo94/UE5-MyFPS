#include "MyPlayerState.h"

#include "AbilitySystemComponent.h"

#include "Attribute/MyHealthAttributeSet.h"

AMyPlayerState::AMyPlayerState()
{
	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Mixed);

	HealthAttributeSet = CreateDefaultSubobject<UMyHealthAttributeSet>(TEXT("HealthAttributeSet"));

	SetNetUpdateFrequency(30.0f);
}

UAbilitySystemComponent* AMyPlayerState::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AMyPlayerState::OnRep_Owner()
{
	Super::OnRep_Owner();

	if (AbilitySystemComponent->GetOwnerActor() == this)
	{
		AbilitySystemComponent->RefreshAbilityActorInfo();
	}
}
