#include "AI/MyAIController.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/Composites/BTComposite_Selector.h"
#include "BehaviorTree/Composites/BTComposite_Sequence.h"
#include "BehaviorTree/Tasks/BTTask_Wait.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "Perception/AIPerceptionComponent.h"
#include "Perception/AIPerceptionSystem.h"
#include "Perception/AISenseConfig_Hearing.h"
#include "Perception/AISenseConfig_Sight.h"
#include "Perception/AISense_Hearing.h"
#include "Perception/AISense_Sight.h"
#include "UObject/Package.h"

#include "AI/BT/MyBTDecorator_BlackboardCondition.h"
#include "AI/BT/MyBTService_UpdateCombat.h"
#include "AI/BT/MyBTTask_EngageTarget.h"
#include "AI/BT/MyBTTask_PatrolAroundHome.h"
#include "AI/BT/MyBTTask_ReloadWeapon.h"
#include "AI/MyAIBlackboardKeys.h"
#include "Character/MyCharacter.h"
#include "Character/MyNPC.h"
#include "Data/DataTable/MyNPCTableRowData.h"

AMyAIController::AMyAIController()
{
	AIPerceptionComponent = CreateDefaultSubobject<UAIPerceptionComponent>(TEXT("AIPerceptionComponent"));
	SetPerceptionComponent(*AIPerceptionComponent);

	SightConfig = CreateDefaultSubobject<UAISenseConfig_Sight>(TEXT("SightConfig"));
	SightConfig->SightRadius = 2800.0f;
	SightConfig->LoseSightRadius = 3400.0f;
	SightConfig->PeripheralVisionAngleDegrees = 80.0f;
	SightConfig->SetMaxAge(8.0f);
	SightConfig->AutoSuccessRangeFromLastSeenLocation = 350.0f;
	SightConfig->DetectionByAffiliation.bDetectEnemies = true;
	SightConfig->DetectionByAffiliation.bDetectNeutrals = false;
	SightConfig->DetectionByAffiliation.bDetectFriendlies = false;

	HearingConfig = CreateDefaultSubobject<UAISenseConfig_Hearing>(TEXT("HearingConfig"));
	HearingConfig->HearingRange = 2400.0f;
	HearingConfig->SetMaxAge(6.0f);
	HearingConfig->DetectionByAffiliation.bDetectEnemies = true;
	HearingConfig->DetectionByAffiliation.bDetectNeutrals = false;
	HearingConfig->DetectionByAffiliation.bDetectFriendlies = false;

	AIPerceptionComponent->ConfigureSense(*SightConfig);
	AIPerceptionComponent->ConfigureSense(*HearingConfig);
	AIPerceptionComponent->SetDominantSense(SightConfig->GetSenseImplementation());
	AIPerceptionComponent->OnTargetPerceptionUpdated.AddDynamic(
		this, &ThisClass::OnAIPerceptionComponentTargetPerceptionUpdated);
}

FGenericTeamId AMyAIController::GetGenericTeamId() const
{
	if (const AMyCharacter* ControlledChar = Cast<AMyCharacter>(GetPawn()))
	{
		return ControlledChar->GetGenericTeamId();
	}

	return Super::GetGenericTeamId();
}

ETeamAttitude::Type AMyAIController::GetTeamAttitudeTowards(const AActor& Other) const
{
	if (const AMyCharacter* ControlledChar = Cast<AMyCharacter>(GetPawn()))
	{
		return ControlledChar->GetTeamAttitudeTowards(Other);
	}

	return AMyCharacter::EvaluateAttitudeBetweenActors(this, &Other);
}

void AMyAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	if (AMyNPC* ControlledNPC = Cast<AMyNPC>(InPawn))
	{
		if (ControlledNPC->HasActorBegunPlay())
		{
			RefreshPerceptionAndBehaviorFromNPC(ControlledNPC);
		}
	}
}

void AMyAIController::OnUnPossess()
{
	CurrentCombatTarget.Reset();
	DamageMemoryExpirationMap.Reset();
	ClearFocus(EAIFocusPriority::Gameplay);

	Super::OnUnPossess();
}

