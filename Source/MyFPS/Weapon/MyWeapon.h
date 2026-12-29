#pragma once

#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "GameplayTagContainer.h"
#include "MyWeapon.generated.h"

class ACharacter;
class UAbilitySystemComponent;
class UAnimInstance;
class UAnimMontage;
class UGameplayAbility;
class UGameplayEffect;
class USceneComponent;
class USkeletalMeshComponent;
class USoundBase;
struct FMyItemTableRowData;
struct FMyWeaponAnimSet;
struct FMyWeaponAttackTableRowData;
struct FMyWeaponRecoilTableRowData;

UENUM(BlueprintType)
enum class EMyWeaponFireMode : uint8
{
	Single UMETA(DisplayName = "Single"),
	Auto UMETA(DisplayName = "Auto")
};

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnWeaponAmmoChanged, int32 /*InCurrentAmmo*/, int32 /*InMaxAmmo*/);
DECLARE_MULTICAST_DELEGATE_OneParam(FOnWeaponFireModeChanged, EMyWeaponFireMode /*InFireMode*/);

UCLASS()
class MYFPS_API AMyWeapon : public AActor
{
	GENERATED_BODY()

public:
	AMyWeapon();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnRep_Owner() override;

	USkeletalMeshComponent* GetFirstPersonMeshComponent() const { return FirstPersonMeshComponent; }
	USkeletalMeshComponent* GetThirdPersonMeshComponent() const { return ThirdPersonMeshComponent; }
	USkeletalMeshComponent* GetWeaponMeshComponent() const { return ThirdPersonMeshComponent; }

	const FGameplayTag& GetWeaponTypeTag() const { return WeaponTypeTag; }
	FName GetItemRowName() const { return ItemRowName; }
	void InitializeItemRowName(FName InItemRowName);
	FName GetOverrideAttackRowName() const { return OverrideAttackRowName; }
	void SetOverrideAttackRowName(FName InAttackRowName);
	FName ResolveWeaponAttackRowName() const;
	const FMyWeaponAttackTableRowData* ResolveWeaponAttackData() const;
	FName GetOverrideRecoilRowName() const { return OverrideRecoilRowName; }
	void SetOverrideRecoilRowName(FName InRecoilRowName);
	FName ResolveWeaponRecoilRowName(const UAbilitySystemComponent* InAbilitySystemComponent) const;
	const FMyWeaponRecoilTableRowData* ResolveWeaponRecoilData(const UAbilitySystemComponent* InAbilitySystemComponent) const;
	const FText& GetWeaponDisplayName() const { return WeaponDisplayName; }
	FName GetFirstPersonEquipSocketName() const { return FirstPersonEquipSocketName; }
	FName GetEquipSocketName() const { return EquipSocketName; }
	const FTransform& GetFirstPersonEquipRelativeTransform() const { return FirstPersonEquipRelativeTransform; }
	const FTransform& GetEquipRelativeTransform() const { return EquipRelativeTransform; }
	FVector GetMuzzleLocation() const;

	FName GetAimSightSocketName() const { return AimSightSocketName; }
	float GetAimFieldOfView() const { return AimFieldOfView; }
	float GetAimFirstPersonFieldOfView() const { return AimFirstPersonFieldOfView; }
	float GetAimInterpSpeed() const { return AimInterpSpeed; }
	bool TryGetFirstPersonAimTransform(FTransform& OutTransform) const;
	void SetAimVisualAlpha(float InAimAlpha);

	bool AttachMeshesToCharacter(ACharacter* InCharacter);
	void DetachMeshesFromCharacter();

	int32 GetCurrentAmmo() const { return CurrentAmmo; }
	int32 GetMaxMagazineAmmo() const { return MaxMagazineAmmo; }
	int32 GetMissingAmmoCount() const { return FMath::Max(0, MaxMagazineAmmo - CurrentAmmo); }
	bool HasAmmo() const { return CurrentAmmo > 0; }
	bool NeedsReload() const { return CurrentAmmo < MaxMagazineAmmo; }

	float GetBaseDamage() const;
	float GetMaxRange() const;
	float GetFireInterval() const { return FireInterval; }

	const TArray<EMyWeaponFireMode>& GetSupportedFireModeArray() const { return SupportedFireModeArray; }
	EMyWeaponFireMode GetCurrentFireMode() const { return CurrentFireMode; }
	EMyWeaponFireMode GetDefaultFireMode() const;
	bool IsAutomaticFireMode() const { return CurrentFireMode == EMyWeaponFireMode::Auto; }
	bool CanCycleFireMode() const { return SupportedFireModeArray.Num() > 1; }
	bool SupportsFireMode(EMyWeaponFireMode InFireMode) const { return SupportedFireModeArray.Contains(InFireMode); }
	void InitializeFireMode(EMyWeaponFireMode InFireMode);
	bool CycleFireMode();

	TSubclassOf<UGameplayAbility> GetFireAbilityClass() const { return FireAbilityClass; }
	TSubclassOf<UGameplayAbility> GetReloadAbilityClass() const { return ReloadAbilityClass; }
	TSubclassOf<UGameplayEffect> GetDamageGameplayEffectClass() const { return DamageGameplayEffectClass; }

