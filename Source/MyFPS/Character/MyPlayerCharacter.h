#pragma once

#include "AbilitySystemInterface.h"
#include "MyCharacter.h"
#include "Interface/MyEquipInterface.h"
#include "MyPlayerCharacter.generated.h"

class AMyFieldItem;
class UAbilitySystemComponent;
class UAnimMontage;
class UAnimSequenceBase;
class UCameraComponent;
class UInputAction;
class UInputComponent;
class UInputMappingContext;
class UMyEquipmentComponent;
struct FInputActionValue;

UCLASS()
class MYFPS_API AMyPlayerCharacter : public AMyCharacter, public IAbilitySystemInterface, public IMyEquipInterface
{
	GENERATED_BODY()

public:
	AMyPlayerCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return InitializedAbilitySystemComponent.Get(); }
	UMyEquipmentComponent* GetEquipmentComponent() const { return EquipmentComponent; }

	virtual void RequestEquipItem(AMyFieldItem* InFieldItem) override;
	void TryAdvanceUnarmedCombo(const UAnimSequenceBase* InAnimation, int32 InMontageInstanceID);

protected:
	virtual void BeginPlay() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;
	virtual void OnRep_PlayerState() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void InitializeAbilitySystem();
	void UninitializeAbilitySystem();

private:
	UFUNCTION()
	void RefreshEquipmentAnimation();

	void MoveInput(const FInputActionValue& InValue);
	void LookInput(const FInputActionValue& InValue);
	void StartOrQueueUnarmedAttack();
	static FName GetNextUnarmedAttackSectionName(FName InCurrentSectionName);

private:
	TWeakObjectPtr<UAbilitySystemComponent> InitializedAbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> CameraComponent;

	UPROPERTY(VisibleAnywhere, Category = "Equipment")
	TObjectPtr<UMyEquipmentComponent> EquipmentComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> MouseLookMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MouseLookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> PrimaryAttackAction;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UAnimMontage> UnarmedAttackMontage;

	FName BufferedUnarmedAttackSectionName = NAME_None;
	int32 BufferedUnarmedAttackMontageInstanceID = INDEX_NONE;
};
