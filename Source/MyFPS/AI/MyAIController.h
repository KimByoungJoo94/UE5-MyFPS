#pragma once

#include "AIController.h"
#include "Perception/AIPerceptionTypes.h"
#include "MyAIController.generated.h"

class AMyNPC;
class UAIPerceptionComponent;
class UAISenseConfig_Hearing;
class UAISenseConfig_Sight;
class UBehaviorTree;
class UBlackboardData;

UCLASS()
class MYFPS_API AMyAIController : public AAIController
{
	GENERATED_BODY()

public:
	AMyAIController();

	virtual FGenericTeamId GetGenericTeamId() const override;
	virtual ETeamAttitude::Type GetTeamAttitudeTowards(const AActor& Other) const override;

	void RefreshPerceptionAndBehaviorFromNPC(AMyNPC* InNPC);
	void OnNPCDamagedByActor(AActor* InInstigatorActor);

	AActor* SelectBestHostileTarget(bool& OutHasLineOfSight);
	AActor* GetCurrentCombatTarget() const { return CurrentCombatTarget.Get(); }
	const FVector& GetLastKnownTargetLocation() const { return LastKnownTargetLocation; }

#if WITH_EDITOR
	UFUNCTION(BlueprintCallable, Category = "MyFPS|AI")
	static bool BuildOrUpdateDefaultNPCBehaviorTreeAssets();
#endif

protected:
	virtual void OnPossess(APawn* InPawn) override;
	virtual void OnUnPossess() override;

private:
	UFUNCTION()
	void OnAIPerceptionComponentTargetPerceptionUpdated(AActor* InActor, FAIStimulus InStimulus);

	static void PopulateBlackboardEntries(UBlackboardData& InOutBlackboardData);
	static void PopulateBehaviorTreeRoot(UBehaviorTree& InOutBehaviorTree, UBlackboardData& InBlackboardData, bool bInInitializeRuntimeTree);
	UBehaviorTree* GetOrCreateRuntimeFallbackBehaviorTree();

private:
	UPROPERTY(VisibleAnywhere, Category = "AI|Perception")
	TObjectPtr<UAIPerceptionComponent> AIPerceptionComponent;

	UPROPERTY(Transient)
	TObjectPtr<UAISenseConfig_Sight> SightConfig;

	UPROPERTY(Transient)
	TObjectPtr<UAISenseConfig_Hearing> HearingConfig;

	UPROPERTY(Transient)
	TObjectPtr<UBlackboardData> RuntimeFallbackBlackboard;

	UPROPERTY(Transient)
	TObjectPtr<UBehaviorTree> RuntimeFallbackBehaviorTree;

	TMap<TWeakObjectPtr<AActor>, float> DamageMemoryExpirationMap;
	TWeakObjectPtr<AActor> CurrentCombatTarget;
	FVector LastKnownTargetLocation = FVector::ZeroVector;
};
