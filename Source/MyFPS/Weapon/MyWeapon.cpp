#include "Weapon/MyWeapon.h"

#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/MeshComponent.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/CollisionProfile.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

#include "Ability/MyFireAbility.h"
#include "Ability/MyReloadAbility.h"
#include "Character/MyCharacter.h"
#include "Common/MyGameplayTags.h"
#include "Data/DataAsset/MyWeaponAnimDataAsset.h"
#include "Data/DataTable/MyItemTableRowData.h"
#include "Data/DataTable/MyWeaponAttackTableRowData.h"
#include "Data/DataTable/MyWeaponRecoilTableRowData.h"
#include "Effect/MyDamageGameplayEffect.h"
#include "Subsystem/MyGameDataSubsystem.h"
#include "Subsystem/MyWeaponAttackSubsystem.h"

#define LOCTEXT_NAMESPACE "MyWeapon"

AMyWeapon::AMyWeapon()
{
	bReplicates = true;
	bNetUseOwnerRelevancy = true;
	SetReplicateMovement(true);

	RootSceneComponent = CreateDefaultSubobject<USceneComponent>(TEXT("RootSceneComponent"));
	SetRootComponent(RootSceneComponent);

	FirstPersonMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("FirstPersonMeshComponent"));
	FirstPersonMeshComponent->SetupAttachment(RootSceneComponent);
	FirstPersonMeshComponent->SetOnlyOwnerSee(true);
	FirstPersonMeshComponent->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMeshComponent->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	FirstPersonMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FirstPersonMeshComponent->SetGenerateOverlapEvents(false);
	FirstPersonMeshComponent->SetCastShadow(false);

	ThirdPersonMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("ThirdPersonMeshComponent"));
	ThirdPersonMeshComponent->SetupAttachment(RootSceneComponent);
	ThirdPersonMeshComponent->SetOwnerNoSee(true);
	ThirdPersonMeshComponent->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;
	ThirdPersonMeshComponent->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	ThirdPersonMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	ThirdPersonMeshComponent->SetGenerateOverlapEvents(false);

	static const ConstructorHelpers::FObjectFinder<USkeletalMesh> PistolMeshAsset(TEXT("/Game/Weapons/Pistol/Meshes/SKM_Pistol.SKM_Pistol"));
	if (PistolMeshAsset.Succeeded())
	{
		FirstPersonMeshComponent->SetSkeletalMeshAsset(PistolMeshAsset.Object);
		ThirdPersonMeshComponent->SetSkeletalMeshAsset(PistolMeshAsset.Object);
	}

	static const ConstructorHelpers::FObjectFinder<USoundBase> DefaultFireSoundAsset(
		TEXT("/Game/Weapons/GrenadeLauncher/Audio/FirstPersonTemplateWeaponFire02.FirstPersonTemplateWeaponFire02"));
	if (DefaultFireSoundAsset.Succeeded())
	{
		FireSound = DefaultFireSoundAsset.Object;
	}

	WeaponTypeTag = MyGameplayTags::Weapon_Type_Pistol;
	WeaponDisplayName = LOCTEXT("DefaultWeaponName", "Pistol");
	FireAbilityClass = UMyFireAbility::StaticClass();
	ReloadAbilityClass = UMyReloadAbility::StaticClass();
	DamageGameplayEffectClass = UMyDamageGameplayEffect::StaticClass();
	CurrentAmmo = MaxMagazineAmmo;
	CurrentFireMode = GetDefaultFireMode();
}

void AMyWeapon::BeginPlay()
{
	Super::BeginPlay();

	LastAimVisualAlpha = -1.0f;
	SetAimVisualAlpha(0.0f);

	if (HasAuthority())
	{
		if (bAmmoInitialized == false)
		{
			CurrentAmmo = FMath::Max(1, MaxMagazineAmmo);
			bAmmoInitialized = true;
			OnRep_CurrentAmmo();
		}

		if (bFireModeInitialized == false)
		{
			CurrentFireMode = GetDefaultFireMode();
			bFireModeInitialized = true;
			OnRep_CurrentFireMode();
		}
	}

	if (HasAuthority() == false)
	{
		if (ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner()))
		{
			AttachMeshesToCharacter(OwnerCharacter);
		}
	}

	if (UMyWeaponAttackSubsystem* AttackSubsystem = UMyWeaponAttackSubsystem::Get(this))
	{
		AttackSubsystem->PreloadAttackRowAssets(ResolveWeaponAttackRowName());
	}
}

