#include "Character/MyNPC.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BrainComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Math/RandomStream.h"
#include "Math/UnrealMathUtility.h"
#include "Net/UnrealNetwork.h"
#include "UObject/ConstructorHelpers.h"

#include "AI/MyAIController.h"
#include "Ability/MyEquipAbility.h"
#include "Ability/MyThrowGrenadeAbility.h"
#include "Attribute/MyHealthAttributeSet.h"
#include "Common/MyGameplayTags.h"
#include "Component/MyEquipmentComponent.h"
#include "Component/MyInventoryComponent.h"
#include "Data/DataTable/MyNPCTableRowData.h"
#include "Subsystem/MyGameDataSubsystem.h"
#include "Weapon/MyWeapon.h"

AMyNPC::AMyNPC(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;

	DefaultTeamId = EMyTeamId::TeamB;
	ReplicatedTeamId = static_cast<uint8>(DefaultTeamId);

	AIControllerClass = AMyAIController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;

	bUseControllerRotationYaw = true;
	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->bOrientRotationToMovement = false;
		MoveComp->bUseControllerDesiredRotation = true;
		MoveComp->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
		MoveComp->MaxWalkSpeed = 420.0f;
	}

	GetMesh()->SetOwnerNoSee(false);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::None;

	static const ConstructorHelpers::FObjectFinder<USkeletalMesh> DefaultQuinnMeshAsset(
		TEXT("/Game/Characters/Mannequins/Meshes/SKM_Quinn_Simple.SKM_Quinn_Simple"));
	if (DefaultQuinnMeshAsset.Succeeded())
	{
		GetMesh()->SetSkeletalMeshAsset(DefaultQuinnMeshAsset.Object);
	}

	static ConstructorHelpers::FClassFinder<UAnimInstance> DefaultAnimBPClass(
		TEXT("/Game/MyFPS/Character/Animation/ABP_PlayerCharacter"));
	if (DefaultAnimBPClass.Succeeded())
	{
		GetMesh()->SetAnimInstanceClass(DefaultAnimBPClass.Class);
		CachedDefaultThirdPersonAnimClass = DefaultAnimBPClass.Class;
	}

	static const ConstructorHelpers::FObjectFinder<UBehaviorTree> DefaultBTAsset(
		TEXT("/Game/MyFPS/Character/AI/BT_NPC.BT_NPC"));
	if (DefaultBTAsset.Succeeded())
	{
		FallbackBehaviorTree = DefaultBTAsset.Object;
	}

	AbilitySystemComponent = CreateDefaultSubobject<UAbilitySystemComponent>(TEXT("AbilitySystemComponent"));
	AbilitySystemComponent->SetIsReplicated(true);
	AbilitySystemComponent->SetReplicationMode(EGameplayEffectReplicationMode::Minimal);

	HealthAttributeSet = CreateDefaultSubobject<UMyHealthAttributeSet>(TEXT("HealthAttributeSet"));
	InventoryComponent = CreateDefaultSubobject<UMyInventoryComponent>(TEXT("InventoryComponent"));
	EquipmentComponent = CreateDefaultSubobject<UMyEquipmentComponent>(TEXT("EquipmentComponent"));
}

void AMyNPC::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMyNPC, NPCRowName);
}

void AMyNPC::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	if (GetMesh() && GetMesh()->GetAnimClass() && CachedDefaultThirdPersonAnimClass == nullptr)
	{
		CachedDefaultThirdPersonAnimClass = GetMesh()->GetAnimClass();
	}

	ApplyNPCVisualAppearance();
}

