#pragma once

#include "Engine/DataTable.h"
#include "MyWeaponRecoilTableRowData.generated.h"

USTRUCT(BlueprintType)
struct MYFPS_API FMyWeaponRecoilTableRowData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0.0", ClampMax = "20.0"))
	float VerticalRecoilMin = 0.8f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0.0", ClampMax = "20.0"))
	float VerticalRecoilMax = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "-20.0", ClampMax = "20.0"))
	float HorizontalRecoilMin = -0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "-20.0", ClampMax = "20.0"))
	float HorizontalRecoilMax = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0.0", ClampMax = "10.0"))
	float WeaponKickbackDistance = 1.2f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0.0", ClampMax = "15.0"))
	float WeaponKickPitch = 1.3f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float RecoveryRatio = 0.55f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float RecoveryDelay = 0.14f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "1.0"))
	float KickInterpSpeed = 28.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Recoil", meta = (ClampMin = "1.0"))
	float RecoveryInterpSpeed = 10.0f;
};