void AMyWeapon::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	DetachMeshesFromCharacter();

	Super::EndPlay(EndPlayReason);
}

void AMyWeapon::OnRep_Owner()
{
	Super::OnRep_Owner();

	if (ACharacter* OwnerCharacter = Cast<ACharacter>(GetOwner()))
	{
		AttachMeshesToCharacter(OwnerCharacter);
	}
}

void AMyWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMyWeapon, ItemRowName);
	DOREPLIFETIME(AMyWeapon, OverrideAttackRowName);
	DOREPLIFETIME(AMyWeapon, OverrideRecoilRowName);
	DOREPLIFETIME(AMyWeapon, CurrentAmmo);
	DOREPLIFETIME(AMyWeapon, CurrentFireMode);
}

void AMyWeapon::InitializeItemRowName(FName InItemRowName)
{
	if (HasAuthority())
	{
		ItemRowName = InItemRowName;
		if (UMyWeaponAttackSubsystem* AttackSubsystem = UMyWeaponAttackSubsystem::Get(this))
		{
			AttackSubsystem->PreloadAttackRowAssets(ResolveWeaponAttackRowName());
		}
	}
}

void AMyWeapon::SetOverrideAttackRowName(FName InAttackRowName)
{
	if (HasAuthority())
	{
		OverrideAttackRowName = InAttackRowName;
	}
}

const FMyItemTableRowData* AMyWeapon::FindMatchingWeaponItemRowData() const
{
	const FMyItemTableRowData* ItemRowData = ItemRowName.IsNone() == false
		? UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, ItemRowName)
		: nullptr;
	if (ItemRowData == nullptr)
	{
		if (const UDataTable* ItemDataTable = UMyGameDataSubsystem::FindDataTable<FMyItemTableRowData>(this))
		{
			const UClass* CurrentWeaponClass = GetClass();
			for (const TPair<FName, uint8*>& RowPair : ItemDataTable->GetRowMap())
			{
				const FMyItemTableRowData* CandidateRow = reinterpret_cast<const FMyItemTableRowData*>(RowPair.Value);
				if (CandidateRow &&
					CandidateRow->ItemType == EMyItemType::Weapon &&
					CandidateRow->WeaponData.WeaponClass == CurrentWeaponClass)
				{
					ItemRowData = CandidateRow;
					break;
				}
			}
		}
	}

	return (ItemRowData && ItemRowData->ItemType == EMyItemType::Weapon) ? ItemRowData : nullptr;
}

FName AMyWeapon::ResolveWeaponAttackRowName() const
{
	if (OverrideAttackRowName.IsNone() == false)
	{
		return OverrideAttackRowName;
	}

	if (const FMyItemTableRowData* ItemRowData = FindMatchingWeaponItemRowData())
	{
		if (ItemRowData->WeaponData.AttackRowName.IsNone() == false)
		{
			return ItemRowData->WeaponData.AttackRowName;
		}
	}

	return DefaultAttackRowName;
}

const FMyWeaponAttackTableRowData* AMyWeapon::ResolveWeaponAttackData() const
{
	const FName ResolvedRowName = ResolveWeaponAttackRowName();
	if (ResolvedRowName.IsNone())
	{
		return nullptr;
	}

	return UMyGameDataSubsystem::FindDataRow<FMyWeaponAttackTableRowData>(this, ResolvedRowName);
}

float AMyWeapon::GetBaseDamage() const
{
	if (const FMyWeaponAttackTableRowData* AttackData = ResolveWeaponAttackData())
	{
		return AttackData->bApplyDamage ? AttackData->BaseDamage : 0.0f;
	}

	return BaseDamage;
}

float AMyWeapon::GetMaxRange() const
{
	if (const FMyWeaponAttackTableRowData* AttackData = ResolveWeaponAttackData())
	{
		return AttackData->MaxRange;
	}

	return MaxRange;
}

void AMyWeapon::SetOverrideRecoilRowName(FName InRecoilRowName)
{
	if (HasAuthority())
	{
		OverrideRecoilRowName = InRecoilRowName;
	}
}