void AMyNPC::PostInitializeComponents()
{
	Super::PostInitializeComponents();

	if (GetMesh())
	{
		if (GetMesh()->GetAnimClass() && CachedDefaultThirdPersonAnimClass == nullptr)
		{
			CachedDefaultThirdPersonAnimClass = GetMesh()->GetAnimClass();
		}
		GetMesh()->OnAnimInitialized.AddUniqueDynamic(this, &ThisClass::OnMeshAnimInitialized);
	}

	if (EquipmentComponent && EquippedWeaponChangedHandle.IsValid() == false)
	{
		EquippedWeaponChangedHandle = EquipmentComponent->OnEquippedWeaponChanged.AddUObject(
			this, &ThisClass::OnEquipmentEquippedWeaponChanged);
	}

	if (HealthAttributeSet && OutOfHealthHandle.IsValid() == false)
	{
		OutOfHealthHandle = HealthAttributeSet->OnOutOfHealth.AddUObject(
			this, &ThisClass::OnHealthAttributeSetOutOfHealth);
	}

	InitializeNPCAbilitySystem();
}

void AMyNPC::BeginPlay()
{
	Super::BeginPlay();

	InitializeNPCAbilitySystem();
	ApplyNPCRowConfiguration(HasAuthority());
	RefreshNPCWeaponAnimation(false);

	if (HasAuthority())
	{
		if (AMyAIController* MyAICon = GetController<AMyAIController>())
		{
			MyAICon->RefreshPerceptionAndBehaviorFromNPC(this);
		}
	}
}

void AMyNPC::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (HasAuthority() && HasActorBegunPlay())
	{
		if (AMyAIController* MyAICon = Cast<AMyAIController>(NewController))
		{
			MyAICon->RefreshPerceptionAndBehaviorFromNPC(this);
		}
	}
}

void AMyNPC::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (EquipmentComponent && EquippedWeaponChangedHandle.IsValid())
	{
		EquipmentComponent->OnEquippedWeaponChanged.Remove(EquippedWeaponChangedHandle);
		EquippedWeaponChangedHandle.Reset();
	}

	if (HealthAttributeSet && OutOfHealthHandle.IsValid())
	{
		HealthAttributeSet->OnOutOfHealth.Remove(OutOfHealthHandle);
		OutOfHealthHandle.Reset();
	}

	Super::EndPlay(EndPlayReason);
}

void AMyNPC::InitializeNPCAbilitySystem()
{
	if (AbilitySystemComponent == nullptr)
	{
		return;
	}

	AbilitySystemComponent->InitAbilityActorInfo(this, this);

	if (HasAuthority() && bAbilitySystemInitialized == false)
	{
		bAbilitySystemInitialized = true;

		const FMyNPCTableRowData* RowData = ResolveNPCData();
		const float DesiredMaxHealth = RowData ? RowData->MaxHealth : DefaultMaxHealth;
		InitializeHealthAttributes(AbilitySystemComponent, DesiredMaxHealth);

		if (AbilitySystemComponent->FindAbilitySpecFromClass(UMyEquipAbility::StaticClass()) == nullptr)
		{
			AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UMyEquipAbility::StaticClass(), 1));
		}

		if (AbilitySystemComponent->FindAbilitySpecFromClass(UMyThrowGrenadeAbility::StaticClass()) == nullptr)
		{
			AbilitySystemComponent->GiveAbility(FGameplayAbilitySpec(UMyThrowGrenadeAbility::StaticClass(), 1));
		}
	}
}

const FMyNPCTableRowData* AMyNPC::ResolveNPCData() const
{
	if (NPCRowName.IsNone())
	{
		return nullptr;
	}

	return UMyGameDataSubsystem::FindDataRow<FMyNPCTableRowData>(this, NPCRowName);
}

UBehaviorTree* AMyNPC::ResolveBehaviorTreeAsset() const
{
	if (const FMyNPCTableRowData* RowData = ResolveNPCData())
	{
		if (RowData->BehaviorTreeAsset.IsNull() == false)
		{
			if (UBehaviorTree* LoadedBT = RowData->BehaviorTreeAsset.LoadSynchronous())
			{
				return LoadedBT;
			}
		}
	}

	return FallbackBehaviorTree;
}

AMyWeapon* AMyNPC::GetEquippedWeapon() const
{
	return EquipmentComponent ? EquipmentComponent->GetEquippedWeapon() : nullptr;
}