void AMyAIController::RefreshPerceptionAndBehaviorFromNPC(AMyNPC* InNPC)
{
	if (IsValid(InNPC) == false || InNPC->IsAlive() == false)
	{
		return;
	}

	SetGenericTeamId(InNPC->GetGenericTeamId());

	if (const FMyNPCTableRowData* NPCData = InNPC->ResolveNPCData())
	{
		if (SightConfig)
		{
			SightConfig->SightRadius = FMath::Max(200.0f, NPCData->SightRadius);
			SightConfig->LoseSightRadius = FMath::Max(SightConfig->SightRadius + 150.0f, NPCData->LoseSightRadius);
			SightConfig->PeripheralVisionAngleDegrees = FMath::Clamp(NPCData->PeripheralVisionAngleDeg, 15.0f, 180.0f);
		}

		if (HearingConfig)
		{
			HearingConfig->HearingRange = FMath::Max(0.0f, NPCData->HearingRange);
		}

		if (AIPerceptionComponent)
		{
			if (SightConfig)
			{
				AIPerceptionComponent->ConfigureSense(*SightConfig);
			}
			if (HearingConfig)
			{
				AIPerceptionComponent->ConfigureSense(*HearingConfig);
			}
		}
	}

	if (AIPerceptionComponent)
	{
		AIPerceptionComponent->RequestStimuliListenerUpdate();
		if (UWorld* World = GetWorld())
		{
			if (UAIPerceptionSystem* PerceptionSys = UAIPerceptionSystem::GetCurrent(*World))
			{
				if (SightConfig)
				{
					PerceptionSys->OnListenerConfigUpdated(SightConfig->GetSenseID(), *AIPerceptionComponent);
				}
				if (HearingConfig)
				{
					PerceptionSys->OnListenerConfigUpdated(HearingConfig->GetSenseID(), *AIPerceptionComponent);
				}
			}
		}
	}

	UBehaviorTree* TargetBehaviorTree = InNPC->ResolveBehaviorTreeAsset();
	const bool bHasValidAssetTree = TargetBehaviorTree != nullptr &&
		TargetBehaviorTree->RootNode != nullptr &&
		TargetBehaviorTree->RootNode->Children.Num() > 0 &&
		(TargetBehaviorTree->RootNode->Children[0].ChildTask != nullptr ||
			TargetBehaviorTree->RootNode->Children[0].ChildComposite != nullptr);

	if (bHasValidAssetTree == false)
	{
		TargetBehaviorTree = GetOrCreateRuntimeFallbackBehaviorTree();
	}

	if (TargetBehaviorTree != nullptr)
	{
		UBlackboardComponent* ActiveBlackboardComp = Blackboard.Get();
		if (TargetBehaviorTree->BlackboardAsset)
		{
			UseBlackboard(TargetBehaviorTree->BlackboardAsset, ActiveBlackboardComp);
		}

		if (ActiveBlackboardComp)
		{
			ActiveBlackboardComp->SetValueAsVector(MyAIBlackboardKeys::HomeLocation, InNPC->GetActorLocation());
		}

		RunBehaviorTree(TargetBehaviorTree);
	}
}

void AMyAIController::OnNPCDamagedByActor(AActor* InInstigatorActor)
{
	const AMyNPC* ControlledNPC = Cast<AMyNPC>(GetPawn());
	if (ControlledNPC == nullptr || ControlledNPC->IsAlive() == false || IsValid(InInstigatorActor) == false)
	{
		return;
	}

	if (GetTeamAttitudeTowards(*InInstigatorActor) != ETeamAttitude::Hostile)
	{
		return;
	}

	if (const AMyCharacter* InstigatorChar = Cast<AMyCharacter>(InInstigatorActor))
	{
		if (InstigatorChar->IsAlive() == false)
		{
			return;
		}
	}

	const UWorld* World = GetWorld();
	const float CurrentTime = World ? World->GetTimeSeconds() : 0.0f;
	DamageMemoryExpirationMap.FindOrAdd(InInstigatorActor) = CurrentTime + 10.0f;
	CurrentCombatTarget = InInstigatorActor;
	LastKnownTargetLocation = InInstigatorActor->GetActorLocation();

	if (UBlackboardComponent* BlackboardComp = GetBlackboardComponent())
	{
		BlackboardComp->SetValueAsObject(MyAIBlackboardKeys::TargetActor, InInstigatorActor);
		BlackboardComp->SetValueAsVector(MyAIBlackboardKeys::LastKnownTargetLocation, LastKnownTargetLocation);
		BlackboardComp->SetValueAsBool(MyAIBlackboardKeys::HasLineOfSight, LineOfSightTo(InInstigatorActor));
	}
}