FName AMyWeapon::ResolveWeaponRecoilRowName(const UAbilitySystemComponent* InAbilitySystemComponent) const
{
	if (OverrideRecoilRowName.IsNone() == false)
	{
		return OverrideRecoilRowName;
	}

	const FMyItemTableRowData* ItemRowData = FindMatchingWeaponItemRowData();
	if (ItemRowData == nullptr)
	{
		return NAME_None;
	}

	const FMyWeaponItemData& WeaponData = ItemRowData->WeaponData;
	if (InAbilitySystemComponent != nullptr && WeaponData.StateRecoilRowMap.IsEmpty() == false)
	{
		static const FGameplayTag PriorityStateTagArray[] =
		{
			MyGameplayTags::State_Weapon_BreathExhausted,
			MyGameplayTags::State_Weapon_HoldingBreath,
			MyGameplayTags::State_Weapon_Aiming,
			MyGameplayTags::State_Movement_Crouching,
			MyGameplayTags::State_Movement_Sliding,
			MyGameplayTags::State_Movement_Sprinting
		};

		for (const FGameplayTag& StateTag : PriorityStateTagArray)
		{
			if (InAbilitySystemComponent->HasMatchingGameplayTag(StateTag))
			{
				if (const FName* FoundRowName = WeaponData.StateRecoilRowMap.Find(StateTag))
				{
					if (FoundRowName->IsNone() == false)
					{
						return *FoundRowName;
					}
				}
			}
		}

		for (const TPair<FGameplayTag, FName>& StatePair : WeaponData.StateRecoilRowMap)
		{
			if (StatePair.Key.IsValid() &&
				StatePair.Value.IsNone() == false &&
				InAbilitySystemComponent->HasMatchingGameplayTag(StatePair.Key))
			{
				return StatePair.Value;
			}
		}
	}

	return WeaponData.DefaultRecoilRowName;
}

const FMyWeaponRecoilTableRowData* AMyWeapon::ResolveWeaponRecoilData(
	const UAbilitySystemComponent* InAbilitySystemComponent) const
{
	const FName ResolvedRowName = ResolveWeaponRecoilRowName(InAbilitySystemComponent);
	if (ResolvedRowName.IsNone())
	{
		return nullptr;
	}

	return UMyGameDataSubsystem::FindDataRow<FMyWeaponRecoilTableRowData>(this, ResolvedRowName);
}

bool AMyWeapon::AttachMeshesToCharacter(ACharacter* InCharacter)
{
	if (IsValid(InCharacter) == false)
	{
		return false;
	}

	USkeletalMeshComponent* ThirdPersonCharMesh = InCharacter->GetMesh();
	if (ThirdPersonCharMesh == nullptr || ThirdPersonMeshComponent == nullptr)
	{
		return false;
	}

	AttachToActor(InCharacter, FAttachmentTransformRules::SnapToTargetNotIncludingScale);

	const FName ResolvedThirdPersonSocket = ThirdPersonCharMesh->DoesSocketExist(EquipSocketName)
		? EquipSocketName
		: NAME_None;
	ThirdPersonMeshComponent->AttachToComponent(
		ThirdPersonCharMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, ResolvedThirdPersonSocket);
	ThirdPersonMeshComponent->SetRelativeTransform(EquipRelativeTransform);

	const AMyCharacter* MyCharacter = Cast<AMyCharacter>(InCharacter);
	USkeletalMeshComponent* FirstPersonCharMesh = MyCharacter ? MyCharacter->GetFirstPersonMesh() : nullptr;
	if (FirstPersonMeshComponent)
	{
		if (FirstPersonCharMesh)
		{
			const FName ResolvedFirstPersonSocket = FirstPersonCharMesh->DoesSocketExist(FirstPersonEquipSocketName)
				? FirstPersonEquipSocketName
				: NAME_None;
			FirstPersonMeshComponent->SetHiddenInGame(false);
			FirstPersonMeshComponent->AttachToComponent(
				FirstPersonCharMesh, FAttachmentTransformRules::SnapToTargetNotIncludingScale, ResolvedFirstPersonSocket);
			FirstPersonMeshComponent->SetRelativeTransform(FirstPersonEquipRelativeTransform);
		}
		else
		{
			FirstPersonMeshComponent->SetHiddenInGame(true);
		}
	}

	LastAimVisualAlpha = -1.0f;
	SetAimVisualAlpha(0.0f);
	return true;
}

