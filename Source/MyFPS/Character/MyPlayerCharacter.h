#pragma once

#include "MyCharacter.h"
#include "MyPlayerCharacter.generated.h"

class UAnimMontage;
class UAnimSequenceBase;
class UCameraComponent;
class UInputAction;
class UInputComponent;
class UInputMappingContext;
struct FInputActionValue;

UCLASS()
class MYFPS_API AMyPlayerCharacter : public AMyCharacter
{
	GENERATED_BODY()

public:
	AMyPlayerCharacter();

	void TryAdvanceUnarmedCombo(const UAnimSequenceBase* InAnimation, int32 InMontageInstanceID);

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	void MoveInput(const FInputActionValue& InValue);
	void LookInput(const FInputActionValue& InValue);
	void StartOrQueueUnarmedAttack();
	static FName GetNextUnarmedAttackSectionName(FName InCurrentSectionName);

private:
	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> CameraComponent;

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