float AMyNPC::GetPreferredCombatDistance() const
{
	const FMyNPCTableRowData* RowData = ResolveNPCData();
	return RowData ? FMath::Max(150.0f, RowData->PreferredCombatDistance) : 1050.0f;
}

int32 AMyNPC::RollBurstShotCount() const
{
	const FMyNPCTableRowData* RowData = ResolveNPCData();
	if (RowData == nullptr)
	{
		return FMath::RandRange(2, 4);
	}

	const int32 MinShots = FMath::Max(1, FMath::Min(RowData->BurstShotCountMin, RowData->BurstShotCountMax));
	const int32 MaxShots = FMath::Max(MinShots, FMath::Max(RowData->BurstShotCountMin, RowData->BurstShotCountMax));
	return FMath::RandRange(MinShots, MaxShots);
}

float AMyNPC::GetBurstCooldownSeconds() const
{
	const FMyNPCTableRowData* RowData = ResolveNPCData();
	return RowData ? FMath::Max(0.05f, RowData->BurstCooldownSeconds) : 0.65f;
}

void AMyNPC::ApplyNPCRowConfiguration(bool bInServerInitializeGameplay)
{
	const FMyNPCTableRowData* RowData = ResolveNPCData();
	if (RowData)
	{
		AimErrorHalfAngleDeg = FMath::Clamp(RowData->AimErrorHalfAngleDeg, 0.0f, 25.0f);
		bInfiniteReserveAmmo = RowData->bInfiniteReserveAmmo;
		bDamageInvulnerable = RowData->bInvulnerable;
	}

	ApplyNPCVisualAppearance();

	if (bInServerInitializeGameplay == false || HasAuthority() == false)
	{
		return;
	}

	const EMyTeamId TargetTeamId = bOverrideTeamId
		? OverrideTeamId
		: (RowData ? RowData->DefaultTeamId : DefaultTeamId);
	SetTeamId(TargetTeamId);

	if (RowData)
	{
		InitializeHealthAttributes(AbilitySystemComponent, RowData->MaxHealth);
		if (bLoadoutInitialized == false)
		{
			bLoadoutInitialized = true;
			SpawnDefaultLoadoutFromRow(*RowData);
		}
	}
}

void AMyNPC::ApplyNPCVisualAppearance()
{
	USkeletalMeshComponent* MeshComp = GetMesh();
	if (MeshComp == nullptr)
	{
		return;
	}

	const FMyNPCTableRowData* RowData = ResolveNPCData();
	if (RowData && RowData->SkeletalMesh.IsNull() == false)
	{
		if (USkeletalMesh* LoadedMesh = RowData->SkeletalMesh.LoadSynchronous())
		{
			if (MeshComp->GetSkeletalMeshAsset() != LoadedMesh)
			{
				MeshComp->SetSkeletalMeshAsset(LoadedMesh);
			}
		}
	}

	const FLinearColor DesiredPaintTint = RowData
		? RowData->PaintTintColor
		: FLinearColor(0.72f, 0.10f, 0.10f, 1.0f);
	const FLinearColor DesiredLogoTint = RowData
		? RowData->LogoTintColor
		: FLinearColor(0.95f, 0.85f, 0.85f, 1.0f);

	static const FName PaintTintParamName(TEXT("Paint Tint"));
	static const FName LogoTintParamName(TEXT("LogoTint"));

	DynamicMaterialArray.Reset();
	const int32 MaterialCount = MeshComp->GetNumMaterials();
	for (int32 SlotIndex = 0; SlotIndex < MaterialCount; ++SlotIndex)
	{
		if (UMaterialInstanceDynamic* DynamicMat = MeshComp->CreateAndSetMaterialInstanceDynamic(SlotIndex))
		{
			DynamicMat->SetVectorParameterValue(PaintTintParamName, DesiredPaintTint);
			DynamicMat->SetVectorParameterValue(LogoTintParamName, DesiredLogoTint);
			DynamicMaterialArray.Add(DynamicMat);
		}
	}
}