void AMyWeapon::DetachMeshesFromCharacter()
{
	LastAimVisualAlpha = -1.0f;
	SetAimVisualAlpha(0.0f);
	if (FirstPersonMeshComponent && FirstPersonMeshComponent->GetAttachParent() != RootSceneComponent)
	{
		if (RootSceneComponent)
		{
			FirstPersonMeshComponent->AttachToComponent(RootSceneComponent, FAttachmentTransformRules::KeepRelativeTransform);
		}
		else
		{
			FirstPersonMeshComponent->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		}
	}

	if (ThirdPersonMeshComponent && ThirdPersonMeshComponent->GetAttachParent() != RootSceneComponent)
	{
		if (RootSceneComponent)
		{
			ThirdPersonMeshComponent->AttachToComponent(RootSceneComponent, FAttachmentTransformRules::KeepRelativeTransform);
		}
		else
		{
			ThirdPersonMeshComponent->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		}
	}
}

USkeletalMeshComponent* AMyWeapon::ResolveActiveMuzzleMeshComponent(bool& OutIsFirstPerson) const
{
	const APawn* OwnerPawn = GetInstigator() ? GetInstigator() : Cast<APawn>(GetOwner());
	OutIsFirstPerson = OwnerPawn && OwnerPawn->IsLocallyControlled() &&
		FirstPersonMeshComponent && FirstPersonMeshComponent->bHiddenInGame == false;

	USkeletalMeshComponent* ActiveMesh = OutIsFirstPerson
		? FirstPersonMeshComponent.Get()
		: ThirdPersonMeshComponent.Get();
	if (ActiveMesh == nullptr)
	{
		ActiveMesh = ThirdPersonMeshComponent ? ThirdPersonMeshComponent.Get() : FirstPersonMeshComponent.Get();
		OutIsFirstPerson = (ActiveMesh == FirstPersonMeshComponent.Get());
	}

	return ActiveMesh;
}

FVector AMyWeapon::GetMuzzleLocation() const
{
	bool bIsFirstPerson = false;
	USkeletalMeshComponent* ActiveMesh = ResolveActiveMuzzleMeshComponent(bIsFirstPerson);
	if (ActiveMesh && ActiveMesh->DoesSocketExist(MuzzleSocketName))
	{
		return ActiveMesh->GetSocketLocation(MuzzleSocketName);
	}

	return GetActorLocation();
}

bool AMyWeapon::TryGetFirstPersonAimTransform(FTransform& OutTransform) const
{
	if (FirstPersonMeshComponent == nullptr || AimSightSocketName.IsNone())
	{
		return false;
	}

	if (FirstPersonMeshComponent->DoesSocketExist(AimSightSocketName) == false)
	{
		return false;
	}

	OutTransform = FirstPersonMeshComponent->GetSocketTransform(AimSightSocketName, RTS_World);
	return true;
}

void AMyWeapon::SetAimVisualAlpha(float InAimAlpha)
{
	const float ClampedAlpha = FMath::Clamp(InAimAlpha, 0.0f, 1.0f);
	if (FMath::IsNearlyEqual(LastAimVisualAlpha, ClampedAlpha, 0.002f))
	{
		return;
	}

	LastAimVisualAlpha = ClampedAlpha;

	static const FName AimAlphaParamName(TEXT("AimAlpha"));
	if (FirstPersonMeshComponent)
	{
		FirstPersonMeshComponent->SetScalarParameterValueOnMaterials(AimAlphaParamName, ClampedAlpha);

		TArray<USceneComponent*> AttachedChildArray;
		FirstPersonMeshComponent->GetChildrenComponents(true, AttachedChildArray);
		for (USceneComponent* ChildComp : AttachedChildArray)
		{
			if (UMeshComponent* ChildMeshComp = Cast<UMeshComponent>(ChildComp))
			{
				ChildMeshComp->SetVisibility(ClampedAlpha > 0.20f);
				ChildMeshComp->SetScalarParameterValueOnMaterials(AimAlphaParamName, ClampedAlpha);
			}
		}
	}
}

const FMyWeaponAnimSet* AMyWeapon::ResolveWeaponAnimSet() const
{
	const UMyWeaponAnimDataAsset* WeaponAnimDataAsset = UMyGameDataSubsystem::FindDataAsset<UMyWeaponAnimDataAsset>(this);
	return WeaponAnimDataAsset ? WeaponAnimDataAsset->FindAnimSet(WeaponTypeTag) : nullptr;
}

