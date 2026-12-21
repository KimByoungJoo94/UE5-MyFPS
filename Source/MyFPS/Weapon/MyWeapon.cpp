#include "Weapon/MyWeapon.h"

#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"
#include "UObject/ConstructorHelpers.h"

#include "Ability/MyFireAbility.h"
#include "Effect/MyDamageGameplayEffect.h"

#define LOCTEXT_NAMESPACE "MyWeapon"

AMyWeapon::AMyWeapon()
{
	bReplicates = true;
	bNetUseOwnerRelevancy = true;
	SetReplicateMovement(true);

	WeaponMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("WeaponMeshComponent"));
	SetRootComponent(WeaponMeshComponent);
	WeaponMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	WeaponMeshComponent->SetGenerateOverlapEvents(false);

	static const ConstructorHelpers::FObjectFinder<USkeletalMesh> PistolMeshAsset(TEXT("/Game/Weapons/Pistol/Meshes/SKM_Pistol.SKM_Pistol"));
	if (PistolMeshAsset.Succeeded())
	{
		WeaponMeshComponent->SetSkeletalMeshAsset(PistolMeshAsset.Object);
	}

	static const ConstructorHelpers::FObjectFinder<UAnimMontage> PistolFireMontageAsset(
		TEXT("/Game/Characters/Mannequins/Anims/Pistol/MM_Pistol_Fire_Montage.MM_Pistol_Fire_Montage"));
	if (PistolFireMontageAsset.Succeeded())
	{
		CharacterFireMontage = PistolFireMontageAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<USoundBase> DefaultFireSoundAsset(
		TEXT("/Game/Weapons/GrenadeLauncher/Audio/FirstPersonTemplateWeaponFire02.FirstPersonTemplateWeaponFire02"));
	if (DefaultFireSoundAsset.Succeeded())
	{
		FireSound = DefaultFireSoundAsset.Object;
	}

	WeaponDisplayName = LOCTEXT("DefaultWeaponName", "Pistol");
	FireAbilityClass = UMyFireAbility::StaticClass();
	DamageGameplayEffectClass = UMyDamageGameplayEffect::StaticClass();
	CurrentAmmo = MaxMagazineAmmo;
}

void AMyWeapon::BeginPlay()
{
	Super::BeginPlay();

	if (HasAuthority() && bAmmoInitialized == false)
	{
		CurrentAmmo = FMath::Max(1, MaxMagazineAmmo);
		bAmmoInitialized = true;
		OnRep_CurrentAmmo();
	}
}

void AMyWeapon::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMyWeapon, CurrentAmmo);
}

FVector AMyWeapon::GetMuzzleLocation() const
{
	if (WeaponMeshComponent && WeaponMeshComponent->DoesSocketExist(MuzzleSocketName))
	{
		return WeaponMeshComponent->GetSocketLocation(MuzzleSocketName);
	}

	return GetActorLocation();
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

void AMyWeapon::PlayFireFXLocal(const FVector& InImpactPoint, bool bInHitCharacter) const
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const FVector MuzzleLocation = GetMuzzleLocation();
	if (FireSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, FireSound, MuzzleLocation);
	}

#if ENABLE_DRAW_DEBUG
	if (bDrawDebugTrace)
	{
		if (const UWorld* World = GetWorld())
		{
			const FColor LineColor = bInHitCharacter ? FColor::Red : FColor::Yellow;
			const FColor ImpactColor = bInHitCharacter ? FColor::Red : FColor::Orange;
			DrawDebugLine(World, MuzzleLocation, InImpactPoint, LineColor, false, DebugTraceDuration, 0, 0.8f);
			DrawDebugPoint(World, InImpactPoint, 8.0f, ImpactColor, false, DebugTraceDuration);
		}
	}
#endif
}

void AMyWeapon::MulticastPlayFireFX_Implementation(FVector_NetQuantize InImpactPoint, bool bInHitCharacter)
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

	PlayFireFXLocal(FVector(InImpactPoint), bInHitCharacter);
}

void AMyWeapon::OnRep_CurrentAmmo()
{
	OnAmmoChanged.Broadcast(CurrentAmmo, MaxMagazineAmmo);
}

#undef LOCTEXT_NAMESPACE
