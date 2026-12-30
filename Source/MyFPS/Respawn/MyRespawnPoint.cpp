#include "Respawn/MyRespawnPoint.h"

#include "Components/ArrowComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameModeBase.h"
#include "UObject/ConstructorHelpers.h"

#include "Character/MyPlayerCharacter.h"
#include "GameMode/MyRespawnGameModeInterface.h"

AMyRespawnPoint::AMyRespawnPoint()
{
	PrimaryActorTick.bCanEverTick = false;

	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	SetRootComponent(RootSceneComponent);

	PadMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PadMeshComponent"));
	PadMeshComponent->SetupAttachment(RootSceneComponent);
	PadMeshComponent->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	PadMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	PadMeshComponent->SetGenerateOverlapEvents(false);
	PadMeshComponent->SetCanEverAffectNavigation(false);

	static const ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultPadMeshAsset(
		TEXT("/Game/Weapons/Spawnpad/Mesh/SM_launchpad_Hex.SM_launchpad_Hex"));
	if (DefaultPadMeshAsset.Succeeded())
	{
		PadMeshComponent->SetStaticMesh(DefaultPadMeshAsset.Object);
	}

	CheckpointTriggerSphere = CreateDefaultSubobject<USphereComponent>(TEXT("CheckpointTriggerSphere"));
	CheckpointTriggerSphere->SetupAttachment(RootSceneComponent);
	CheckpointTriggerSphere->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	CheckpointTriggerSphere->InitSphereRadius(180.0f);
	CheckpointTriggerSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	CheckpointTriggerSphere->SetCollisionObjectType(ECC_WorldDynamic);
	CheckpointTriggerSphere->SetCollisionResponseToAllChannels(ECR_Ignore);
	CheckpointTriggerSphere->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	CheckpointTriggerSphere->SetGenerateOverlapEvents(true);
	CheckpointTriggerSphere->SetCanEverAffectNavigation(false);

#if WITH_EDITORONLY_DATA
	SpawnDirectionArrow = CreateDefaultSubobject<UArrowComponent>(TEXT("SpawnDirectionArrow"));
	if (SpawnDirectionArrow)
	{
		SpawnDirectionArrow->SetupAttachment(RootSceneComponent);
		SpawnDirectionArrow->SetRelativeLocation(FVector(0.0f, 0.0f, 60.0f));
		SpawnDirectionArrow->ArrowSize = 1.2f;
		SpawnDirectionArrow->bIsScreenSizeScaled = true;
	}
#endif
}

void AMyRespawnPoint::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	RefreshPadVisualState();
}

void AMyRespawnPoint::BeginPlay()
{
	Super::BeginPlay();

	RefreshPadVisualState();

	if (HasAuthority() && CheckpointTriggerSphere)
	{
		CheckpointTriggerSphere->OnComponentBeginOverlap.AddUniqueDynamic(
			this, &ThisClass::OnCheckpointTriggerSphereComponentBeginOverlap);
	}
}

void AMyRespawnPoint::RefreshPadVisualState()
{
	if (PadMeshComponent)
	{
		PadMeshComponent->SetHiddenInGame(bHidePadMeshInGame);
	}
}

bool AMyRespawnPoint::IsUsableByTeam(EMyTeamId InTeamId) const
{
	if (bEnabled == false)
	{
		return false;
	}

	if (TeamFilter == EMyTeamId::FreeForAll || InTeamId == EMyTeamId::FreeForAll)
	{
		return true;
	}

	return TeamFilter == InTeamId;
}

bool AMyRespawnPoint::IsUsableByCharacter(const AMyCharacter* InCharacter) const
{
	if (bEnabled == false)
	{
		return false;
	}

	if (InCharacter == nullptr)
	{
		return true;
	}

	return IsUsableByTeam(InCharacter->GetTeamId());
}

FTransform AMyRespawnPoint::GetSpawnTransform() const
{
	const FRotator SpawnRotation(0.0f, GetActorRotation().Yaw, 0.0f);
	const FVector SpawnLocation = GetActorLocation() + FVector(0.0f, 0.0f, SpawnHeightOffset);
	return FTransform(SpawnRotation, SpawnLocation, FVector::OneVector);
}

void AMyRespawnPoint::OnCheckpointTriggerSphereComponentBeginOverlap(
	UPrimitiveComponent* OverlappedComponent,
	AActor* OtherActor,
	UPrimitiveComponent* OtherComp,
	int32 OtherBodyIndex,
	bool bFromSweep,
	const FHitResult& SweepResult)
{
	if (HasAuthority() == false || bEnabled == false || bAutoActivateCheckpointOnOverlap == false)
	{
		return;
	}

	AMyPlayerCharacter* PlayerCharacter = Cast<AMyPlayerCharacter>(OtherActor);
	if (PlayerCharacter == nullptr || PlayerCharacter->IsAlive() == false)
	{
		return;
	}

	AController* PlayerController = PlayerCharacter->GetController();
	if (PlayerController == nullptr)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (IMyRespawnGameModeInterface* RespawnGameMode = Cast<IMyRespawnGameModeInterface>(World->GetAuthGameMode()))
		{
			RespawnGameMode->NotifyCheckpointReached(PlayerController, this);
		}
	}
}
