#pragma once

#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "MyCharacter.generated.h"

class UAbilitySystemComponent;
class UMyCharacterMovementComponent;
class UMyHealthAttributeSet;
class USkeletalMeshComponent;

UCLASS(Abstract)
class MYFPS_API AMyCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	explicit AMyCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return nullptr; }
	virtual USkeletalMeshComponent* GetFirstPersonMesh() const { return nullptr; }
	UMyCharacterMovementComponent* GetMyCharacterMovement() const;
	const UMyHealthAttributeSet* GetHealthAttributeSet() const;

	float GetHealth() const;
	float GetMaxHealth() const;
	bool IsAlive() const { return GetHealth() > 0.0f; }

	bool IsSprinting() const;
	bool IsReplicatedSprinting() const { return bReplicatedIsSprinting; }
	void SetReplicatedIsSprinting(bool bInSprinting);

	UFUNCTION(BlueprintPure, Category = "Movement")
	bool IsSliding() const;
	bool IsReplicatedSliding() const { return bReplicatedIsSliding; }
	void SetReplicatedIsSliding(bool bInSliding);

protected:
	virtual void PostInitializeComponents() override;
	void InitializeHealthAttributes(UAbilitySystemComponent* InAbilitySystemComponent);

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Health", meta = (ClampMin = "1.0"))
	float DefaultMaxHealth = 100.0f;

private:
	UPROPERTY(Replicated)
	bool bReplicatedIsSprinting = false;

	UPROPERTY(Replicated)
	bool bReplicatedIsSliding = false;
};