void AMyAIController::OnAIPerceptionComponentTargetPerceptionUpdated(AActor* InActor, FAIStimulus InStimulus)
{
	if (IsValid(InActor) == false || GetTeamAttitudeTowards(*InActor) != ETeamAttitude::Hostile)
	{
		return;
	}

	if (const AMyCharacter* TargetChar = Cast<AMyCharacter>(InActor))
	{
		if (TargetChar->IsAlive() == false)
		{
			return;
		}
	}

	if (InStimulus.WasSuccessfullySensed())
	{
		LastKnownTargetLocation = InStimulus.StimulusLocation.IsNearlyZero()
			? InActor->GetActorLocation()
			: InStimulus.StimulusLocation;

		if (CurrentCombatTarget.IsValid() == false)
		{
			CurrentCombatTarget = InActor;
		}

		if (UBlackboardComponent* BlackboardComp = GetBlackboardComponent())
		{
			BlackboardComp->SetValueAsVector(MyAIBlackboardKeys::LastKnownTargetLocation, LastKnownTargetLocation);
			if (BlackboardComp->GetValueAsObject(MyAIBlackboardKeys::TargetActor) == nullptr)
			{
				BlackboardComp->SetValueAsObject(MyAIBlackboardKeys::TargetActor, InActor);
			}
		}
	}
}

AActor* AMyAIController::SelectBestHostileTarget(bool& OutHasLineOfSight)
{
	OutHasLineOfSight = false;

	const AMyNPC* ControlledNPC = Cast<AMyNPC>(GetPawn());
	if (ControlledNPC == nullptr || ControlledNPC->IsAlive() == false)
	{
		CurrentCombatTarget.Reset();
		return nullptr;
	}

	const UWorld* World = GetWorld();
	const float CurrentTime = World ? World->GetTimeSeconds() : 0.0f;
	const FVector SelfLocation = ControlledNPC->GetActorLocation();
	const FAISenseID SightSenseId = UAISense::GetSenseID<UAISense_Sight>();
	const FAISenseID HearingSenseId = UAISense::GetSenseID<UAISense_Hearing>();

	TArray<AActor*> CandidateActorArray;

	if (AIPerceptionComponent)
	{
		for (auto DataIt = AIPerceptionComponent->GetPerceptualDataConstIterator(); DataIt; ++DataIt)
		{
			AActor* PerceivedActor = DataIt->Value.Target.Get();
			if (IsValid(PerceivedActor))
			{
				CandidateActorArray.AddUnique(PerceivedActor);
			}
		}
	}

	for (auto DamageIt = DamageMemoryExpirationMap.CreateIterator(); DamageIt; ++DamageIt)
	{
		AActor* DamagedByActor = DamageIt->Key.Get();
		if (IsValid(DamagedByActor) == false || CurrentTime > DamageIt->Value)
		{
			DamageIt.RemoveCurrent();
			continue;
		}
		CandidateActorArray.AddUnique(DamagedByActor);
	}

	AActor* BestTarget = nullptr;
	bool bBestHasLOS = false;
	float BestScore = -FLT_MAX;

	for (AActor* CandidateActor : CandidateActorArray)
	{
		if (IsValid(CandidateActor) == false || CandidateActor == ControlledNPC)
		{
			continue;
		}

		const AMyCharacter* CandidateChar = Cast<AMyCharacter>(CandidateActor);
		if (CandidateChar == nullptr || CandidateChar->IsAlive() == false)
		{
			continue;
		}

		if (GetTeamAttitudeTowards(*CandidateActor) != ETeamAttitude::Hostile)
		{
			continue;
		}

		bool bCurrentlySeen = false;
		bool bHasRecentSense = false;

		if (AIPerceptionComponent)
		{
			if (const FActorPerceptionInfo* PerceptionInfo = AIPerceptionComponent->GetActorInfo(*CandidateActor))
			{
				bCurrentlySeen = SightSenseId.IsValid() && PerceptionInfo->IsSenseActive(SightSenseId);
				const bool bKnownSight = SightSenseId.IsValid() && PerceptionInfo->HasKnownStimulusOfSense(SightSenseId);
				const bool bKnownHearing = HearingSenseId.IsValid() && PerceptionInfo->HasKnownStimulusOfSense(HearingSenseId);
				bHasRecentSense = bCurrentlySeen || bKnownSight || bKnownHearing;

				if (bKnownHearing && bCurrentlySeen == false && HearingSenseId.IsValid() &&
					PerceptionInfo->LastSensedStimuli.IsValidIndex(HearingSenseId))
				{
					const FVector HeardLoc = PerceptionInfo->LastSensedStimuli[HearingSenseId].StimulusLocation;
					if (HeardLoc.IsNearlyZero() == false)
					{
						LastKnownTargetLocation = HeardLoc;
					}
				}
			}
		}

		const float* DamageExpiry = DamageMemoryExpirationMap.Find(CandidateActor);
		const bool bRecentlyDamagedUs = (DamageExpiry != nullptr && CurrentTime <= *DamageExpiry);
		if (bRecentlyDamagedUs && bCurrentlySeen == false)
		{
			bCurrentlySeen = LineOfSightTo(CandidateActor);
		}

		if (bHasRecentSense == false && bRecentlyDamagedUs == false)
		{
			continue;
		}

		const float Distance = FVector::Dist(SelfLocation, CandidateActor->GetActorLocation());
		float CandidateScore = -Distance * 0.1f;
		if (bCurrentlySeen)
		{
			CandidateScore += 5000.0f;
		}
		if (bRecentlyDamagedUs)
		{
			CandidateScore += 1200.0f;
		}
		if (CurrentCombatTarget.Get() == CandidateActor)
		{
			CandidateScore += 350.0f;
		}

		if (CandidateScore > BestScore)
		{
			BestScore = CandidateScore;
			BestTarget = CandidateActor;
			bBestHasLOS = bCurrentlySeen;
		}
	}

	CurrentCombatTarget = BestTarget;
	OutHasLineOfSight = bBestHasLOS;

	if (IsValid(BestTarget) && bBestHasLOS)
	{
		LastKnownTargetLocation = BestTarget->GetActorLocation();
	}

	return BestTarget;
}

