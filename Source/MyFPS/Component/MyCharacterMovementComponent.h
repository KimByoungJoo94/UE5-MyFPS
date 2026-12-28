#pragma once

#include "GameFramework/CharacterMovementComponent.h"
#include "MyCharacterMovementComponent.generated.h"

UCLASS()
class MYFPS_API UMyCharacterMovementComponent : public UCharacterMovementComponent
{
	GENERATED_BODY()

public:
	explicit UMyCharacterMovementComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	void SetSprintRequested(bool bInRequested);
	void ToggleSprintRequested();
	void ResetMovementState();
	bool WantsToSprint() const { return bWantsToSprint; }
	bool IsSprinting() const;
	bool CanSprintInCurrentState() const;
	float GetMaxSprintSpeed() const { return MaxSprintSpeed; }

	bool CanStartSlide() const;
	bool TryStartSlide();
	void CancelSlide();

	UFUNCTION(BlueprintPure, Category = "Movement")
	bool IsSliding() const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	virtual void UpdateCharacterStateBeforeMovement(float DeltaSeconds) override;
	virtual void CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration) override;
	virtual float GetMaxSpeed() const override;
	virtual FNetworkPredictionData_Client* GetPredictionData_Client() const override;

protected:
	virtual void UpdateFromCompressedFlags(uint8 Flags) override;
	virtual void OnMovementUpdated(float DeltaSeconds, const FVector& OldLocation, const FVector& OldVelocity) override;

private:
	bool HasSprintBlockingState() const;
	bool IsAlignedWithSprintDirection(const FVector& InDirectionVector) const;
	void SyncMovementGameplayState();

public:
	uint8 bWantsToSprint : 1;
	uint8 bWantsToSlide : 1;

protected:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Walking", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float MaxSprintSpeed = 620.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Walking", meta = (ClampMin = "-1.0", ClampMax = "1.0"))
	float SprintForwardDotThreshold = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Character Movement: Walking", meta = (ClampMin = "0.0"))
	float SprintToggleGraceDuration = 0.2f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Slide", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float MinSlideEntrySpeed = 450.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Slide", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float SlideInitialSpeed = 820.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Slide", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float SlideMinContinueSpeed = 200.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Slide", meta = (ClampMin = "0.0", UIMin = "0.0"))
	float SlideBrakingDeceleration = 680.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Slide", meta = (ClampMin = "0.1"))
	float SlideMaxDuration = 0.9f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character Movement: Slide", meta = (ClampMin = "0.0"))
	float SlideCooldownDuration = 0.35f;

private:
	FVector SlideDirection = FVector::ZeroVector;
	float SprintToggleGraceRemaining = 0.0f;
	float SlideElapsedTime = 0.0f;
	float SlideCooldownRemaining = 0.0f;
	bool bIsSliding = false;
	bool bSprintingTagApplied = false;
	bool bCrouchingTagApplied = false;
	bool bSlidingTagApplied = false;
};
