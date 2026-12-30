#pragma once

#include "MyCharacter.h"
#include "MyPlayerCharacter.generated.h"

class AMyFieldItem;
class AMyWeapon;
class UAbilitySystemComponent;
class UAnimInstance;
class UAnimMontage;
class UAnimSequence;
class UAnimSequenceBase;
class UCameraComponent;
class UInputComponent;
class UMyEquipmentComponent;
class UMyHealthAttributeSet;
class UMyInventoryComponent;
class USkeletalMeshComponent;
struct FInputActionValue;
struct FMinimalViewInfo;

UENUM()
enum class EMyPlayerDeathMotion : uint8
{
	Front0 = 0,
	Front1,
	Front2,
	Back,
	Left,
	Right
};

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
	bool IsHoldingBreath() const;
	bool IsBreathExhausted() const { return bBreathExhaustedTagApplied; }
	bool CanHoldBreathCurrently() const;
	float GetRemainingHoldBreathDuration() const { return CurrentBreathRemaining; }
	float GetHoldBreathRatio() const;
	void NotifyHoldBreathDepleted();
	void ApplyWeaponFireRecoil(const AMyWeapon* InWeapon);

	virtual void Tick(float DeltaSeconds) override;
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;

	AMyFieldItem* FindBestInteractableFieldItem() const;
	UAnimMontage* ResolveGrenadeTossMontage() const;
	void TryAdvanceUnarmedCombo(const UAnimSequenceBase* InAnimation, int32 InMontageInstanceID);
	void PrepareCorpseBeforeRespawn(float InCorpseLifeSpan);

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

	UFUNCTION(NetMulticast, Reliable)
	void MulticastOnPlayerDeath(EMyPlayerDeathMotion InDeathMotion, FVector InHitDirection);

	UFUNCTION(NetMulticast, Reliable)
	void MulticastOnPlayerDeathSettled();

	void OnHealthAttributeSetOutOfHealth(AActor* InInstigator, AActor* InCauser, float InDamageMagnitude);
	EMyPlayerDeathMotion SelectDeathMotionFromHitDirection(const FVector& InHitDirection) const;
	UAnimSequence* ResolveDeathAnimSequence(EMyPlayerDeathMotion InDeathMotion) const;
	void OnDeathRagdollTimerElapsed();
	void OnServerDeathSettleCheckTimerTick();
	void FinalizeServerDeathSettledAndRequestRespawn();
	void UpdateDeathFirstPersonCamera(float InDeltaTime, FMinimalViewInfo& InOutCameraView);

	void MoveInput(const FInputActionValue& InValue);
	void LookInput(const FInputActionValue& InValue);
	void StartJumpInput();
	void StartSprintOrHoldBreathInput();
	void TriggeredHoldBreathInput();
	void StopHoldBreathInput();
	void ToggleSprintInput();
	void StopSprinting();
	bool TryActivateHoldBreath();
	void StopHoldBreath();
	void UpdateHoldBreathState(float InDeltaSeconds);
	void SetBreathExhaustedTagActive(bool bInActive);
	void UpdateWeaponRecoil(float InDeltaSeconds);
	void ApplyRecoilControlRotationDelta(float InPitchDelta, float InYawDelta);
	void ResetWeaponRecoilState();
	void ToggleCrouchInput();
	void StartPrimaryAttackInput();
	void TriggeredPrimaryAttackInput();
	void StopPrimaryAttackInput();
	void StartAimInput();
	void StopAimInput();
	void ReloadInput();
	void ToggleFireModeInput();
	void ThrowGrenadeInput();
	void InteractInput();
	void InventoryInput();
	void WeaponSlot1Input();
	void WeaponSlot2Input();
	void WeaponSlot3Input();
	void WeaponSlot4Input();
	void SelectWeaponSlotInput(int32 InSlotIndex);
	bool CanAimCurrently() const;
	void SetAimingTagActive(bool bInActive);
	void ApplyFirstPersonBobAndCameraSway(
		float InDeltaTime,
		float InSmoothedAimAlpha,
		bool bInHasValidAdsTarget,
		const FTransform& InAdsSocketWorldTransform,
		bool bInCurrentlySliding,
		FMinimalViewInfo& InOutCameraView);
	void ResetViewBobAndSwayState();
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

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Grenade")
	TObjectPtr<UAnimMontage> GrenadeTossMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Death")
	TArray<TObjectPtr<UAnimSequence>> DeathFrontAnimArray;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Death")
	TObjectPtr<UAnimSequence> DeathBackAnim;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Death")
	TObjectPtr<UAnimSequence> DeathLeftAnim;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Death")
	TObjectPtr<UAnimSequence> DeathRightAnim;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Death", meta = (ClampMin = "0.4", ClampMax = "1.0"))
	float DeathRagdollBlendRatio = 0.82f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Death", meta = (ClampMin = "0.0", ClampMax = "600.0"))
	float DeathRagdollImpulseStrength = 160.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Death", meta = (ClampMin = "8.0", ClampMax = "40.0"))
	float DeathCameraMinGroundClearance = 15.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Death", meta = (ClampMin = "0.2", ClampMax = "3.0"))
	float MinRagdollSettleCheckDelay = 0.55f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Death", meta = (ClampMin = "0.1", ClampMax = "2.0"))
	float RagdollSettleHoldDuration = 0.40f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Death", meta = (ClampMin = "1.0", ClampMax = "10.0"))
	float MaxRagdollSettleWaitSeconds = 4.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Death", meta = (ClampMin = "1.0", ClampMax = "50.0"))
	float RagdollSettleLinearSpeedThreshold = 8.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Death", meta = (ClampMin = "1.0", ClampMax = "60.0"))
	float RagdollSettleAngularSpeedThresholdDeg = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|GrenadeThrow")
	FVector GrenadeThrowCameraLocationOffset = FVector(6.0f, -1.0f, 6.5f);

	UPROPERTY(EditDefaultsOnly, Category = "Camera|GrenadeThrow", meta = (ClampMin = "-35.0", ClampMax = "25.0"))
	float GrenadeThrowCameraPitchOffset = -6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|GrenadeThrow", meta = (ClampMin = "-15.0", ClampMax = "15.0"))
	float GrenadeThrowCameraRollOffset = -0.8f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|GrenadeThrow", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float GrenadeThrowBoneRotationScale = 0.30f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|GrenadeThrow", meta = (ClampMin = "-10.0", ClampMax = "20.0"))
	float GrenadeThrowFieldOfViewOffset = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|GrenadeThrow", meta = (ClampMin = "-10.0", ClampMax = "25.0"))
	float GrenadeThrowFirstPersonFOVOffset = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|GrenadeThrow")
	FVector GrenadeThrowMeshOffsetLocation = FVector(1.5f, 3.5f, 2.5f);

	UPROPERTY(EditDefaultsOnly, Category = "Camera|GrenadeThrow")
	FRotator GrenadeThrowMeshOffsetRotation = FRotator(2.0f, 4.0f, 0.0f);

	UPROPERTY(EditDefaultsOnly, Category = "Camera|GrenadeThrow", meta = (ClampMin = "1.0"))
	float GrenadeThrowCameraInterpSpeed = 12.0f;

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

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float CameraBreathPitchAmplitude = 0.42f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float CameraBreathYawAmplitude = 0.32f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float CameraBreathRollAmplitude = 0.10f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float HipFireCameraBreathScale = 0.55f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float CrouchBreathSwayMultiplier = 0.65f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "4.0"))
	float MovingBreathSwayMultiplier = 1.65f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|HoldBreath", meta = (ClampMin = "0.5", ClampMax = "15.0"))
	float MaxHoldBreathDuration = 4.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|HoldBreath", meta = (ClampMin = "0.1", ClampMax = "10.0"))
	float HoldBreathRecoveryRate = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|HoldBreath", meta = (ClampMin = "0.1", ClampMax = "10.0"))
	float MinHoldBreathStartDuration = 0.8f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|HoldBreath", meta = (ClampMin = "0.1", ClampMax = "10.0"))
	float BreathExhaustedRecoveryDuration = 1.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|HoldBreath", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float ExhaustedBreathSwayBonus = 1.35f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|HoldBreath", meta = (ClampMin = "0.5", ClampMax = "10.0"))
	float ExhaustedBreathCalmDownDuration = 2.2f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|HoldBreath", meta = (ClampMin = "-15.0", ClampMax = "0.0"))
	float HoldBreathFieldOfViewOffset = -3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|HoldBreath", meta = (ClampMin = "1.0"))
	float HoldBreathInterpSpeed = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float CameraWalkBobVertical = 0.42f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float CameraWalkBobHorizontal = 0.24f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float CameraWalkBobPitch = 0.15f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float CameraWalkBobRoll = 0.20f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float CameraSprintBobVertical = 0.90f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float CameraSprintBobHorizontal = 0.55f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float CameraSprintBobPitch = 0.32f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|Sway", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float CameraSprintBobRoll = 0.45f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float WeaponIdleBreathVertical = 0.22f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float WeaponIdleBreathHorizontal = 0.10f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "5.0"))
	float WeaponIdleBreathPitch = 0.22f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponWalkBobHorizontal = 1.35f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponWalkBobVertical = 0.95f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponWalkBobForward = 0.35f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponWalkBobRoll = 1.15f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponWalkBobPitch = 0.75f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponWalkBobYaw = 0.70f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponSprintBobHorizontal = 2.50f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponSprintBobVertical = 1.75f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponSprintBobForward = 0.80f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponSprintBobRoll = 2.20f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponSprintBobPitch = 1.45f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponSprintBobYaw = 1.65f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponLookSwayLocationMax = 1.45f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponLookSwayRotationMax = 2.60f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "1.0"))
	float WeaponLookSwayInterpSpeed = 10.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponStrafeRollAngle = 1.60f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponAirVerticalOffsetMax = 1.35f;

	UPROPERTY(EditDefaultsOnly, Category = "Camera|WeaponBob", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponAirPitchAngleMax = 1.80f;

	UPROPERTY(Transient)
	TSubclassOf<UAnimInstance> CachedDefaultFirstPersonAnimClass;

	UPROPERTY(Transient)
	TSubclassOf<UAnimInstance> CachedDefaultThirdPersonAnimClass;

	TWeakObjectPtr<AMyWeapon> PreviousEquippedWeapon;
	bool bIsRefreshingEquipmentAnimation = false;

	bool bWantsToPrimaryAttack = false;
	bool bWantsToAim = false;
	bool bWantsToHoldBreath = false;
	bool bAimingTagApplied = false;
	bool bBreathExhaustedTagApplied = false;
	float CurrentAimAlpha = 0.0f;
	float CurrentHoldBreathFocusAlpha = 0.0f;
	float CurrentBreathRemaining = 4.0f;
	float CurrentExhaustionPenaltyAlpha = 0.0f;
	float CurrentSprintCameraAlpha = 0.0f;
	float CurrentSlideCameraAlpha = 0.0f;
	float CurrentGrenadeThrowCameraAlpha = 0.0f;
	float CurrentGrenadeThrowWhipAlpha = 0.0f;
	bool bHasGrenadeThrowBoneBaseline = false;
	FVector ThrowBaselineHeadFromPelvisChar = FVector::ZeroVector;
	FRotator ThrowBaselineAnimEyeCharRot = FRotator::ZeroRotator;
	FVector ThrowLowestHandFromChestChar = FVector::ZeroVector;
	float CurrentFirstPersonCrouchOffsetZ = 0.0f;

	double BreathSwayTime = 0.0;
	float LocomotionBobTime = 0.0f;
	float CurrentMoveBobAlpha = 0.0f;
	float CurrentSprintBobRatio = 0.0f;
	float CurrentBreathSwayScale = 1.0f;
	FVector2D CurrentLookSway = FVector2D::ZeroVector;
	float CurrentStrafeSwayRatio = 0.0f;
	float CurrentVerticalSwayRatio = 0.0f;
	FRotator PreviousSwayControlRotation = FRotator::ZeroRotator;
	bool bHasPreviousSwayControlRotation = false;
	uint64 LastViewSwayUpdateFrame = 0;

	FVector2D PendingRecoilKick = FVector2D::ZeroVector;
	FVector2D RecoverableRecoilOffset = FVector2D::ZeroVector;
	float CurrentWeaponRecoilKickback = 0.0f;
	float CurrentWeaponRecoilPitch = 0.0f;
	float CurrentWeaponRecoilRoll = 0.0f;
	float TimeSinceLastRecoilShot = 99.0f;
	float ActiveRecoilRecoveryDelay = 0.14f;
	float ActiveRecoilKickInterpSpeed = 28.0f;
	float ActiveRecoilRecoveryInterpSpeed = 10.0f;

	FName BufferedUnarmedAttackSectionName = NAME_None;
	int32 BufferedUnarmedAttackMontageInstanceID = INDEX_NONE;
	bool bHealthInitialized = false;

	TWeakObjectPtr<UMyHealthAttributeSet> BoundHealthAttributeSet;
	FDelegateHandle OutOfHealthDelegateHandle;
	FTimerHandle DeathRagdollTimerHandle;
	FTimerHandle DeathSettleCheckTimerHandle;
	FVector LastDeathHitDirection = FVector::ZeroVector;
	FVector DeathCameraStartLocation = FVector::ZeroVector;
	FVector CurrentDeathCameraLocation = FVector::ZeroVector;
	FQuat DeathCameraStartQuat = FQuat::Identity;
	FQuat DeathInitialHeadEyeWorldQuat = FQuat::Identity;
	FQuat CurrentDeathCameraQuat = FQuat::Identity;
	float CurrentDeathCameraFOV = 90.0f;
	float DeathCameraElapsedSeconds = 0.0f;
	float ServerRagdollElapsedSeconds = 0.0f;
	float ServerRagdollStillAccumulatedSeconds = 0.0f;
	bool bLocalDeathPresentationStarted = false;
	bool bHasDeathCameraHeadBaseline = false;
	bool bDeathRagdollActive = false;
	bool bDeathRagdollSettled = false;
	bool bServerRespawnRequested = false;
};