void AMyNPC::SpawnDefaultLoadoutFromRow(const FMyNPCTableRowData& InRowData)
{
	if (HasAuthority() == false || InventoryComponent == nullptr || EquipmentComponent == nullptr)
	{
		return;
	}

	if (InRowData.DefaultWeaponRowName.IsNone() == false)
	{
		const int32 AddedInstanceId = InventoryComponent->AddItem(InRowData.DefaultWeaponRowName, 1);
		if (AddedInstanceId != INDEX_NONE && EquipmentComponent->GetEquippedWeapon() == nullptr)
		{
			EquipmentComponent->AssignItemToSlot(0, AddedInstanceId);
			EquipmentComponent->ActivateSlot(0);
		}
	}

	if (InRowData.DefaultThrowableRowName.IsNone() == false)
	{
		InventoryComponent->AddItem(InRowData.DefaultThrowableRowName, 2);
	}
}

void AMyNPC::OnRep_NPCRowName()
{
	ApplyNPCRowConfiguration(false);
}

void AMyNPC::OnMeshAnimInitialized()
{
	AMyWeapon* CurrentWeapon = GetEquippedWeapon();
	if (GetMesh())
	{
		ApplyEquippedAnimInstanceFlag(GetMesh()->GetAnimInstance(), IsValid(CurrentWeapon));
	}
}

void AMyNPC::OnEquipmentEquippedWeaponChanged()
{
	AMyWeapon* CurrentWeapon = GetEquippedWeapon();
	const bool bWeaponChanged = (PreviousEquippedWeapon.Get() != CurrentWeapon);
	PreviousEquippedWeapon = CurrentWeapon;
	RefreshNPCWeaponAnimation(bWeaponChanged);
}

void AMyNPC::RefreshNPCWeaponAnimation(bool bInPlayEquipMontage)
{
	if (IsAlive() == false)
	{
		return;
	}

	RefreshThirdPersonWeaponAnimLayer(GetEquippedWeapon(), CachedDefaultThirdPersonAnimClass, bInPlayEquipMontage);
}

void AMyNPC::NotifyDamagedByActor(AActor* InInstigatorActor, float InDamageAmount)
{
	if (HasAuthority() == false || IsAlive() == false || IsValid(InInstigatorActor) == false)
	{
		return;
	}

	if (AMyAIController* MyAICon = GetController<AMyAIController>())
	{
		MyAICon->OnNPCDamagedByActor(InInstigatorActor);
	}
}

void AMyNPC::GetActorEyesViewPoint(FVector& OutLocation, FRotator& OutRotation) const
{
	OutLocation = GetPawnViewLocation();
	if (bUseCachedShotAimRotation)
	{
		OutRotation = CachedShotAimRotation;
		return;
	}

	OutRotation = GetActorRotation();
	if (const AController* OwnerController = GetController())
	{
		OutRotation = OwnerController->GetControlRotation();
	}
}

FRotator AMyNPC::ComputeAimRotationTowardTarget(const FVector& InEyeLocation, bool bInApplySpread) const
{
	FRotator ResultRotation = GetActorRotation();
	if (const AController* OwnerController = GetController())
	{
		ResultRotation = OwnerController->GetControlRotation();
	}

	if (const AMyAIController* MyAICon = GetController<AMyAIController>())
	{
		if (const AActor* CurrentTarget = MyAICon->GetCurrentCombatTarget())
		{
			FVector TargetAimPoint = CurrentTarget->GetActorLocation() + FVector(0.0f, 0.0f, 36.0f);
			if (const APawn* TargetPawn = Cast<APawn>(CurrentTarget))
			{
				TargetAimPoint = FMath::Lerp(TargetPawn->GetActorLocation(), TargetPawn->GetPawnViewLocation(), 0.65f);
			}

			const FVector BaseDir = (TargetAimPoint - InEyeLocation).GetSafeNormal();
			if (BaseDir.IsNearlyZero() == false)
			{
				if (bInApplySpread && AimErrorHalfAngleDeg > KINDA_SMALL_NUMBER)
				{
					const float HalfRad = FMath::DegreesToRadians(AimErrorHalfAngleDeg);
					ResultRotation = FMath::VRandCone(BaseDir, HalfRad).Rotation();
				}
				else
				{
					ResultRotation = BaseDir.Rotation();
				}
			}
		}
	}

	return ResultRotation;
}

