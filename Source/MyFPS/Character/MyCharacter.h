#pragma once

#include "GameFramework/Character.h"
#include "AbilitySystemInterface.h"
#include "GenericTeamAgentInterface.h"
#include "MyCharacter.generated.h"

class AMyWeapon;
class UAbilitySystemComponent;
class UAnimInstance;
class UMyCharacterMovementComponent;
class UMyHealthAttributeSet;
class USkeletalMeshComponent;

UENUM(BlueprintType)
enum class EMyTeamId : uint8
{
	FreeForAll = 0 UMETA(DisplayName = "Free For All"),
	TeamA = 1 UMETA(DisplayName = "Team A (Player / Ally)"),
	TeamB = 2 UMETA(DisplayName = "Team B (Enemy)"),
	TeamC = 3 UMETA(DisplayName = "Team C"),
	Neutral = 255 UMETA(DisplayName = "Neutral")
};

UCLASS(Abstract)
class MYFPS_API AMyCharacter : public ACharacter, public IAbilitySystemInterface, public IGenericTeamAgentInterface
{
	GENERATED_BODY()

public:
	explicit AMyCharacter(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;
	virtual void OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust) override;

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return nullptr; }
	virtual USkeletalMeshComponent* GetFirstPersonMesh() const { return nullptr; }
	virtual bool HasInfiniteReserveAmmo() const { return false; }
	virtual bool IsDamageInvulnerable() const { return false; }
	virtual void NotifyDamagedByActor(AActor* InInstigatorActor, float InDamageAmount) {}

	UMyCharacterMovementComponent* GetMyCharacterMovement() const;
	const UMyHealthAttributeSet* GetHealthAttributeSet() const;

	EMyTeamId GetTeamId() const { return static_cast<EMyTeamId>(ReplicatedTeamId); }
	void SetTeamId(EMyTeamId InTeamId);

	virtual void SetGenericTeamId(const FGenericTeamId& InTeamID) override;
	virtual FGenericTeamId GetGenericTeamId() const override { return FGenericTeamId(ReplicatedTeamId); }
	virtual ETeamAttitude::Type GetTeamAttitudeTowards(const AActor& Other) const override;

	static ETeamAttitude::Type EvaluateAttitudeBetweenTeams(FGenericTeamId InTeamA, FGenericTeamId InTeamB);
	static ETeamAttitude::Type EvaluateAttitudeBetweenActors(const AActor* InActorA, const AActor* InActorB);

	float GetHealth() const;
	float GetMaxHealth() const;
	bool IsAlive() const { return bIsDead == false && GetHealth() > 0.0f; }

	bool IsSprinting() const;
	bool IsReplicatedSprinting() const { return bReplicatedIsSprinting; }
	void SetReplicatedIsSprinting(bool bInSprinting);

	UFUNCTION(BlueprintPure, Category = "Movement")
	bool IsSliding() const;
	bool IsReplicatedSliding() const { return bReplicatedIsSliding; }
	void SetReplicatedIsSliding(bool bInSliding);

protected:
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	void RefreshPerceptionStimuliRegistration();
	void InitializeHealthAttributes(UAbilitySystemComponent* InAbilitySystemComponent, float InOverrideMaxHealth = -1.0f);
	static void ApplyEquippedAnimInstanceFlag(UAnimInstance* InAnimInstance, bool bInEquipped);
	void RefreshThirdPersonWeaponAnimLayer(AMyWeapon* InEquippedWeapon, TSubclassOf<UAnimInstance> InFallbackAnimClass, bool bInPlayEquipMontage);

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Health", meta = (ClampMin = "1.0"))
	float DefaultMaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, Category = "Team")
	EMyTeamId DefaultTeamId = EMyTeamId::FreeForAll;

	UPROPERTY(Replicated)
	uint8 ReplicatedTeamId = static_cast<uint8>(EMyTeamId::FreeForAll);

	UPROPERTY(Replicated)
	bool bIsDead = false;

private:
	UPROPERTY(Replicated)
	bool bReplicatedIsSprinting = false;

	UPROPERTY(Replicated)
	bool bReplicatedIsSliding = false;
};