	const FMyWeaponAnimSet* ResolveWeaponAnimSet() const;
	TSubclassOf<UAnimInstance> GetFirstPersonAnimInstanceClass() const;
	TSubclassOf<UAnimInstance> GetThirdPersonAnimInstanceClass() const;
	UAnimMontage* GetFirstPersonEquipMontage() const;
	UAnimMontage* GetThirdPersonEquipMontage() const;
	UAnimMontage* GetFirstPersonFireMontage() const;
	UAnimMontage* GetCharacterFireMontage() const;
	UAnimMontage* GetFirstPersonReloadMontage() const;
	UAnimMontage* GetCharacterReloadMontage() const;
	float GetEquipDuration() const;
	float GetReloadDuration() const;

	bool ConsumeAmmo(int32 InAmount = 1);
	int32 AddAmmo(int32 InAmount);
	void InitializeAmmo(int32 InAmmo);
	void RefillMagazine();

	void PlayFireFXLocal(FName InAttackRowName, const TArray<FVector>& InImpactPointArray) const;

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayFireFX(FName InAttackRowName, const TArray<FVector_NetQuantize>& InImpactPointArray);

public:
	FOnWeaponAmmoChanged OnAmmoChanged;
	FOnWeaponFireModeChanged OnFireModeChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnRep_CurrentAmmo();

	UFUNCTION()
	void OnRep_CurrentFireMode();

	const FMyItemTableRowData* FindMatchingWeaponItemRowData() const;
	USkeletalMeshComponent* ResolveActiveMuzzleMeshComponent(bool& OutIsFirstPerson) const;

private:
	UPROPERTY(VisibleAnywhere, Category = "Weapon")
	TObjectPtr<USceneComponent> RootSceneComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> FirstPersonMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> ThirdPersonMeshComponent;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (Categories = "Weapon.Type", AllowPrivateAccess = "true"))
	FGameplayTag WeaponTypeTag;

	UPROPERTY(Replicated, VisibleInstanceOnly, Category = "Weapon")
	FName ItemRowName = NAME_None;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Combat")
	FName DefaultAttackRowName = NAME_None;

	UPROPERTY(Replicated, VisibleInstanceOnly, Category = "Weapon|Combat")
	FName OverrideAttackRowName = NAME_None;

	UPROPERTY(Replicated, VisibleInstanceOnly, Category = "Weapon|Combat")
	FName OverrideRecoilRowName = NAME_None;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	FText WeaponDisplayName;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Equipment")
	FName FirstPersonEquipSocketName = FName(TEXT("HandGrip_R"));

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Equipment")
	FTransform FirstPersonEquipRelativeTransform = FTransform::Identity;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Equipment")
	FName EquipSocketName = FName(TEXT("HandGrip_R"));

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Equipment")
	FTransform EquipRelativeTransform = FTransform::Identity;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Combat")
	FName MuzzleSocketName = FName(TEXT("Muzzle"));

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Aim")
	FName AimSightSocketName = FName(TEXT("ADS"));

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Aim", meta = (ClampMin = "20.0", ClampMax = "120.0"))
	float AimFieldOfView = 70.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Aim", meta = (ClampMin = "20.0", ClampMax = "120.0"))
	float AimFirstPersonFieldOfView = 58.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Aim", meta = (ClampMin = "1.0"))
	float AimInterpSpeed = 14.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Ammo", meta = (ClampMin = "1"))
	int32 MaxMagazineAmmo = 12;

	UPROPERTY(ReplicatedUsing = OnRep_CurrentAmmo, VisibleInstanceOnly, Category = "Weapon|Ammo")
	int32 CurrentAmmo = 12;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Combat", meta = (ClampMin = "0.0"))
	float BaseDamage = 20.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Combat", meta = (ClampMin = "100.0"))
	float MaxRange = 10000.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Combat", meta = (ClampMin = "0.05"))
	float FireInterval = 0.25f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Combat", meta = (AllowPrivateAccess = "true"))
	TArray<EMyWeaponFireMode> SupportedFireModeArray = { EMyWeaponFireMode::Single };

	UPROPERTY(ReplicatedUsing = OnRep_CurrentFireMode, VisibleInstanceOnly, Category = "Weapon|Combat")
	EMyWeaponFireMode CurrentFireMode = EMyWeaponFireMode::Single;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Ability")
	TSubclassOf<UGameplayAbility> FireAbilityClass;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Ability")
	TSubclassOf<UGameplayAbility> ReloadAbilityClass;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Effect")
	TSubclassOf<UGameplayEffect> DamageGameplayEffectClass;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> FireSound;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Debug")
	bool bDrawDebugTrace = false;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Debug", meta = (ClampMin = "0.0"))
	float DebugTraceDuration = 1.0f;

	bool bAmmoInitialized = false;
	bool bFireModeInitialized = false;
	float LastAimVisualAlpha = -1.0f;
};