void AMyAIController::PopulateBlackboardEntries(UBlackboardData& InOutBlackboardData)
{
	InOutBlackboardData.Keys.Reset();

	{
		FBlackboardEntry Entry;
		Entry.EntryName = MyAIBlackboardKeys::TargetActor;
		UBlackboardKeyType_Object* ObjectKey = NewObject<UBlackboardKeyType_Object>(&InOutBlackboardData);
		ObjectKey->BaseClass = AActor::StaticClass();
		Entry.KeyType = ObjectKey;
		InOutBlackboardData.Keys.Add(Entry);
	}

	{
		FBlackboardEntry Entry;
		Entry.EntryName = MyAIBlackboardKeys::HasLineOfSight;
		Entry.KeyType = NewObject<UBlackboardKeyType_Bool>(&InOutBlackboardData);
		InOutBlackboardData.Keys.Add(Entry);
	}

	{
		FBlackboardEntry Entry;
		Entry.EntryName = MyAIBlackboardKeys::LastKnownTargetLocation;
		Entry.KeyType = NewObject<UBlackboardKeyType_Vector>(&InOutBlackboardData);
		InOutBlackboardData.Keys.Add(Entry);
	}

	{
		FBlackboardEntry Entry;
		Entry.EntryName = MyAIBlackboardKeys::HomeLocation;
		Entry.KeyType = NewObject<UBlackboardKeyType_Vector>(&InOutBlackboardData);
		InOutBlackboardData.Keys.Add(Entry);
	}

	{
		FBlackboardEntry Entry;
		Entry.EntryName = MyAIBlackboardKeys::NeedsReload;
		Entry.KeyType = NewObject<UBlackboardKeyType_Bool>(&InOutBlackboardData);
		InOutBlackboardData.Keys.Add(Entry);
	}

	InOutBlackboardData.UpdateParentKeys();
	InOutBlackboardData.UpdateKeyIDs();
	InOutBlackboardData.UpdateIfHasSynchronizedKeys();
}