bool AMyNPC::NeedsWeaponReload() const
{
	const AMyWeapon* Weapon = GetEquippedWeapon();
	return IsValid(Weapon) && Weapon->HasAmmo() == false;
}

bool AMyNPC::IsReloadingWeapon() const
{
	return AbilitySystemComponent != nullptr &&
		AbilitySystemComponent->HasMatchingGameplayTag(MyGameplayTags::State_Weapon_Reloading);
}

bool AMyNPC::TryFireEquippedWeapon()
{
	if (HasAuthority() == false || IsAlive() == false || AbilitySystemComponent == nullptr)
	{
		return false;
	}

	AMyWeapon* Weapon = GetEquippedWeapon();
	if (IsValid(Weapon) == false || Weapon->HasAmmo() == false)
	{
		return false;
	}

	const TSubclassOf<UGameplayAbility> FireAbilityClass = Weapon->GetFireAbilityClass();
	if (FireAbilityClass == nullptr)
	{
		return false;
	}

	CachedShotAimRotation = ComputeAimRotationTowardTarget(GetPawnViewLocation(), true);
	TGuardValue<bool> ScopedShotAimGuard(bUseCachedShotAimRotation, true);
	return AbilitySystemComponent->TryActivateAbilityByClass(FireAbilityClass);
}

bool AMyNPC::TryReloadEquippedWeapon()
{
	if (HasAuthority() == false || IsAlive() == false || AbilitySystemComponent == nullptr)
	{
		return false;
	}

	AMyWeapon* Weapon = GetEquippedWeapon();
	if (IsValid(Weapon) == false || Weapon->NeedsReload() == false)
	{
		return false;
	}

	const TSubclassOf<UGameplayAbility> ReloadAbilityClass = Weapon->GetReloadAbilityClass();
	return ReloadAbilityClass != nullptr && AbilitySystemComponent->TryActivateAbilityByClass(ReloadAbilityClass);
}

void AMyNPC::OnHealthAttributeSetOutOfHealth(AActor* InInstigator, AActor* InCauser, float InDamageMagnitude)
{
	if (bIsDead)
	{
		return;
	}

	bIsDead = true;

	if (HasAuthority())
	{
		if (AbilitySystemComponent)
		{
			AbilitySystemComponent->CancelAllAbilities();
		}

		if (AMyAIController* MyAICon = GetController<AMyAIController>())
		{
			MyAICon->ClearFocus(EAIFocusPriority::Gameplay);
			MyAICon->StopMovement();
			if (UBrainComponent* BrainComp = MyAICon->GetBrainComponent())
			{
				BrainComp->StopLogic(TEXT("NPC Dead"));
			}
		}

		if (AMyWeapon* CurrentWeapon = GetEquippedWeapon())
		{
			CurrentWeapon->SetLifeSpan(6.0f);
		}

		MulticastOnDeath();
		SetLifeSpan(6.0f);
	}
}

void AMyNPC::MulticastOnDeath_Implementation()
{
	bIsDead = true;

	if (UCapsuleComponent* CapsuleComp = GetCapsuleComponent())
	{
		CapsuleComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
	{
		MoveComp->StopMovementImmediately();
		MoveComp->DisableMovement();
	}

	if (AMyWeapon* CurrentWeapon = GetEquippedWeapon())
	{
		CurrentWeapon->SetActorHiddenInGame(true);
	}

	if (USkeletalMeshComponent* MeshComp = GetMesh())
	{
		MeshComp->SetCollisionProfileName(TEXT("Ragdoll"));
		MeshComp->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
		MeshComp->SetAllBodiesSimulatePhysics(true);
		MeshComp->SetSimulatePhysics(true);
		MeshComp->WakeAllRigidBodies();
	}
}
