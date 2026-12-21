#pragma once

#include "MyCharacter.h"
#include "Input/MyPlayerInputConfig.h"
#include "MyPlayerCharacter.generated.h"

class AMyFieldItem;
class UAbilitySystemComponent;
class UAnimMontage;
class UAnimSequenceBase;
class UCameraComponent;
class UInputComponent;
class UMyEquipmentComponent;
class UMyInventoryComponent;
struct FInputActionValue;

UCLASS()
class MYFPS_API AMyPlayerCharacter : public AMyCharacter
{
	GENERATED_BODY()

public:
	AMyPlayerCharacter();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return InitializedAbilitySystemComponent.Get(); }
	UMyInventoryComponent* GetInventoryComponent() const { return InventoryComponent; }
	UMyEquipmentComponent* GetEquipmentComponent() const { return EquipmentComponent; }

	AMyFieldItem* FindBestInteractableFieldItem() const;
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
	void PrimaryAttackInput();
	void InteractInput();
	void InventoryInput();
	void WeaponSlot1Input();
	void WeaponSlot2Input();
	void WeaponSlot3Input();
	void WeaponSlot4Input();
	void SelectWeaponSlotInput(int32 InSlotIndex);
	void StartOrQueueUnarmedAttack();
	static FName GetNextUnarmedAttackSectionName(FName InCurrentSectionName);

private:
	TWeakObjectPtr<UAbilitySystemComponent> InitializedAbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> CameraComponent;

	UPROPERTY(VisibleAnywhere, Category = "Inventory")
	TObjectPtr<UMyInventoryComponent> InventoryComponent;

	UPROPERTY(VisibleAnywhere, Category = "Equipment")
	TObjectPtr<UMyEquipmentComponent> EquipmentComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	FMyPlayerInputConfig InputConfig;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UAnimMontage> UnarmedAttackMontage;

	FName BufferedUnarmedAttackSectionName = NAME_None;
	int32 BufferedUnarmedAttackMontageInstanceID = INDEX_NONE;
	bool bHealthInitialized = false;
};
