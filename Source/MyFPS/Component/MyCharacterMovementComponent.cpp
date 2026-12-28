#include "Component/MyCharacterMovementComponent.h"

#include "AbilitySystemComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"

#include "Character/MyCharacter.h"
#include "Common/MyGameplayTags.h"

namespace
{
	class FSavedMove_MyCharacter final : public FSavedMove_Character
	{
	public:
		using Super = FSavedMove_Character;

		uint8 bSavedWantsToSprint : 1;
		uint8 bSavedWantsToSlide : 1;

		FSavedMove_MyCharacter()
			: bSavedWantsToSprint(false)
			, bSavedWantsToSlide(false)
		{
		}

		virtual void Clear() override
		{
			Super::Clear();
			bSavedWantsToSprint = false;
			bSavedWantsToSlide = false;
		}

		virtual uint8 GetCompressedFlags() const override
		{
			uint8 Result = Super::GetCompressedFlags();
			if (bSavedWantsToSprint)
			{
				Result |= FLAG_Custom_0;
			}
			if (bSavedWantsToSlide)
			{
				Result |= FLAG_Custom_1;
			}
			return Result;
		}

		virtual bool CanCombineWith(const FSavedMovePtr& NewMove, ACharacter* InCharacter, float MaxDelta) const override
		{
			const FSavedMove_MyCharacter* NewMyMove = static_cast<const FSavedMove_MyCharacter*>(NewMove.Get());
			if (NewMyMove &&
				(bSavedWantsToSprint != NewMyMove->bSavedWantsToSprint ||
				 bSavedWantsToSlide != NewMyMove->bSavedWantsToSlide))
			{
				return false;
			}

			return Super::CanCombineWith(NewMove, InCharacter, MaxDelta);
		}

		virtual void SetMoveFor(ACharacter* C, float InDeltaTime, FVector const& NewAccel,
			FNetworkPredictionData_Client_Character& ClientData) override
		{
			Super::SetMoveFor(C, InDeltaTime, NewAccel, ClientData);

			if (const UMyCharacterMovementComponent* MyMoveComp = C ? Cast<UMyCharacterMovementComponent>(C->GetCharacterMovement()) : nullptr)
			{
				bSavedWantsToSprint = MyMoveComp->bWantsToSprint;
				bSavedWantsToSlide = MyMoveComp->bWantsToSlide;
			}
		}

		virtual void PrepMoveFor(ACharacter* C) override
		{
			Super::PrepMoveFor(C);

			if (UMyCharacterMovementComponent* MyMoveComp = C ? Cast<UMyCharacterMovementComponent>(C->GetCharacterMovement()) : nullptr)
			{
				MyMoveComp->bWantsToSprint = bSavedWantsToSprint;
				MyMoveComp->bWantsToSlide = bSavedWantsToSlide;
			}
		}
	};

	class FNetworkPredictionData_Client_MyCharacter final : public FNetworkPredictionData_Client_Character
	{
	public:
		using Super = FNetworkPredictionData_Client_Character;

		explicit FNetworkPredictionData_Client_MyCharacter(const UCharacterMovementComponent& ClientMovement)
			: Super(ClientMovement)
		{
		}

		virtual FSavedMovePtr AllocateNewMove() override
		{
			return MakeShared<FSavedMove_MyCharacter>();
		}
	};
}

UMyCharacterMovementComponent::UMyCharacterMovementComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, bWantsToSprint(false)
	, bWantsToSlide(false)
{
	MaxWalkSpeed = 300.0f;
	MaxWalkSpeedCrouched = 180.0f;
	NavAgentProps.bCanCrouch = true;
	bCanWalkOffLedgesWhenCrouching = true;
	SetCrouchedHalfHeight(58.0f);
}

void UMyCharacterMovementComponent::SetSprintRequested(bool bInRequested)
{
	if (bInRequested)
	{
		if (HasSprintBlockingState())
		{
			return;
		}

		bWantsToSprint = true;
		SprintToggleGraceRemaining = SprintToggleGraceDuration;
	}
	else
	{
		bWantsToSprint = false;
		SprintToggleGraceRemaining = 0.0f;
	}
}

