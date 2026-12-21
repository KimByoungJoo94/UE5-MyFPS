#pragma once

#include "AbilitySystemInterface.h"
#include "GameFramework/PlayerState.h"
#include "MyPlayerState.generated.h"

class UAbilitySystemComponent;
class UMyHealthAttributeSet;

UCLASS()
class MYFPS_API AMyPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AMyPlayerState();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UMyHealthAttributeSet* GetHealthAttributeSet() const { return HealthAttributeSet; }

protected:
	virtual void OnRep_Owner() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, Category = "Attributes")
	TObjectPtr<UMyHealthAttributeSet> HealthAttributeSet;
};
