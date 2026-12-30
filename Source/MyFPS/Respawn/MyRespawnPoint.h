#pragma once

#include "GameFramework/Actor.h"
#include "Character/MyCharacter.h"
#include "MyRespawnPoint.generated.h"

class UArrowComponent;
class UPrimitiveComponent;
class USceneComponent;
class USphereComponent;
class UStaticMeshComponent;
struct FHitResult;

UCLASS()
class MYFPS_API AMyRespawnPoint : public AActor
{
	GENERATED_BODY()

public:
	AMyRespawnPoint();

	bool IsRespawnPointEnabled() const { return bEnabled; }
	void SetRespawnPointEnabled(bool bInEnabled) { bEnabled = bInEnabled; }

	EMyTeamId GetTeamFilter() const { return TeamFilter; }
	int32 GetCheckpointOrder() const { return CheckpointOrder; }
	bool ShouldAutoActivateCheckpointOnOverlap() const { return bAutoActivateCheckpointOnOverlap; }

	bool IsUsableByTeam(EMyTeamId InTeamId) const;
	bool IsUsableByCharacter(const AMyCharacter* InCharacter) const;
	FTransform GetSpawnTransform() const;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

private:
	UFUNCTION()
	void OnCheckpointTriggerSphereComponentBeginOverlap(
		UPrimitiveComponent* OverlappedComponent,
		AActor* OtherActor,
		UPrimitiveComponent* OtherComp,
		int32 OtherBodyIndex,
		bool bFromSweep,
		const FHitResult& SweepResult);

	void RefreshPadVisualState();

private:
	UPROPERTY(VisibleAnywhere, Category = "Respawn")
	TObjectPtr<USceneComponent> RootSceneComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Respawn", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> PadMeshComponent;

	UPROPERTY(VisibleAnywhere, Category = "Respawn")
	TObjectPtr<USphereComponent> CheckpointTriggerSphere;

#if WITH_EDITORONLY_DATA
	UPROPERTY(VisibleAnywhere, Category = "Respawn")
	TObjectPtr<UArrowComponent> SpawnDirectionArrow;
#endif

	UPROPERTY(EditAnywhere, Category = "Respawn")
	bool bEnabled = true;

	UPROPERTY(EditAnywhere, Category = "Respawn")
	EMyTeamId TeamFilter = EMyTeamId::FreeForAll;

	UPROPERTY(EditAnywhere, Category = "Respawn|Story")
	int32 CheckpointOrder = 0;

	UPROPERTY(EditAnywhere, Category = "Respawn|Story")
	bool bAutoActivateCheckpointOnOverlap = true;

	UPROPERTY(EditAnywhere, Category = "Respawn|Visual")
	bool bHidePadMeshInGame = false;

	UPROPERTY(EditAnywhere, Category = "Respawn", meta = (ClampMin = "50.0", ClampMax = "250.0"))
	float SpawnHeightOffset = 105.0f;
};