void AMyAIController::PopulateBehaviorTreeRoot(
	UBehaviorTree& InOutBehaviorTree, UBlackboardData& InBlackboardData, bool bInInitializeRuntimeTree)
{
	InOutBehaviorTree.BlackboardAsset = &InBlackboardData;
	InOutBehaviorTree.RootDecorators.Reset();
	InOutBehaviorTree.RootDecoratorOps.Reset();

	UBTComposite_Selector* RootSelector = NewObject<UBTComposite_Selector>(&InOutBehaviorTree);
	RootSelector->ClearFlags(RF_Transient);
	RootSelector->NodeName = TEXT("NPC Combat Root");

	UMyBTService_UpdateCombat* CombatService = NewObject<UMyBTService_UpdateCombat>(&InOutBehaviorTree);
	CombatService->ClearFlags(RF_Transient);
	RootSelector->Services.Add(CombatService);

	// Branch 0: Reload Weapon when magazine is empty
	{
		FBTCompositeChild ReloadChild;
		UMyBTTask_ReloadWeapon* ReloadTask = NewObject<UMyBTTask_ReloadWeapon>(&InOutBehaviorTree);
		ReloadTask->ClearFlags(RF_Transient);
		ReloadChild.ChildTask = ReloadTask;

		UMyBTDecorator_BlackboardCondition* NeedsReloadDecorator =
			NewObject<UMyBTDecorator_BlackboardCondition>(&InOutBehaviorTree);
		NeedsReloadDecorator->ClearFlags(RF_Transient);
		NeedsReloadDecorator->ConfigureCondition(
			MyAIBlackboardKeys::NeedsReload,
			EMyBTBlackboardCheckMode::BoolIsTrue,
			EBTFlowAbortMode::LowerPriority,
			TEXT("Needs Reload?"));
		ReloadChild.Decorators.Add(NeedsReloadDecorator);

		RootSelector->Children.Add(ReloadChild);
	}

	// Branch 1: Engage Hostile Target
	{
		FBTCompositeChild EngageChild;
		UMyBTTask_EngageTarget* EngageTask = NewObject<UMyBTTask_EngageTarget>(&InOutBehaviorTree);
		EngageTask->ClearFlags(RF_Transient);
		EngageChild.ChildTask = EngageTask;

		UMyBTDecorator_BlackboardCondition* HasTargetDecorator =
			NewObject<UMyBTDecorator_BlackboardCondition>(&InOutBehaviorTree);
		HasTargetDecorator->ClearFlags(RF_Transient);
		HasTargetDecorator->ConfigureCondition(
			MyAIBlackboardKeys::TargetActor,
			EMyBTBlackboardCheckMode::ObjectIsSet,
			EBTFlowAbortMode::Both,
			TEXT("Has Hostile Target?"));
		EngageChild.Decorators.Add(HasTargetDecorator);

		RootSelector->Children.Add(EngageChild);
	}

	// Branch 2: Patrol / Guard Idle Sequence
	{
		UBTComposite_Sequence* PatrolSequence = NewObject<UBTComposite_Sequence>(&InOutBehaviorTree);
		PatrolSequence->ClearFlags(RF_Transient);
		PatrolSequence->NodeName = TEXT("Patrol Around Home");

		FBTCompositeChild MovePatrolChild;
		UMyBTTask_PatrolAroundHome* PatrolTask = NewObject<UMyBTTask_PatrolAroundHome>(&InOutBehaviorTree);
		PatrolTask->ClearFlags(RF_Transient);
		MovePatrolChild.ChildTask = PatrolTask;
		PatrolSequence->Children.Add(MovePatrolChild);

		FBTCompositeChild WaitChild;
		UBTTask_Wait* WaitTask = NewObject<UBTTask_Wait>(&InOutBehaviorTree);
		WaitTask->ClearFlags(RF_Transient);
		WaitTask->WaitTime = 2.2f;
		WaitTask->RandomDeviation = 0.8f;
		WaitChild.ChildTask = WaitTask;
		PatrolSequence->Children.Add(WaitChild);

		FBTCompositeChild PatrolBranchChild;
		PatrolBranchChild.ChildComposite = PatrolSequence;
		RootSelector->Children.Add(PatrolBranchChild);
	}

	InOutBehaviorTree.RootNode = RootSelector;

	if (bInInitializeRuntimeTree)
	{
		uint16 ExecutionIndex = 0;
		uint16 MemoryOffset = 0;

		auto InitSingleNode = [&](UBTNode* InNode, UBTCompositeNode* InParent, uint8 InDepth)
		{
			if (InNode == nullptr)
			{
				return;
			}
			InNode->InitializeNode(InParent, ExecutionIndex++, MemoryOffset, InDepth);
			MemoryOffset += InNode->GetInstanceMemorySize() + InNode->GetSpecialMemorySize();
			InNode->InitializeFromAsset(InOutBehaviorTree);
		};

		auto InitCompositeRecursive = [&](auto& SelfRef, UBTCompositeNode* InComposite, UBTCompositeNode* InParent, uint8 InDepth) -> void
		{
			if (InComposite == nullptr)
			{
				return;
			}

			InitSingleNode(InComposite, InParent, InDepth);
			for (UBTService* Service : InComposite->Services)
			{
				InitSingleNode(Service, InComposite, InDepth);
			}

			for (FBTCompositeChild& Child : InComposite->Children)
			{
				for (UBTDecorator* Decorator : Child.Decorators)
				{
					InitSingleNode(Decorator, InComposite, InDepth);
				}

				if (Child.ChildComposite)
				{
					SelfRef(SelfRef, Child.ChildComposite, InComposite, InDepth + 1);
				}
				else if (Child.ChildTask)
				{
					InitSingleNode(Child.ChildTask, InComposite, InDepth + 1);
				}
			}

			InComposite->InitializeComposite(ExecutionIndex - 1);
		};

		InitCompositeRecursive(InitCompositeRecursive, RootSelector, nullptr, 0);
		InOutBehaviorTree.InstanceMemorySize = MemoryOffset;
	}
}

