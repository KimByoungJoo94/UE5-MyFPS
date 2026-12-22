#pragma once

#include "AbilitySystemInterface.h"
#include "GameFramework/Character.h"
#include "MyCharacter.generated.h"

class UAbilitySystemComponent;
class UMyHealthAttributeSet;
class USkeletalMeshComponent;

UCLASS(Abstract)
class MYFPS_API AMyCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AMyCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return nullptr; }
	virtual USkeletalMeshComponent* GetFirstPersonMesh() const { return nullptr; }
	const UMyHealthAttributeSet* GetHealthAttributeSet() const;

	float GetHealth() const;
	float GetMaxHealth() const;
	bool IsAlive() const { return GetHealth() > 0.0f; }

protected:
	virtual void PostInitializeComponents() override;
	void InitializeHealthAttributes(UAbilitySystemComponent* InAbilitySystemComponent);

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Health", meta = (ClampMin = "1.0"))
	float DefaultMaxHealth = 100.0f;
};