void UMyCharacterMovementComponent::ToggleSprintRequested()
{
	SetSprintRequested(!bWantsToSprint);
}

void UMyCharacterMovementComponent::ResetMovementState()
{
	bWantsToSprint = false;
	bWantsToCrouch = false;
	bWantsToSlide = false;
	bIsSliding = false;
	SlideDirection = FVector::ZeroVector;
	SlideElapsedTime = 0.0f;
	SlideCooldownRemaining = 0.0f;
	SprintToggleGraceRemaining = 0.0f;
	SyncMovementGameplayState();
}

bool UMyCharacterMovementComponent::IsSprinting() const
{
	if (PawnOwner && PawnOwner->GetLocalRole() == ROLE_SimulatedProxy)
	{
		if (const AMyCharacter* MyCharacter = Cast<AMyCharacter>(PawnOwner))
		{
			return MyCharacter->IsReplicatedSprinting();
		}

		return false;
	}

	return bWantsToSprint && CanSprintInCurrentState();
}

bool UMyCharacterMovementComponent::CanSprintInCurrentState() const
{
	if (PawnOwner == nullptr || UpdatedComponent == nullptr)
	{
		return false;
	}

	if (IsMovingOnGround() == false && IsFalling() == false)
	{
		return false;
	}

	if (IsCrouching() || bIsSliding)
	{
		return false;
	}

	if (HasSprintBlockingState())
	{
		return false;
	}

	return IsAlignedWithSprintDirection(Acceleration);
}

bool UMyCharacterMovementComponent::CanStartSlide() const
{
	if (PawnOwner == nullptr || UpdatedComponent == nullptr)
	{
		return false;
	}

	if (IsMovingOnGround() == false || IsCrouching() || bIsSliding || SlideCooldownRemaining > 0.0f)
	{
		return false;
	}

	const AMyCharacter* MyCharacter = Cast<AMyCharacter>(PawnOwner);
	if (MyCharacter && MyCharacter->IsAlive() == false)
	{
		return false;
	}

	return Velocity.SizeSquared2D() >= FMath::Square(MinSlideEntrySpeed);
}

bool UMyCharacterMovementComponent::TryStartSlide()
{
	if (CanStartSlide() == false)
	{
		return false;
	}

	bWantsToSprint = false;
	SprintToggleGraceRemaining = 0.0f;
	bWantsToSlide = true;
	return true;
}

void UMyCharacterMovementComponent::CancelSlide()
{
	if (bIsSliding)
	{
		bIsSliding = false;
		SlideElapsedTime = 0.0f;
		SlideCooldownRemaining = SlideCooldownDuration;
	}

	bWantsToSlide = false;
}

bool UMyCharacterMovementComponent::IsSliding() const
{
	if (PawnOwner && PawnOwner->GetLocalRole() == ROLE_SimulatedProxy)
	{
		if (const AMyCharacter* MyCharacter = Cast<AMyCharacter>(PawnOwner))
		{
			return MyCharacter->IsReplicatedSliding();
		}

		return false;
	}

	return bIsSliding;
}

void UMyCharacterMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	if (PawnOwner && PawnOwner->IsLocallyControlled() && bWantsToSprint)
	{
		if (HasSprintBlockingState())
		{
			bWantsToSprint = false;
			SprintToggleGraceRemaining = 0.0f;
		}
		else if (IsCrouching() == false && bIsSliding == false && IsAlignedWithSprintDirection(PawnOwner->GetPendingMovementInputVector()))
		{
			SprintToggleGraceRemaining = 0.0f;
		}
		else
		{
			SprintToggleGraceRemaining = FMath::Max(0.0f, SprintToggleGraceRemaining - DeltaTime);
			if (SprintToggleGraceRemaining <= 0.0f)
			{
				bWantsToSprint = false;
			}
		}
	}

	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UMyCharacterMovementComponent::UpdateCharacterStateBeforeMovement(float DeltaSeconds)
{
	Super::UpdateCharacterStateBeforeMovement(DeltaSeconds);

	if (PawnOwner == nullptr || PawnOwner->GetLocalRole() == ROLE_SimulatedProxy)
	{
		return;
	}

	SlideCooldownRemaining = FMath::Max(0.0f, SlideCooldownRemaining - DeltaSeconds);

	const AMyCharacter* MyCharacter = Cast<AMyCharacter>(PawnOwner);
	const bool bCharacterAlive = (MyCharacter == nullptr) || MyCharacter->IsAlive();

	if (bWantsToSlide && bIsSliding == false)
	{
		if (bCharacterAlive &&
			IsMovingOnGround() &&
			IsCrouching() &&
			SlideCooldownRemaining <= 0.0f &&
			Velocity.SizeSquared2D() >= FMath::Square(MinSlideEntrySpeed))
		{
			SlideDirection = Velocity.GetSafeNormal2D();
			if (SlideDirection.IsNearlyZero())
			{
				SlideDirection = PawnOwner->GetActorForwardVector().GetSafeNormal2D();
			}

			bIsSliding = true;
			SlideElapsedTime = 0.0f;

			const float EntrySpeed = FMath::Max(Velocity.Size2D(), SlideInitialSpeed);
			Velocity.X = SlideDirection.X * EntrySpeed;
			Velocity.Y = SlideDirection.Y * EntrySpeed;
		}
		else if (PawnOwner->IsLocallyControlled())
		{
			bWantsToSlide = false;
		}
	}

	if (bIsSliding)
	{
		SlideElapsedTime += DeltaSeconds;

		const bool bShouldEndSlide =
			bCharacterAlive == false ||
			bWantsToSlide == false ||
			bWantsToCrouch == false ||
			IsCrouching() == false ||
			IsMovingOnGround() == false ||
			SlideElapsedTime >= SlideMaxDuration ||
			Velocity.SizeSquared2D() < FMath::Square(SlideMinContinueSpeed);

		if (bShouldEndSlide)
		{
			bIsSliding = false;
			bWantsToSlide = false;
			SlideElapsedTime = 0.0f;
			SlideCooldownRemaining = SlideCooldownDuration;
		}
	}
}

void UMyCharacterMovementComponent::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
	if (bIsSliding && IsMovingOnGround())
	{
		const float CurrentHorizontalSpeed = Velocity.Size2D();
		const float NewHorizontalSpeed = FMath::Max(0.0f, CurrentHorizontalSpeed - (SlideBrakingDeceleration * DeltaTime));
		Velocity.X = SlideDirection.X * NewHorizontalSpeed;
		Velocity.Y = SlideDirection.Y * NewHorizontalSpeed;
		return;
	}

	Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
}

float UMyCharacterMovementComponent::GetMaxSpeed() const
{
	if (MovementMode == MOVE_Walking || MovementMode == MOVE_NavWalking)
	{
		if (bIsSliding)
		{
			return SlideInitialSpeed;
		}

		if (IsCrouching() == false && IsSprinting())
		{
			return MaxSprintSpeed;
		}
	}

	return Super::GetMaxSpeed();
}

FNetworkPredictionData_Client* UMyCharacterMovementComponent::GetPredictionData_Client() const
{
	if (ClientPredictionData == nullptr)
	{
		UMyCharacterMovementComponent* MutableThis = const_cast<UMyCharacterMovementComponent*>(this);
		MutableThis->ClientPredictionData = new FNetworkPredictionData_Client_MyCharacter(*this);
	}

	return ClientPredictionData;
}

void UMyCharacterMovementComponent::UpdateFromCompressedFlags(uint8 Flags)
{
	Super::UpdateFromCompressedFlags(Flags);

	bWantsToSprint = (Flags & FSavedMove_Character::FLAG_Custom_0) != 0;
	bWantsToSlide = (Flags & FSavedMove_Character::FLAG_Custom_1) != 0;
}

void UMyCharacterMovementComponent::OnMovementUpdated(float DeltaSeconds, const FVector& OldLocation, const FVector& OldVelocity)
{
	Super::OnMovementUpdated(DeltaSeconds, OldLocation, OldVelocity);

	SyncMovementGameplayState();
}

