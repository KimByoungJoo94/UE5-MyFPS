#pragma once

#include "MyCharacter.h"
#include "MyPlayerCharacter.generated.h"

class AMyFieldItem;
class AMyWeapon;
class UAbilitySystemComponent;
class UAnimInstance;
class UAnimMontage;
class UAnimSequenceBase;
class UCameraComponent;
class UInputComponent;
class UMyEquipmentComponent;
class UMyInventoryComponent;
class USkeletalMeshComponent;
struct FInputActionValue;
struct FMinimalViewInfo;

UCLASS()
class MYFPS_API AMyPlayerCharacter : public AMyCharacter
{
	GENERATED_BODY()

public:
	explicit AMyPlayerCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return InitializedAbilitySystemComponent.Get(); }
	virtual USkeletalMeshComponent* GetFirstPersonMesh() const override { return FirstPersonMesh; }
	UCameraComponent* GetFirstPersonCameraComponent() const { return CameraComponent; }
	UMyInventoryComponent* GetInventoryComponent() const { return InventoryComponent; }
	UMyEquipmentComponent* GetEquipmentComponent() const { return EquipmentComponent; }

	bool IsAiming() const { return bWantsToAim && CurrentAimAlpha > KINDA_SMALL_NUMBER; }
	float GetAimAlpha() const { return CurrentAimAlpha; }

	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;

	AMyFieldItem* FindBestInteractableFieldItem() const;
	void TryAdvanceUnarmedCombo(const UAnimSequenceBase* InAnimation, int32 InMontageInstanceID);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void PawnClientRestart() override;
	virtual void PossessedBy(AController* NewController) override;
	virtual void UnPossessed() override;
	virtual void OnRep_PlayerState() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	void InitializeAbilitySystem();
	void UninitializeAbilitySystem();

private:
	void EnsureDualMeshSetup();
	UAnimMontage* ResolveUnarmedAttackMontage() const;
	static void ApplyEquippedLocomotionFlag(UAnimInstance* InAnimInstance, bool bInEquipped);

	void RefreshEquipmentAnimation();
	void OnEquippedWeaponChanged();

	UFUNCTION()
	void OnMeshAnimInitialized();

	UFUNCTION()
	void OnFirstPersonMeshAnimInitialized();

	void MoveInput(const FInputActionValue& InValue);
	void LookInput(const FInputActionValue& InValue);
	void StartJumpInput();
	void ToggleSprintInput();
	void StopSprinting();
	void ToggleCrouchInput();
	void StartPrimaryAttackInput();
	void TriggeredPrimaryAttackInput();
	void StopPrimaryAttackInput();
	void StartAimInput();
	void StopAimInput();
	void ReloadInput();
	void ToggleFireModeInput();
	void InteractInput();
	void InventoryInput();
	void WeaponSlot1Input();
	void WeaponSlot2Input();
	void WeaponSlot3Input();
	void WeaponSlot4Input();
	void SelectWeaponSlotInput(int32 InSlotIndex);
	bool CanAimCurrently() const;
	void SetAimingTagActive(bool bInActive);
	bool TryActivateEquippedWeaponFire();
	void StartOrQueueUnarmedAttack();
	static FName GetNextUnarmedAttackSectionName(FName InCurrentSectionName);

private:
	TWeakObjectPtr<UAbilitySystemComponent> InitializedAbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mesh", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> FirstPersonMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UCameraComponent> CameraComponent;

	UPROPERTY(VisibleAnywhere, Category = "Inventory")
	TObjectPtr<UMyInventoryComponent> InventoryComponent;

	UPROPERTY(VisibleAnywhere, Category = "Equipment")
	TObjectPtr<UMyEquipmentComponent> EquipmentComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TObjectPtr<UAnimMontage> UnarmedAttackMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Movement|Sprint", meta = (ClampMin = "0.0", ClampMax = "25.0"))
	float SprintFieldOfViewOffset = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement|Sprint", meta = (ClampMin = "1.0"))
	float SprintFieldOfViewInterpSpeed = 8.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement|Crouch", meta = (ClampMin = "0.0", ClampMax = "80.0"))
	float FirstPersonCrouchOffsetZ = 48.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement|Crouch", meta = (ClampMin = "1.0"))
	float FirstPersonCrouchInterpSpeed = 12.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement|Slide", meta = (ClampMin = "0.0", ClampMax = "90.0"))
	float FirstPersonSlideOffsetZ = 62.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement|Slide", meta = (ClampMin = "0.0", ClampMax = "25.0"))
	float SlideFieldOfViewOffset = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement|Slide", meta = (ClampMin = "-15.0", ClampMax = "15.0"))
	float SlideCameraRollAngle = -6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Movement|Slide", meta = (ClampMin = "1.0"))
	float SlideCameraInterpSpeed = 12.0f;

	UPROPERTY(Transient)
	TSubclassOf<UAnimInstance> CachedDefaultFirstPersonAnimClass;

	UPROPERTY(Transient)
	TSubclassOf<UAnimInstance> CachedDefaultThirdPersonAnimClass;

	TWeakObjectPtr<AMyWeapon> PreviousEquippedWeapon;
	bool bIsRefreshingEquipmentAnimation = false;

	bool bWantsToPrimaryAttack = false;
	bool bWantsToAim = false;
	bool bAimingTagApplied = false;
	float CurrentAimAlpha = 0.0f;
	float CurrentSprintCameraAlpha = 0.0f;
	float CurrentSlideCameraAlpha = 0.0f;
	float CurrentFirstPersonCrouchOffsetZ = 0.0f;

	FName BufferedUnarmedAttackSectionName = NAME_None;
	int32 BufferedUnarmedAttackMontageInstanceID = INDEX_NONE;
	bool bHealthInitialized = false;
};