UBehaviorTree* AMyAIController::GetOrCreateRuntimeFallbackBehaviorTree()
{
	if (RuntimeFallbackBehaviorTree != nullptr)
	{
		return RuntimeFallbackBehaviorTree;
	}

	RuntimeFallbackBlackboard = NewObject<UBlackboardData>(this, TEXT("RuntimeBB_NPC"));
	PopulateBlackboardEntries(*RuntimeFallbackBlackboard);

	RuntimeFallbackBehaviorTree = NewObject<UBehaviorTree>(this, TEXT("RuntimeBT_NPC"));
	PopulateBehaviorTreeRoot(*RuntimeFallbackBehaviorTree, *RuntimeFallbackBlackboard, true);
	return RuntimeFallbackBehaviorTree;
}

#if WITH_EDITOR
bool AMyAIController::BuildOrUpdateDefaultNPCBehaviorTreeAssets()
{
	const FString BBPackageName(TEXT("/Game/MyFPS/Character/AI/BB_NPC"));
	UPackage* BBPackage = CreatePackage(*BBPackageName);
	if (BBPackage == nullptr)
	{
		return false;
	}
	BBPackage->FullyLoad();

	UBlackboardData* BBAsset = FindObject<UBlackboardData>(BBPackage, TEXT("BB_NPC"));
	const bool bCreatedBB = (BBAsset == nullptr);
	if (bCreatedBB)
	{
		BBAsset = NewObject<UBlackboardData>(BBPackage, TEXT("BB_NPC"), RF_Public | RF_Standalone | RF_Transactional);
	}
	PopulateBlackboardEntries(*BBAsset);
	if (bCreatedBB)
	{
		FAssetRegistryModule::AssetCreated(BBAsset);
	}
	BBPackage->MarkPackageDirty();

	const FString BTPackageName(TEXT("/Game/MyFPS/Character/AI/BT_NPC"));
	UPackage* BTPackage = CreatePackage(*BTPackageName);
	if (BTPackage == nullptr)
	{
		return false;
	}
	BTPackage->FullyLoad();

	UBehaviorTree* BTAsset = FindObject<UBehaviorTree>(BTPackage, TEXT("BT_NPC"));
	const bool bCreatedBT = (BTAsset == nullptr);
	if (bCreatedBT)
	{
		BTAsset = NewObject<UBehaviorTree>(BTPackage, TEXT("BT_NPC"), RF_Public | RF_Standalone | RF_Transactional);
	}
	BTAsset->BTGraph = nullptr;
	PopulateBehaviorTreeRoot(*BTAsset, *BBAsset, true);
	if (bCreatedBT)
	{
		FAssetRegistryModule::AssetCreated(BTAsset);
	}
	BTPackage->MarkPackageDirty();

	return true;
}
#endif
