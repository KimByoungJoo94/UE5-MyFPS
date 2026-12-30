#pragma once

#include "Character/MyCharacter.h"
#include "MyNPC.generated.h"

class AMyWeapon;
class UAbilitySystemComponent;
class UAnimInstance;
class UBehaviorTree;
class UMaterialInstanceDynamic;
class UMyEquipmentComponent;
class UMyHealthAttributeSet;
class UMyInventoryComponent;
struct FMyNPCTableRowData;

UCLASS()
class MYFPS_API AMyNPC : public AMyCharacter
{
	GENERATED_BODY()

public:
	explicit AMyNPC(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override { return AbilitySystemComponent; }
	virtual bool HasInfiniteReserveAmmo() const override { return bInfiniteReserveAmmo; }
	virtual bool IsDamageInvulnerable() const override { return bDamageInvulnerable; }
	virtual void NotifyDamagedByActor(AActor* InInstigatorActor, float InDamageAmount) override;
	virtual void GetActorEyesViewPoint(FVector& OutLocation, FRotator& OutRotation) const override;
	virtual void PossessedBy(AController* NewController) override;

	UMyInventoryComponent* GetInventoryComponent() const { return InventoryComponent; }
	UMyEquipmentComponent* GetEquipmentComponent() const { return EquipmentComponent; }
	AMyWeapon* GetEquippedWeapon() const;

	FName GetNPCRowName() const { return NPCRowName; }
	const FMyNPCTableRowData* ResolveNPCData() const;
	UBehaviorTree* ResolveBehaviorTreeAsset() const;

	float GetPreferredCombatDistance() const;
	int32 RollBurstShotCount() const;
	float GetBurstCooldownSeconds() const;

	bool NeedsWeaponReload() const;
	bool IsReloadingWeapon() const;
	bool TryFireEquippedWeapon();
	bool TryReloadEquippedWeapon();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnRep_NPCRowName();

	UFUNCTION()
	void OnMeshAnimInitialized();

	UFUNCTION(NetMulticast, Reliable)
	void MulticastOnDeath();

	void InitializeNPCAbilitySystem();
	void ApplyNPCRowConfiguration(bool bInServerInitializeGameplay);
	void ApplyNPCVisualAppearance();
	void SpawnDefaultLoadoutFromRow(const FMyNPCTableRowData& InRowData);
	void OnEquipmentEquippedWeaponChanged();
	void OnHealthAttributeSetOutOfHealth(AActor* InInstigator, AActor* InCauser, float InDamageMagnitude);
	void RefreshNPCWeaponAnimation(bool bInPlayEquipMontage);
	FRotator ComputeAimRotationTowardTarget(const FVector& InEyeLocation, bool bInApplySpread) const;

private:
	UPROPERTY(VisibleAnywhere, Category = "Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, Category = "Attributes")
	TObjectPtr<UMyHealthAttributeSet> HealthAttributeSet;

	UPROPERTY(VisibleAnywhere, Category = "Inventory")
	TObjectPtr<UMyInventoryComponent> InventoryComponent;

	UPROPERTY(VisibleAnywhere, Category = "Equipment")
	TObjectPtr<UMyEquipmentComponent> EquipmentComponent;

	UPROPERTY(EditAnywhere, ReplicatedUsing = OnRep_NPCRowName, Category = "NPC")
	FName NPCRowName = FName(TEXT("Enemy_Rifle"));

	UPROPERTY(EditAnywhere, Category = "NPC|Team")
	bool bOverrideTeamId = false;

	UPROPERTY(EditAnywhere, Category = "NPC|Team", meta = (EditCondition = "bOverrideTeamId", EditConditionHides))
	EMyTeamId OverrideTeamId = EMyTeamId::TeamB;

	UPROPERTY(EditDefaultsOnly, Category = "NPC|AI")
	TObjectPtr<UBehaviorTree> FallbackBehaviorTree;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMaterialInstanceDynamic>> DynamicMaterialArray;

	UPROPERTY(Transient)
	TSubclassOf<UAnimInstance> CachedDefaultThirdPersonAnimClass;

	TWeakObjectPtr<AMyWeapon> PreviousEquippedWeapon;
	FDelegateHandle EquippedWeaponChangedHandle;
	FDelegateHandle OutOfHealthHandle;
	FRotator CachedShotAimRotation = FRotator::ZeroRotator;
	float AimErrorHalfAngleDeg = 2.6f;
	bool bUseCachedShotAimRotation = false;
	bool bInfiniteReserveAmmo = true;
	bool bDamageInvulnerable = false;
	bool bLoadoutInitialized = false;
	bool bAbilitySystemInitialized = false;
};
