#pragma once

#include "Engine/DataTable.h"
#include "Character/MyCharacter.h"
#include "MyNPCTableRowData.generated.h"

class UBehaviorTree;
class USkeletalMesh;

UENUM(BlueprintType)
enum class EMyNPCCombatStyle : uint8
{
	Balanced UMETA(DisplayName = "Balanced (Mid-Range)"),
	Aggressive UMETA(DisplayName = "Aggressive (Close-In)"),
	HoldPosition UMETA(DisplayName = "Hold Position (Guard)")
};

USTRUCT(BlueprintType)
struct MYFPS_API FMyNPCTableRowData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Identity")
	FText DisplayName;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Identity")
	EMyTeamId DefaultTeamId = EMyTeamId::TeamB;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Visual")
	TSoftObjectPtr<USkeletalMesh> SkeletalMesh;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Visual")
	FLinearColor PaintTintColor = FLinearColor(0.72f, 0.10f, 0.10f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Visual")
	FLinearColor LogoTintColor = FLinearColor(0.95f, 0.85f, 0.85f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Stats", meta = (ClampMin = "1.0"))
	float MaxHealth = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Stats")
	bool bInvulnerable = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Equipment")
	FName DefaultWeaponRowName = FName(TEXT("Rifle"));

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Equipment")
	FName DefaultThrowableRowName = NAME_None;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Equipment")
	bool bInfiniteReserveAmmo = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Combat")
	EMyNPCCombatStyle CombatStyle = EMyNPCCombatStyle::Balanced;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Combat", meta = (ClampMin = "200.0"))
	float SightRadius = 2800.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Combat", meta = (ClampMin = "300.0"))
	float LoseSightRadius = 3400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Combat", meta = (ClampMin = "15.0", ClampMax = "180.0"))
	float PeripheralVisionAngleDeg = 80.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Combat", meta = (ClampMin = "0.0"))
	float HearingRange = 2400.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Combat", meta = (ClampMin = "150.0"))
	float PreferredCombatDistance = 1050.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Combat", meta = (ClampMin = "0.0", ClampMax = "20.0"))
	float AimErrorHalfAngleDeg = 2.6f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Combat", meta = (ClampMin = "1", ClampMax = "20"))
	int32 BurstShotCountMin = 2;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Combat", meta = (ClampMin = "1", ClampMax = "30"))
	int32 BurstShotCountMax = 5;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|Combat", meta = (ClampMin = "0.05", ClampMax = "5.0"))
	float BurstCooldownSeconds = 0.65f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "NPC|AI")
	TSoftObjectPtr<UBehaviorTree> BehaviorTreeAsset;
};
