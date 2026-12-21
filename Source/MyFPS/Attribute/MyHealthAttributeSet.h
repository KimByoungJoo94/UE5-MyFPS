#pragma once

#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "MyHealthAttributeSet.generated.h"

struct FGameplayEffectModCallbackData;

#define MY_ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
	GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnMyHealthDepleted, AActor* /*InInstigator*/, AActor* /*InCauser*/, float /*InDamageMagnitude*/);

UCLASS()
class MYFPS_API UMyHealthAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	UMyHealthAttributeSet();

	MY_ATTRIBUTE_ACCESSORS(UMyHealthAttributeSet, Health);
	MY_ATTRIBUTE_ACCESSORS(UMyHealthAttributeSet, MaxHealth);
	MY_ATTRIBUTE_ACCESSORS(UMyHealthAttributeSet, Healing);
	MY_ATTRIBUTE_ACCESSORS(UMyHealthAttributeSet, Damage);

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

public:
	mutable FOnMyHealthDepleted OnOutOfHealth;

protected:
	UFUNCTION()
	void OnRep_Health(const FGameplayAttributeData& InOldValue);

	UFUNCTION()
	void OnRep_MaxHealth(const FGameplayAttributeData& InOldValue);

	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, float OldValue, float NewValue) override;
	virtual void PostGameplayEffectExecute(const FGameplayEffectModCallbackData& Data) override;

private:
	void ClampAttribute(const FGameplayAttribute& InAttribute, float& InOutNewValue) const;

private:
	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_Health, Category = "Health", meta = (AllowPrivateAccess = "true"))
	FGameplayAttributeData Health;

	UPROPERTY(BlueprintReadOnly, ReplicatedUsing = OnRep_MaxHealth, Category = "Health", meta = (AllowPrivateAccess = "true"))
	FGameplayAttributeData MaxHealth;

	UPROPERTY(BlueprintReadOnly, Category = "Health", meta = (AllowPrivateAccess = "true"))
	FGameplayAttributeData Healing;

	UPROPERTY(BlueprintReadOnly, Category = "Health", meta = (AllowPrivateAccess = "true"))
	FGameplayAttributeData Damage;

	bool bOutOfHealth = false;
};
