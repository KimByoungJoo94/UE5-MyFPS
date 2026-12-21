#include "Attribute/MyHealthAttributeSet.h"

#include "GameplayEffectExtension.h"
#include "Net/UnrealNetwork.h"

UMyHealthAttributeSet::UMyHealthAttributeSet()
	: Health(100.0f)
	, MaxHealth(100.0f)
	, Healing(0.0f)
	, Damage(0.0f)
{
}

void UMyHealthAttributeSet::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME_CONDITION_NOTIFY(UMyHealthAttributeSet, Health, COND_None, REPNOTIFY_Always);
	DOREPLIFETIME_CONDITION_NOTIFY(UMyHealthAttributeSet, MaxHealth, COND_None, REPNOTIFY_Always);
}

void UMyHealthAttributeSet::OnRep_Health(const FGameplayAttributeData& InOldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UMyHealthAttributeSet, Health, InOldValue);

	const float CurrentHealth = GetHealth();
	if (bOutOfHealth == false && CurrentHealth <= 0.0f)
	{
		OnOutOfHealth.Broadcast(nullptr, nullptr, InOldValue.GetCurrentValue() - CurrentHealth);
	}

	bOutOfHealth = (CurrentHealth <= 0.0f);
}

void UMyHealthAttributeSet::OnRep_MaxHealth(const FGameplayAttributeData& InOldValue)
{
	GAMEPLAYATTRIBUTE_REPNOTIFY(UMyHealthAttributeSet, MaxHealth, InOldValue);
}

void UMyHealthAttributeSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);

	ClampAttribute(Attribute, NewValue);
}

void UMyHealthAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);

	ClampAttribute(Attribute, NewValue);
}

void UMyHealthAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	if (Attribute == GetMaxHealthAttribute() && GetHealth() > NewValue)
	{
		if (UAbilitySystemComponent* AbilitySystemComponent = GetOwningAbilitySystemComponent())
		{
			AbilitySystemComponent->ApplyModToAttribute(GetHealthAttribute(), EGameplayModOp::Override, NewValue);
		}
	}

	if (bOutOfHealth && GetHealth() > 0.0f)
	{
		bOutOfHealth = false;
	}
}

void UMyHealthAttributeSet::PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data)
{
	Super::PostGameplayEffectExecute(Data);

	const FGameplayEffectContextHandle& EffectContext = Data.EffectSpec.GetEffectContext();
	AActor* InstigatorActor = EffectContext.GetOriginalInstigator();
	AActor* CauserActor = EffectContext.GetEffectCauser();
	float EvaluatedDamage = 0.0f;

	if (Data.EvaluatedData.Attribute == GetDamageAttribute())
	{
		EvaluatedDamage = FMath::Max(0.0f, GetDamage());
		SetDamage(0.0f);

		if (EvaluatedDamage > 0.0f)
		{
			SetHealth(FMath::Clamp(GetHealth() - EvaluatedDamage, 0.0f, GetMaxHealth()));
		}
	}
	else if (Data.EvaluatedData.Attribute == GetHealingAttribute())
	{
		const float EvaluatedHealing = FMath::Max(0.0f, GetHealing());
		SetHealing(0.0f);

		if (EvaluatedHealing > 0.0f)
		{
			SetHealth(FMath::Clamp(GetHealth() + EvaluatedHealing, 0.0f, GetMaxHealth()));
		}
	}
	else if (Data.EvaluatedData.Attribute == GetHealthAttribute())
	{
		SetHealth(FMath::Clamp(GetHealth(), 0.0f, GetMaxHealth()));
	}

	if (GetHealth() <= 0.0f && bOutOfHealth == false)
	{
		bOutOfHealth = true;
		OnOutOfHealth.Broadcast(InstigatorActor, CauserActor, EvaluatedDamage);
	}
	else
	{
		bOutOfHealth = (GetHealth() <= 0.0f);
	}
}

void UMyHealthAttributeSet::ClampAttribute(const FGameplayAttribute& InAttribute, float& InOutNewValue) const
{
	if (InAttribute == GetHealthAttribute())
	{
		InOutNewValue = FMath::Clamp(InOutNewValue, 0.0f, GetMaxHealth());
	}
	else if (InAttribute == GetMaxHealthAttribute())
	{
		InOutNewValue = FMath::Max(InOutNewValue, 1.0f);
	}
}
