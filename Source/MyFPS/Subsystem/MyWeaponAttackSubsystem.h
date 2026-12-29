#pragma once

#include "Subsystems/WorldSubsystem.h"
#include "Engine/NetSerialization.h"
#include "MyWeaponAttackSubsystem.generated.h"

class AActor;
class APawn;
class UAbilitySystemComponent;
class UGameplayEffect;
class USceneComponent;
class USoundBase;
struct FHitResult;
struct FMyWeaponAttackTableRowData;

UCLASS()
class MYFPS_API UMyWeaponAttackSubsystem : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	static UMyWeaponAttackSubsystem* Get(const UObject* InWorldContextObject);
	static bool IsHeadshotBone(FName InBoneName);

	virtual void Deinitialize() override;

	const FMyWeaponAttackTableRowData* FindAttackRow(FName InAttackRowName) const;
	void PreloadAttackRowAssets(FName InAttackRowName);
	void PreloadItemAttackAssets(FName InItemRowName);

	void PerformLocalHitscanTraces(
		FName InAttackRowName,
		float InFallbackMaxRange,
		const FVector& InTraceStart,
		const FVector& InAimDirection,
		const AActor* InIgnoreActor1,
		const AActor* InIgnoreActor2,
		int32 InRandomSeed,
		TArray<FHitResult>& OutHitResultArray) const;

	void ValidateAndApplyHitscanAttack(
		FName InAttackRowName,
		float InFallbackBaseDamage,
		float InFallbackMaxRange,
		TSubclassOf<UGameplayEffect> InFallbackDamageEffectClass,
		UAbilitySystemComponent* InSourceASC,
		AActor* InInstigatorActor,
		AActor* InCauserActor,
		const FVector& InServerViewLocation,
		const FRotator& InServerViewRotation,
		const TArray<FHitResult>& InClientHitArray,
		TArray<FVector_NetQuantize>& OutValidatedImpactPointArray) const;

	bool ExecuteRadialAttack(
		FName InAttackRowName,
		const FVector& InOrigin,
		APawn* InInstigatorPawn,
		AActor* InCauserActor) const;

	bool PlayWeaponFireAttackFX(
		FName InAttackRowName,
		USceneComponent* InMuzzleAttachComponent,
		FName InMuzzleSocketName,
		bool bInUseFirstPersonPrimitive,
		const FVector& InFallbackMuzzleLocation,
		const TArray<FVector>& InImpactPointArray,
		USoundBase* InFallbackSound = nullptr,
		bool bInDrawDebug = false,
		float InDebugDuration = 1.0f) const;

	bool PlayOriginAttackFX(
		FName InAttackRowName,
		const FVector& InOriginLocation,
		const FVector& InDirection = FVector::UpVector,
		USoundBase* InFallbackSound = nullptr) const;

private:
	float EvaluateHitscanDamage(const FMyWeaponAttackTableRowData& InAttackData, const FHitResult& InHitResult) const;
	float EvaluateRadialDamage(const FMyWeaponAttackTableRowData& InAttackData, float InDistance) const;
	bool HasRadialLineOfSight(const FVector& InOrigin, const AActor* InTargetActor, const AActor* InIgnoreActor) const;
	void ApplyDamageEffectToTarget(
		UAbilitySystemComponent* InSourceASC,
		UAbilitySystemComponent* InTargetASC,
		TSubclassOf<UGameplayEffect> InDamageEffectClass,
		float InDamageAmount,
		AActor* InInstigatorActor,
		AActor* InCauserActor,
		const FHitResult* InOptionalHitResult,
		const FVector* InOptionalOrigin) const;

private:
	UPROPERTY(Transient)
	TSet<TObjectPtr<UObject>> PreloadedAssetSet;

	TSet<FName> RequestedPreloadRowSet;
};