TSubclassOf<UAnimInstance> AMyWeapon::GetFirstPersonAnimInstanceClass() const
{
	const FMyWeaponAnimSet* AnimSet = ResolveWeaponAnimSet();
	return AnimSet ? AnimSet->FirstPersonAnimClass : nullptr;
}

TSubclassOf<UAnimInstance> AMyWeapon::GetThirdPersonAnimInstanceClass() const
{
	const FMyWeaponAnimSet* AnimSet = ResolveWeaponAnimSet();
	return AnimSet ? AnimSet->ThirdPersonAnimClass : nullptr;
}

UAnimMontage* AMyWeapon::GetFirstPersonEquipMontage() const
{
	const FMyWeaponAnimSet* AnimSet = ResolveWeaponAnimSet();
	if (AnimSet == nullptr)
	{
		return nullptr;
	}

	return AnimSet->FirstPersonEquipMontage ? AnimSet->FirstPersonEquipMontage.Get() : AnimSet->ThirdPersonEquipMontage.Get();
}

UAnimMontage* AMyWeapon::GetThirdPersonEquipMontage() const
{
	const FMyWeaponAnimSet* AnimSet = ResolveWeaponAnimSet();
	return AnimSet ? AnimSet->ThirdPersonEquipMontage.Get() : nullptr;
}

UAnimMontage* AMyWeapon::GetFirstPersonFireMontage() const
{
	const FMyWeaponAnimSet* AnimSet = ResolveWeaponAnimSet();
	if (AnimSet == nullptr)
	{
		return nullptr;
	}

	return AnimSet->FirstPersonFireMontage ? AnimSet->FirstPersonFireMontage.Get() : AnimSet->ThirdPersonFireMontage.Get();
}

UAnimMontage* AMyWeapon::GetCharacterFireMontage() const
{
	const FMyWeaponAnimSet* AnimSet = ResolveWeaponAnimSet();
	return AnimSet ? AnimSet->ThirdPersonFireMontage.Get() : nullptr;
}

UAnimMontage* AMyWeapon::GetFirstPersonReloadMontage() const
{
	const FMyWeaponAnimSet* AnimSet = ResolveWeaponAnimSet();
	if (AnimSet == nullptr)
	{
		return nullptr;
	}

	return AnimSet->FirstPersonReloadMontage ? AnimSet->FirstPersonReloadMontage.Get() : AnimSet->ThirdPersonReloadMontage.Get();
}

UAnimMontage* AMyWeapon::GetCharacterReloadMontage() const
{
	const FMyWeaponAnimSet* AnimSet = ResolveWeaponAnimSet();
	return AnimSet ? AnimSet->ThirdPersonReloadMontage.Get() : nullptr;
}

float AMyWeapon::GetEquipDuration() const
{
	const FMyWeaponAnimSet* AnimSet = ResolveWeaponAnimSet();
	return AnimSet ? FMath::Max(0.05f, AnimSet->EquipDuration) : 0.35f;
}

EMyWeaponFireMode AMyWeapon::GetDefaultFireMode() const
{
	return SupportedFireModeArray.Num() > 0 ? SupportedFireModeArray[0] : EMyWeaponFireMode::Single;
}

void AMyWeapon::InitializeFireMode(EMyWeaponFireMode InFireMode)
{
	if (HasAuthority() == false)
	{
		return;
	}

	CurrentFireMode = SupportsFireMode(InFireMode) ? InFireMode : GetDefaultFireMode();
	bFireModeInitialized = true;
	OnRep_CurrentFireMode();
}

bool AMyWeapon::CycleFireMode()
{
	if (HasAuthority() == false || SupportedFireModeArray.Num() <= 1)
	{
		return false;
	}

	const int32 CurrentIndex = SupportedFireModeArray.IndexOfByKey(CurrentFireMode);
	const int32 NextIndex = (CurrentIndex == INDEX_NONE) ? 0 : ((CurrentIndex + 1) % SupportedFireModeArray.Num());
	const EMyWeaponFireMode NextFireMode = SupportedFireModeArray[NextIndex];
	if (CurrentFireMode == NextFireMode)
	{
		return false;
	}

	CurrentFireMode = NextFireMode;
	bFireModeInitialized = true;
	OnRep_CurrentFireMode();
	return true;
}

