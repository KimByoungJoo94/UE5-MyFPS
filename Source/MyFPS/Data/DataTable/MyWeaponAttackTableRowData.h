#pragma once

#include "Engine/DataTable.h"
#include "MyWeaponAttackTableRowData.generated.h"

class UGameplayEffect;
class UNiagaraSystem;
class USoundBase;

UENUM(BlueprintType)
enum class EMyWeaponAttackTraceType : uint8
{
	HitscanSingle UMETA(DisplayName = "Hitscan (Single)"),
	HitscanPellet UMETA(DisplayName = "Hitscan (Shotgun Pellets)"),
	RadialOverlap UMETA(DisplayName = "Radial Overlap (Explosion / Area)"),
	MeleeSweep UMETA(DisplayName = "Melee Sweep")
};

USTRUCT(BlueprintType)
struct MYFPS_API FMyWeaponAttackTableRowData : public FTableRowBase
{
	GENERATED_BODY()

	// 1. 어떤 공격인가 (판정 형태 및 범위)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Trace")
	EMyWeaponAttackTraceType AttackTraceType = EMyWeaponAttackTraceType::HitscanSingle;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Trace", meta = (ClampMin = "50.0",
		EditCondition = "AttackTraceType != EMyWeaponAttackTraceType::RadialOverlap", EditConditionHides))
	float MaxRange = 10000.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Trace", meta = (ClampMin = "2", ClampMax = "32",
		EditCondition = "AttackTraceType == EMyWeaponAttackTraceType::HitscanPellet", EditConditionHides))
	int32 PelletCount = 8;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Trace", meta = (ClampMin = "0.0", ClampMax = "30.0",
		EditCondition = "AttackTraceType == EMyWeaponAttackTraceType::HitscanSingle || AttackTraceType == EMyWeaponAttackTraceType::HitscanPellet", EditConditionHides))
	float SpreadHalfAngleDeg = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Trace", meta = (ClampMin = "0.0",
		EditCondition = "AttackTraceType == EMyWeaponAttackTraceType::RadialOverlap", EditConditionHides))
	float InnerRadius = 160.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Trace", meta = (ClampMin = "10.0",
		EditCondition = "AttackTraceType == EMyWeaponAttackTraceType::RadialOverlap", EditConditionHides))
	float OuterRadius = 480.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Trace", meta = (
		EditCondition = "AttackTraceType == EMyWeaponAttackTraceType::RadialOverlap", EditConditionHides))
	bool bRequireLineOfSight = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Trace", meta = (ClampMin = "0.0",
		EditCondition = "AttackTraceType == EMyWeaponAttackTraceType::RadialOverlap", EditConditionHides))
	float PhysicsImpulseStrength = 750.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Trace", meta = (ClampMin = "1.0",
		EditCondition = "AttackTraceType == EMyWeaponAttackTraceType::MeleeSweep", EditConditionHides))
	float SweepRadius = 28.0f;

	// 2. 어떤 방식으로 데미지를 부여하는가 (적용 정책)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Policy")
	bool bApplyDamage = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Policy", meta = (
		EditCondition = "bApplyDamage", EditConditionHides))
	TSubclassOf<UGameplayEffect> DamageEffectClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Policy", meta = (
		EditCondition = "bApplyDamage", EditConditionHides))
	bool bEnableDistanceFalloff = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Policy", meta = (ClampMin = "0.0",
		EditCondition = "bApplyDamage && bEnableDistanceFalloff && AttackTraceType != EMyWeaponAttackTraceType::RadialOverlap", EditConditionHides))
	float FalloffStartDistance = 2500.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Policy", meta = (
		EditCondition = "bApplyDamage && (AttackTraceType == EMyWeaponAttackTraceType::HitscanSingle || AttackTraceType == EMyWeaponAttackTraceType::HitscanPellet)", EditConditionHides))
	bool bAllowHeadshot = true;

	// 3. 데미지 값은 얼마인가
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Damage", meta = (ClampMin = "0.0",
		EditCondition = "bApplyDamage", EditConditionHides))
	float BaseDamage = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Damage", meta = (ClampMin = "0.0",
		EditCondition = "bApplyDamage && bEnableDistanceFalloff", EditConditionHides))
	float MinimumDamage = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|Damage", meta = (ClampMin = "1.0", ClampMax = "10.0",
		EditCondition = "bApplyDamage && bAllowHeadshot && (AttackTraceType == EMyWeaponAttackTraceType::HitscanSingle || AttackTraceType == EMyWeaponAttackTraceType::HitscanPellet)", EditConditionHides))
	float HeadshotMultiplier = 2.0f;

	// 4. 공격자 기준 전용 연출 (총구 화염 / 탄궤적 / 폭발·연막·섬광 / 사운드)
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|FX")
	TSoftObjectPtr<UNiagaraSystem> OriginNiagaraSystem;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|FX")
	FVector OriginFXScale = FVector::OneVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|FX", meta = (
		EditCondition = "AttackTraceType == EMyWeaponAttackTraceType::HitscanSingle || AttackTraceType == EMyWeaponAttackTraceType::HitscanPellet", EditConditionHides))
	TSoftObjectPtr<UNiagaraSystem> TracerNiagaraSystem;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Attack|FX")
	TSoftObjectPtr<USoundBase> AttackSound;
};
