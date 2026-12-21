#include "Effect/MyDamageGameplayEffect.h"

#include "Attribute/MyHealthAttributeSet.h"
#include "Common/MyGameplayTags.h"

UMyDamageGameplayEffect::UMyDamageGameplayEffect()
{
	DurationPolicy = EGameplayEffectDurationType::Instant;

	FSetByCallerFloat SetByCallerDamage;
	SetByCallerDamage.DataTag = MyGameplayTags::Data_Damage;

	FGameplayModifierInfo DamageModifier;
	DamageModifier.Attribute = UMyHealthAttributeSet::GetDamageAttribute();
	DamageModifier.ModifierOp = EGameplayModOp::AddBase;
	DamageModifier.ModifierMagnitude = FGameplayEffectModifierMagnitude(SetByCallerDamage);

	Modifiers.Add(DamageModifier);
}
