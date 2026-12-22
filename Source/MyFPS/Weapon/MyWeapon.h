#pragma once

#include "Engine/NetSerialization.h"
#include "GameFramework/Actor.h"
#include "Templates/SubclassOf.h"
#include "MyWeapon.generated.h"

class ACharacter;
class UAnimInstance;
class UAnimMontage;
class UGameplayAbility;
class UGameplayEffect;
class USceneComponent;
class USkeletalMeshComponent;
class USoundBase;

DECLARE_MULTICAST_DELEGATE_TwoParams(FOnWeaponAmmoChanged, int32 /*InCurrentAmmo*/, int32 /*InMaxAmmo*/);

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

	const FText& GetWeaponDisplayName() const { return WeaponDisplayName; }
	FName GetFirstPersonEquipSocketName() const { return FirstPersonEquipSocketName; }
	FName GetEquipSocketName() const { return EquipSocketName; }
	const FTransform& GetFirstPersonEquipRelativeTransform() const { return FirstPersonEquipRelativeTransform; }
	const FTransform& GetEquipRelativeTransform() const { return EquipRelativeTransform; }
	FVector GetMuzzleLocation() const;

	bool AttachMeshesToCharacter(ACharacter* InCharacter);
	void DetachMeshesFromCharacter();

	int32 GetCurrentAmmo() const { return CurrentAmmo; }
	int32 GetMaxMagazineAmmo() const { return MaxMagazineAmmo; }
	bool HasAmmo() const { return CurrentAmmo > 0; }

	float GetBaseDamage() const { return BaseDamage; }
	float GetMaxRange() const { return MaxRange; }
	float GetFireInterval() const { return FireInterval; }

	TSubclassOf<UGameplayAbility> GetFireAbilityClass() const { return FireAbilityClass; }
	TSubclassOf<UGameplayEffect> GetDamageGameplayEffectClass() const { return DamageGameplayEffectClass; }
	TSubclassOf<UAnimInstance> GetFirstPersonAnimInstanceClass() const { return FirstPersonAnimInstanceClass; }
	TSubclassOf<UAnimInstance> GetThirdPersonAnimInstanceClass() const { return ThirdPersonAnimInstanceClass; }
	UAnimMontage* GetFirstPersonFireMontage() const { return FirstPersonFireMontage ? FirstPersonFireMontage.Get() : CharacterFireMontage.Get(); }
	UAnimMontage* GetCharacterFireMontage() const { return CharacterFireMontage; }

	bool ConsumeAmmo(int32 InAmount = 1);
	void InitializeAmmo(int32 InAmmo);
	void RefillMagazine();

	void PlayFireFXLocal(const FVector& InImpactPoint, bool bInHitCharacter) const;

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayFireFX(FVector_NetQuantize InImpactPoint, bool bInHitCharacter);

public:
	FOnWeaponAmmoChanged OnAmmoChanged;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnRep_CurrentAmmo();

private:
	UPROPERTY(VisibleAnywhere, Category = "Weapon")
	TObjectPtr<USceneComponent> RootSceneComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> FirstPersonMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USkeletalMeshComponent> ThirdPersonMeshComponent;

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

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Ability")
	TSubclassOf<UGameplayAbility> FireAbilityClass;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Effect")
	TSubclassOf<UGameplayEffect> DamageGameplayEffectClass;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Animation")
	TSubclassOf<UAnimInstance> FirstPersonAnimInstanceClass;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Animation")
	TSubclassOf<UAnimInstance> ThirdPersonAnimInstanceClass;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Animation")
	TObjectPtr<UAnimMontage> FirstPersonFireMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Animation")
	TObjectPtr<UAnimMontage> CharacterFireMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Audio")
	TObjectPtr<USoundBase> FireSound;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Debug")
	bool bDrawDebugTrace = true;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Debug", meta = (ClampMin = "0.0"))
	float DebugTraceDuration = 1.0f;

	bool bAmmoInitialized = false;
};