float AMyWeapon::GetReloadDuration() const
{
	const FMyWeaponAnimSet* AnimSet = ResolveWeaponAnimSet();
	if (AnimSet == nullptr)
	{
		return 0.0f;
	}

	if (AnimSet->ReloadDuration > 0.0f)
	{
		return AnimSet->ReloadDuration;
	}

	if (AnimSet->FirstPersonReloadMontage)
	{
		return FMath::Max(0.0f, AnimSet->FirstPersonReloadMontage->GetPlayLength());
	}

	if (AnimSet->ThirdPersonReloadMontage)
	{
		return FMath::Max(0.0f, AnimSet->ThirdPersonReloadMontage->GetPlayLength());
	}

	return 0.0f;
}

bool AMyWeapon::ConsumeAmmo(int32 InAmount)
{
	if (HasAuthority() == false || InAmount <= 0 || CurrentAmmo < InAmount)
	{
		return false;
	}

	CurrentAmmo = FMath::Max(0, CurrentAmmo - InAmount);
	OnRep_CurrentAmmo();
	return true;
}

int32 AMyWeapon::AddAmmo(int32 InAmount)
{
	if (HasAuthority() == false || InAmount <= 0)
	{
		return 0;
	}

	const int32 ClampedMaxAmmo = FMath::Max(1, MaxMagazineAmmo);
	const int32 PreviousAmmo = CurrentAmmo;
	CurrentAmmo = FMath::Clamp(CurrentAmmo + InAmount, 0, ClampedMaxAmmo);
	const int32 AddedAmmo = CurrentAmmo - PreviousAmmo;
	if (AddedAmmo > 0)
	{
		OnRep_CurrentAmmo();
	}

	return AddedAmmo;
}

void AMyWeapon::InitializeAmmo(int32 InAmmo)
{
	if (HasAuthority() == false)
	{
		return;
	}

	CurrentAmmo = FMath::Clamp(InAmmo, 0, FMath::Max(1, MaxMagazineAmmo));
	bAmmoInitialized = true;
	OnRep_CurrentAmmo();
}

void AMyWeapon::RefillMagazine()
{
	if (HasAuthority() == false)
	{
		return;
	}

	CurrentAmmo = FMath::Max(1, MaxMagazineAmmo);
	OnRep_CurrentAmmo();
}

void AMyWeapon::PlayFireFXLocal(FName InAttackRowName, const TArray<FVector>& InImpactPointArray) const
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	bool bUseFirstPersonPrimitive = false;
	USkeletalMeshComponent* ActiveMuzzleMesh = ResolveActiveMuzzleMeshComponent(bUseFirstPersonPrimitive);
	const FVector FallbackMuzzleLocation = GetMuzzleLocation();

	if (UMyWeaponAttackSubsystem* AttackSubsystem = UMyWeaponAttackSubsystem::Get(this))
	{
		const FName EffectiveAttackRowName = InAttackRowName.IsNone() == false
			? InAttackRowName
			: ResolveWeaponAttackRowName();
		AttackSubsystem->PlayWeaponFireAttackFX(
			EffectiveAttackRowName,
			ActiveMuzzleMesh,
			MuzzleSocketName,
			bUseFirstPersonPrimitive,
			FallbackMuzzleLocation,
			InImpactPointArray,
			FireSound,
			bDrawDebugTrace,
			DebugTraceDuration);
		return;
	}

	if (FireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, FallbackMuzzleLocation);
	}
}

void AMyWeapon::MulticastPlayFireFX_Implementation(FName InAttackRowName, const TArray<FVector_NetQuantize>& InImpactPointArray)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const APawn* InstigatorPawn = GetInstigator();
	if (InstigatorPawn && InstigatorPawn->IsLocallyControlled() && HasAuthority() == false)
	{
		return;
	}

	TArray<FVector> ImpactPointArray;
	ImpactPointArray.Reserve(InImpactPointArray.Num());
	for (const FVector_NetQuantize& QuantizedPoint : InImpactPointArray)
	{
		ImpactPointArray.Add(FVector(QuantizedPoint));
	}

	PlayFireFXLocal(InAttackRowName, ImpactPointArray);
}

void AMyWeapon::OnRep_CurrentAmmo()
{
	OnAmmoChanged.Broadcast(CurrentAmmo, MaxMagazineAmmo);
}

void AMyWeapon::OnRep_CurrentFireMode()
{
	OnFireModeChanged.Broadcast(CurrentFireMode);
}

#undef LOCTEXT_NAMESPACE