bool UMyCharacterMovementComponent::HasSprintBlockingState() const
{
	if (bWantsToCrouch || bWantsToSlide)
	{
		return true;
	}

	const AMyCharacter* MyCharacter = Cast<AMyCharacter>(PawnOwner);
	if (MyCharacter == nullptr)
	{
		return false;
	}

	if (MyCharacter->IsAlive() == false)
	{
		return true;
	}

	if (const UAbilitySystemComponent* AbilitySystemComponent = MyCharacter->GetAbilitySystemComponent())
	{
		if (AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Aiming) ||
			AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Firing) ||
			AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Reloading))
		{
			return true;
		}
	}

	return false;
}

bool UMyCharacterMovementComponent::IsAlignedWithSprintDirection(const FVector& InDirectionVector) const
{
	if (PawnOwner == nullptr)
	{
		return false;
	}

	const FVector HorizontalDirection(InDirectionVector.X, InDirectionVector.Y, 0.0f);
	if (HorizontalDirection.SizeSquared() <= KINDA_SMALL_NUMBER)
	{
		return false;
	}

	const FVector ForwardVector = PawnOwner->GetActorForwardVector().GetSafeNormal2D();
	if (ForwardVector.IsNearlyZero())
	{
		return false;
	}

	const float ForwardDot = FVector::DotProduct(HorizontalDirection.GetSafeNormal(), ForwardVector);
	return ForwardDot >= SprintForwardDotThreshold;
}

void UMyCharacterMovementComponent::SyncMovementGameplayState()
{
	AMyCharacter* MyCharacter = Cast<AMyCharacter>(PawnOwner);
	if (MyCharacter == nullptr)
	{
		return;
	}

	const bool bCurrentlySprinting = bWantsToSprint && CanSprintInCurrentState();
	const bool bCurrentlySliding = bIsSliding;
	const bool bCurrentlyCrouching = IsCrouching() && (bCurrentlySliding == false);

	if (PawnOwner->HasAuthority())
	{
		MyCharacter->SetReplicatedIsSprinting(bCurrentlySprinting);
		MyCharacter->SetReplicatedIsSliding(bCurrentlySliding);
	}

	UAbilitySystemComponent* AbilitySystemComponent = MyCharacter->GetAbilitySystemComponent();
	if (bSprintingTagApplied != bCurrentlySprinting)
	{
		if (AbilitySystemComponent)
		{
			if (bCurrentlySprinting)
			{
				AbilitySystemComponent->AddLooseGameplayTag(MyGameplayTags::State_Movement_Sprinting);
			}
			else
			{
				AbilitySystemComponent->RemoveLooseGameplayTag(MyGameplayTags::State_Movement_Sprinting);
			}

			bSprintingTagApplied = bCurrentlySprinting;
		}
		else if (bCurrentlySprinting == false)
		{
			bSprintingTagApplied = false;
		}
	}

	if (bCrouchingTagApplied != bCurrentlyCrouching)
	{
		if (AbilitySystemComponent)
		{
			if (bCurrentlyCrouching)
			{
				AbilitySystemComponent->AddLooseGameplayTag(MyGameplayTags::State_Movement_Crouching);
			}
			else
			{
				AbilitySystemComponent->RemoveLooseGameplayTag(MyGameplayTags::State_Movement_Crouching);
			}

			bCrouchingTagApplied = bCurrentlyCrouching;
		}
		else if (bCurrentlyCrouching == false)
		{
			bCrouchingTagApplied = false;
		}
	}

	if (bSlidingTagApplied != bCurrentlySliding)
	{
		if (AbilitySystemComponent)
		{
			if (bCurrentlySliding)
			{
				AbilitySystemComponent->AddLooseGameplayTag(MyGameplayTags::State_Movement_Sliding);
			}
			else
			{
				AbilitySystemComponent->RemoveLooseGameplayTag(MyGameplayTags::State_Movement_Sliding);
			}

			bSlidingTagApplied = bCurrentlySliding;
		}
		else if (bCurrentlySliding == false)
		{
			bSlidingTagApplied = false;
		}
	}
}
