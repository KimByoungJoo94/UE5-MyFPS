#include "Weapon/MyGrenadeProjectile.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "Math/RotationMatrix.h"
#include "Net/UnrealNetwork.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#include "Character/MyCharacter.h"
#include "Common/MyGameplayTags.h"
#include "Data/DataTable/MyItemTableRowData.h"
#include "Effect/MyDamageGameplayEffect.h"
#include "Subsystem/MyGameDataSubsystem.h"
#include "Subsystem/MyWeaponAttackSubsystem.h"

AMyGrenadeProjectile::AMyGrenadeProjectile()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	bReplicates = true;
	SetReplicateMovement(true);

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
	CollisionComponent->InitSphereRadius(5.5f);
	CollisionComponent->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CollisionComponent->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	CollisionComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	CollisionComponent->SetGenerateOverlapEvents(false);
	CollisionComponent->SetCanEverAffectNavigation(false);
	SetRootComponent(CollisionComponent);

	GrenadeMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GrenadeMeshComponent"));
	GrenadeMeshComponent->SetupAttachment(CollisionComponent);
	GrenadeMeshComponent->SetRelativeLocation(MeshPivotCenterOffset * AppliedMeshScale.Z);
	GrenadeMeshComponent->SetRelativeScale3D(AppliedMeshScale);
	GrenadeMeshComponent->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::None;
	GrenadeMeshComponent->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	GrenadeMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GrenadeMeshComponent->SetGenerateOverlapEvents(false);
	GrenadeMeshComponent->SetCanEverAffectNavigation(false);

	FirstPersonGrenadeMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("FirstPersonGrenadeMeshComponent"));
	FirstPersonGrenadeMeshComponent->SetupAttachment(CollisionComponent);
	FirstPersonGrenadeMeshComponent->SetRelativeScale3D(AppliedMeshScale);
	FirstPersonGrenadeMeshComponent->SetOnlyOwnerSee(true);
	FirstPersonGrenadeMeshComponent->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonGrenadeMeshComponent->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	FirstPersonGrenadeMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FirstPersonGrenadeMeshComponent->SetGenerateOverlapEvents(false);
	FirstPersonGrenadeMeshComponent->SetCanEverAffectNavigation(false);
	FirstPersonGrenadeMeshComponent->SetCastShadow(false);
	FirstPersonGrenadeMeshComponent->SetHiddenInGame(true);

	static const ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultGrenadeMeshAsset(
		TEXT("/Game/Weapons/Grenade/Mesh/SM_grenade.SM_grenade"));
	if (DefaultGrenadeMeshAsset.Succeeded())
	{
		GrenadeMeshComponent->SetStaticMesh(DefaultGrenadeMeshAsset.Object);
		FirstPersonGrenadeMeshComponent->SetStaticMesh(DefaultGrenadeMeshAsset.Object);
	}

	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovementComponent"));
	ProjectileMovementComponent->UpdatedComponent = CollisionComponent;
	ProjectileMovementComponent->bAutoActivate = false;
	ProjectileMovementComponent->bSimulationEnabled = false;
	ProjectileMovementComponent->InitialSpeed = 1350.0f;
	ProjectileMovementComponent->MaxSpeed = 2400.0f;
	ProjectileMovementComponent->Velocity = FVector::ZeroVector;
	ProjectileMovementComponent->ProjectileGravityScale = 1.15f;
	ProjectileMovementComponent->bRotationFollowsVelocity = false;
	ProjectileMovementComponent->bShouldBounce = true;
	ProjectileMovementComponent->Bounciness = 0.35f;
	ProjectileMovementComponent->Friction = 0.45f;
	ProjectileMovementComponent->BounceVelocityStopSimulatingThreshold = 35.0f;

	static const ConstructorHelpers::FObjectFinder<UNiagaraSystem> DefaultExplosionSystemAsset(
		TEXT("/Game/Effects/Particles/Explosion/NS_Grenade_Explosion.NS_Grenade_Explosion"));
	if (DefaultExplosionSystemAsset.Succeeded())
	{
		ExplosionNiagaraSystem = DefaultExplosionSystemAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<USoundBase> DefaultBounceSoundAsset(
		TEXT("/Game/Audio/Sounds/Grenade/grenade_bounce_01.grenade_bounce_01"));
	if (DefaultBounceSoundAsset.Succeeded())
	{
		BounceSound = DefaultBounceSoundAsset.Object;
	}

	static const ConstructorHelpers::FObjectFinder<USoundBase> DefaultExplosionSoundAsset(
		TEXT("/Game/Audio/Sounds/Explosions/Explosions_Grenade_SFX_01.Explosions_Grenade_SFX_01"));
	if (DefaultExplosionSoundAsset.Succeeded())
	{
		ExplosionSound = DefaultExplosionSoundAsset.Object;
	}

	DamageGameplayEffectClass = UMyDamageGameplayEffect::StaticClass();
}

void AMyGrenadeProjectile::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	UpdateVisualTumble(DeltaSeconds);
}

void AMyGrenadeProjectile::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	DOREPLIFETIME(AMyGrenadeProjectile, ThrowableItemRowName);
	DOREPLIFETIME(AMyGrenadeProjectile, bIsLaunched);
	DOREPLIFETIME(AMyGrenadeProjectile, ReplicatedLaunchVelocity);
}

void AMyGrenadeProjectile::InitializeHeldInHand(ACharacter* InHolderCharacter, FName InThrowableRowName)
{
	ThrowableItemRowName = InThrowableRowName;
	bIsLaunched = false;
	bFlightStarted = false;
	bHasTouchedSurface = false;
	ReplicatedLaunchVelocity = FVector::ZeroVector;
	SetActorTickEnabled(false);

	if (IsValid(InHolderCharacter))
	{
		SetOwner(InHolderCharacter);
		SetInstigator(InHolderCharacter);
	}

	ApplyThrowableVisuals();

	if (CollisionComponent)
	{
		CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	if (ProjectileMovementComponent)
	{
		ProjectileMovementComponent->StopMovementImmediately();
		ProjectileMovementComponent->bSimulationEnabled = false;
		ProjectileMovementComponent->Deactivate();
	}

	if (IsValid(InHolderCharacter))
	{
		AttachMeshesToCharacterHand(InHolderCharacter);
	}
}

void AMyGrenadeProjectile::LaunchFromHand(const FVector& InLaunchLocation, const FVector& InLaunchDirection, AActor* InIgnoreActor)
{
	const FVector SafeDirection = InLaunchDirection.GetSafeNormal();
	const float EffectiveInitialSpeed = ProjectileMovementComponent ? ProjectileMovementComponent->InitialSpeed : 1350.0f;
	const FVector LaunchVelocity = SafeDirection.IsNearlyZero()
		? (GetActorForwardVector() * EffectiveInitialSpeed)
		: (SafeDirection * EffectiveInitialSpeed);

	ReplicatedLaunchVelocity = LaunchVelocity;
	bIsLaunched = true;

	StartProjectileFlight(InLaunchLocation, LaunchVelocity, InIgnoreActor, true);

	if (HasAuthority())
	{
		StartFuseTimer();
		ForceNetUpdate();
	}
}

void AMyGrenadeProjectile::InitializeThrow(const FVector& InThrowDirection, AActor* InIgnoreActor)
{
	LaunchFromHand(GetActorLocation(), InThrowDirection, InIgnoreActor);
}

void AMyGrenadeProjectile::OnRep_Owner()
{
	Super::OnRep_Owner();

	if (bIsLaunched == false)
	{
		if (ACharacter* HolderCharacter = Cast<ACharacter>(GetOwner()))
		{
			AttachMeshesToCharacterHand(HolderCharacter);
		}
	}
}

void AMyGrenadeProjectile::BeginPlay()
{
	Super::BeginPlay();

	if (ProjectileMovementComponent)
	{
		ProjectileMovementComponent->OnProjectileBounce.AddUniqueDynamic(this, &ThisClass::OnProjectileMovementBounce);
	}

	ApplyThrowableVisuals();

	if (bIsLaunched)
	{
		StartProjectileFlight(
			GetActorLocation(),
			FVector(ReplicatedLaunchVelocity),
			LaunchIgnoreActor.Get() ? LaunchIgnoreActor.Get() : GetInstigator(),
			false);

		if (HasAuthority())
		{
			StartFuseTimer();
		}
	}
	else
	{
		if (ACharacter* HolderCharacter = Cast<ACharacter>(GetOwner()))
		{
			AttachMeshesToCharacterHand(HolderCharacter);
		}
	}
}

void AMyGrenadeProjectile::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FuseTimerHandle);
		World->GetTimerManager().ClearTimer(ClearIgnoreTimerHandle);
	}

	DetachMeshesToProjectileRoot();

	Super::EndPlay(EndPlayReason);
}

void AMyGrenadeProjectile::OnRep_ThrowableItemRowName()
{
	ApplyThrowableVisuals();
}

void AMyGrenadeProjectile::OnRep_IsLaunched()
{
	if (bIsLaunched)
	{
		StartProjectileFlight(
			GetActorLocation(),
			FVector(ReplicatedLaunchVelocity),
			GetInstigator(),
			false);
	}
	else if (ACharacter* HolderCharacter = Cast<ACharacter>(GetOwner()))
	{
		AttachMeshesToCharacterHand(HolderCharacter);
	}
}

void AMyGrenadeProjectile::ApplyThrowableVisuals()
{
	if (ThrowableItemRowName.IsNone())
	{
		return;
	}

	const FMyItemTableRowData* ItemRowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, ThrowableItemRowName);
	if (ItemRowData == nullptr)
	{
		return;
	}

	if (UMyWeaponAttackSubsystem* AttackSubsystem = UMyWeaponAttackSubsystem::Get(this))
	{
		AttackSubsystem->PreloadAttackRowAssets(ItemRowData->ThrowableData.AttackRowName);
	}

	if (ItemRowData->FieldMesh.IsNull() == false)
	{
		if (UStaticMesh* LoadedMesh = ItemRowData->FieldMesh.LoadSynchronous())
		{
			if (GrenadeMeshComponent)
			{
				GrenadeMeshComponent->SetStaticMesh(LoadedMesh);
			}
			if (FirstPersonGrenadeMeshComponent)
			{
				FirstPersonGrenadeMeshComponent->SetStaticMesh(LoadedMesh);
			}
		}
	}

	if (ItemRowData->FieldMeshMaterial.IsNull() == false)
	{
		if (UMaterialInterface* LoadedMaterial = ItemRowData->FieldMeshMaterial.LoadSynchronous())
		{
			if (GrenadeMeshComponent)
			{
				GrenadeMeshComponent->SetMaterial(0, LoadedMaterial);
			}
			if (FirstPersonGrenadeMeshComponent)
			{
				FirstPersonGrenadeMeshComponent->SetMaterial(0, LoadedMaterial);
			}
		}
	}

	const FVector SafeFieldScale(
		FMath::Max(0.1f, ItemRowData->FieldMeshScale.X),
		FMath::Max(0.1f, ItemRowData->FieldMeshScale.Y),
		FMath::Max(0.1f, ItemRowData->FieldMeshScale.Z));
	AppliedMeshScale = SafeFieldScale * FMath::Max(0.1f, ProjectileScaleFromFieldScale);

	if (CollisionComponent)
	{
		CollisionComponent->SetSphereRadius(FMath::Clamp(4.5f * AppliedMeshScale.X, 4.0f, 12.0f));
	}

	if (GrenadeMeshComponent)
	{
		GrenadeMeshComponent->SetRelativeScale3D(AppliedMeshScale);
		if (bIsLaunched)
		{
			ApplyWorldTumbleToMesh();
		}
		else
		{
			GrenadeMeshComponent->SetRelativeLocation(
				FVector(HeldHandRelativeLocation.X, HeldHandRelativeLocation.Y, HeldHandRelativeLocation.Z * AppliedMeshScale.Z));
		}
	}

	if (FirstPersonGrenadeMeshComponent)
	{
		FirstPersonGrenadeMeshComponent->SetRelativeScale3D(AppliedMeshScale);
		FirstPersonGrenadeMeshComponent->SetRelativeLocation(
			FVector(HeldHandRelativeLocation.X, HeldHandRelativeLocation.Y, HeldHandRelativeLocation.Z * AppliedMeshScale.Z));
	}
}

void AMyGrenadeProjectile::AttachMeshesToCharacterHand(ACharacter* InHolderCharacter)
{
	if (IsValid(InHolderCharacter) == false || bHasExploded)
	{
		return;
	}

	USkeletalMeshComponent* ThirdPersonCharMesh = InHolderCharacter->GetMesh();
	if (ThirdPersonCharMesh == nullptr)
	{
		return;
	}

	const FName ResolvedThirdPersonSocket = ThirdPersonCharMesh->DoesSocketExist(HeldHandSocketName)
		? HeldHandSocketName
		: NAME_None;

	if (HasAuthority())
	{
		AttachToComponent(
			ThirdPersonCharMesh,
			FAttachmentTransformRules::SnapToTargetNotIncludingScale,
			ResolvedThirdPersonSocket);
	}

	const FVector ScaledHandOffset(
		HeldHandRelativeLocation.X,
		HeldHandRelativeLocation.Y,
		HeldHandRelativeLocation.Z * AppliedMeshScale.Z);

	if (GrenadeMeshComponent)
	{
		GrenadeMeshComponent->SetOwnerNoSee(true);
		GrenadeMeshComponent->AttachToComponent(
			ThirdPersonCharMesh,
			FAttachmentTransformRules::SnapToTargetNotIncludingScale,
			ResolvedThirdPersonSocket);
		GrenadeMeshComponent->SetRelativeLocationAndRotation(ScaledHandOffset, HeldHandRelativeRotation);
		GrenadeMeshComponent->SetRelativeScale3D(AppliedMeshScale);
	}

	const AMyCharacter* MyHolderCharacter = Cast<AMyCharacter>(InHolderCharacter);
	USkeletalMeshComponent* FirstPersonCharMesh = MyHolderCharacter ? MyHolderCharacter->GetFirstPersonMesh() : nullptr;
	if (FirstPersonGrenadeMeshComponent)
	{
		if (FirstPersonCharMesh && InHolderCharacter->IsLocallyControlled())
		{
			const FName ResolvedFirstPersonSocket = FirstPersonCharMesh->DoesSocketExist(HeldHandSocketName)
				? HeldHandSocketName
				: NAME_None;
			FirstPersonGrenadeMeshComponent->SetHiddenInGame(false);
			FirstPersonGrenadeMeshComponent->AttachToComponent(
				FirstPersonCharMesh,
				FAttachmentTransformRules::SnapToTargetNotIncludingScale,
				ResolvedFirstPersonSocket);
			FirstPersonGrenadeMeshComponent->SetRelativeLocationAndRotation(ScaledHandOffset, HeldHandRelativeRotation);
			FirstPersonGrenadeMeshComponent->SetRelativeScale3D(AppliedMeshScale);
		}
		else
		{
			FirstPersonGrenadeMeshComponent->SetHiddenInGame(true);
		}
	}
}

void AMyGrenadeProjectile::DetachMeshesToProjectileRoot()
{
	if (FirstPersonGrenadeMeshComponent)
	{
		FirstPersonGrenadeMeshComponent->SetHiddenInGame(true);
		if (CollisionComponent && FirstPersonGrenadeMeshComponent->GetAttachParent() != CollisionComponent)
		{
			FirstPersonGrenadeMeshComponent->AttachToComponent(
				CollisionComponent,
				FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}
	}

	if (GrenadeMeshComponent)
	{
		GrenadeMeshComponent->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::None);
		GrenadeMeshComponent->SetOwnerNoSee(false);
		if (CollisionComponent && GrenadeMeshComponent->GetAttachParent() != CollisionComponent)
		{
			GrenadeMeshComponent->AttachToComponent(
				CollisionComponent,
				FAttachmentTransformRules::SnapToTargetNotIncludingScale);
		}
		GrenadeMeshComponent->SetRelativeScale3D(AppliedMeshScale);
	}
}

void AMyGrenadeProjectile::StartProjectileFlight(
	const FVector& InLaunchLocation,
	const FVector& InLaunchVelocity,
	AActor* InIgnoreActor,
	bool bTeleportToLaunchLocation)
{
	if (bHasExploded)
	{
		return;
	}

	DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
	DetachMeshesToProjectileRoot();

	if (bTeleportToLaunchLocation)
	{
		const FRotator InitialRotation = InLaunchVelocity.IsNearlyZero()
			? GetActorRotation()
			: InLaunchVelocity.Rotation();
		SetActorLocationAndRotation(InLaunchLocation, InitialRotation, false, nullptr, ETeleportType::TeleportPhysics);
	}

	if (CollisionComponent)
	{
		CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);

		AActor* EffectiveIgnoreActor = IsValid(InIgnoreActor) ? InIgnoreActor : GetInstigator();
		if (IsValid(EffectiveIgnoreActor))
		{
			LaunchIgnoreActor = EffectiveIgnoreActor;
			CollisionComponent->IgnoreActorWhenMoving(EffectiveIgnoreActor, true);

			if (UWorld* World = GetWorld())
			{
				World->GetTimerManager().SetTimer(
					ClearIgnoreTimerHandle,
					this,
					&ThisClass::ClearLaunchIgnoreActor,
					0.20f,
					false);
			}
		}
	}

	const bool bFirstFlightStart = (bFlightStarted == false);
	if (ProjectileMovementComponent && bFirstFlightStart)
	{
		bFlightStarted = true;
		ProjectileMovementComponent->SetUpdatedComponent(CollisionComponent);
		ProjectileMovementComponent->bSimulationEnabled = true;
		if (InLaunchVelocity.IsNearlyZero() == false)
		{
			ProjectileMovementComponent->Velocity = InLaunchVelocity;
			ProjectileMovementComponent->UpdateComponentVelocity();
		}
		ProjectileMovementComponent->Activate(true);
	}
	else if (ProjectileMovementComponent && InLaunchVelocity.IsNearlyZero() == false)
	{
		ProjectileMovementComponent->Velocity = InLaunchVelocity;
		ProjectileMovementComponent->UpdateComponentVelocity();
	}

	if (bFirstFlightStart)
	{
		InitializeLaunchVisualTumble(InLaunchVelocity);
	}

	if (GetNetMode() != NM_DedicatedServer)
	{
		SetActorTickEnabled(true);
	}
}

void AMyGrenadeProjectile::InitializeLaunchVisualTumble(const FVector& InLaunchVelocity)
{
	bHasTouchedSurface = false;
	LastSurfaceNormal = FVector::UpVector;

	const FRotator TravelRotation = InLaunchVelocity.IsNearlyZero()
		? GetActorRotation()
		: InLaunchVelocity.Rotation();
	const FRotationMatrix TravelBasis(TravelRotation);
	const FVector ForwardAxis = TravelBasis.GetUnitAxis(EAxis::X);
	const FVector UpAxis = TravelBasis.GetUnitAxis(EAxis::Z);

	// 손에서 떠나는 순간 수직으로 꼿꼿이 서 있지 않고 자연스럽게 기울어진 각도에서 텀블링을 시작한다.
	const FRotator InitialTiltOffset(-38.0f, 18.0f, 26.0f);
	CurrentTumbleQuat = (FQuat(TravelRotation) * FQuat(InitialTiltOffset)).GetNormalized();

	const FVector EndOverEndAxis = FQuat::FindBetweenNormals(UpAxis, ForwardAxis).GetRotationAxis();
	CurrentAngularVelocityRad =
		(EndOverEndAxis * FMath::DegreesToRadians(AirTumblePitchDegPerSec)) +
		(ForwardAxis * FMath::DegreesToRadians(AirTumbleRollDegPerSec)) +
		(UpAxis * FMath::DegreesToRadians(AirTumbleYawDegPerSec));

	ApplyWorldTumbleToMesh();
}

void AMyGrenadeProjectile::UpdateVisualTumble(float InDeltaSeconds)
{
	if (bIsLaunched == false || bHasExploded || InDeltaSeconds <= KINDA_SMALL_NUMBER || GrenadeMeshComponent == nullptr)
	{
		return;
	}

	const FVector CurrentLinearVelocity = ProjectileMovementComponent
		? ProjectileMovementComponent->Velocity
		: FVector::ZeroVector;
	const float LinearSpeed = CurrentLinearVelocity.Size();
	const bool bStoppedMoving = (ProjectileMovementComponent == nullptr) ||
		ProjectileMovementComponent->HasStoppedSimulation() ||
		(LinearSpeed < 8.0f);

	if (bHasTouchedSurface)
	{
		const FVector SafeNormal = LastSurfaceNormal.GetSafeNormal(KINDA_SMALL_NUMBER, FVector::UpVector);
		const FVector TangentialVelocity = CurrentLinearVelocity - (SafeNormal * FVector::DotProduct(CurrentLinearVelocity, SafeNormal));
		const float TangentialSpeed = TangentialVelocity.Size();

		if (TangentialSpeed > 10.0f)
		{
			const float EffectiveRollRadius = FMath::Max(3.5f, 4.5f * AppliedMeshScale.X);
			const FVector TangentialDir = TangentialVelocity / TangentialSpeed;
			const FVector RollAxis = FQuat::FindBetweenNormals(SafeNormal, TangentialDir).GetRotationAxis();
			const FVector TargetRollAngularVel = RollAxis * (TangentialSpeed / EffectiveRollRadius);
			CurrentAngularVelocityRad = FMath::VInterpTo(CurrentAngularVelocityRad, TargetRollAngularVel, InDeltaSeconds, 10.0f);
		}
		else
		{
			CurrentAngularVelocityRad = FMath::VInterpTo(CurrentAngularVelocityRad, FVector::ZeroVector, InDeltaSeconds, 14.0f);
		}

		// 바닥에 닿은 원통형 투척물이 꼿꼿이 서 있지 않고 옆으로 자연스럽게 눕도록 보정한다.
		const FVector CylinderAxis = CurrentTumbleQuat.GetAxisZ();
		const float UpAlignment = FVector::DotProduct(CylinderAxis, SafeNormal);
		if (FMath::Abs(UpAlignment) > 0.04f)
		{
			FVector PlanarSideDir = CylinderAxis - (SafeNormal * UpAlignment);
			if (PlanarSideDir.Normalize() == false)
			{
				PlanarSideDir = FVector::CrossProduct(SafeNormal, FVector::ForwardVector);
				if (PlanarSideDir.Normalize() == false)
				{
					PlanarSideDir = FVector::RightVector;
				}
			}

			const FQuat TipToSideDelta = FQuat::FindBetweenNormals(CylinderAxis, PlanarSideDir);
			const FQuat TargetSideQuat = (TipToSideDelta * CurrentTumbleQuat).GetNormalized();
			const float TipAlpha = FMath::Clamp(InDeltaSeconds * SurfaceTipToSideInterpSpeed, 0.0f, 1.0f);
			CurrentTumbleQuat = FQuat::Slerp(CurrentTumbleQuat, TargetSideQuat, TipAlpha).GetNormalized();
		}
	}

	const float AngularSpeedRad = CurrentAngularVelocityRad.Size();
	if (AngularSpeedRad > 0.02f)
	{
		const FVector SpinAxis = CurrentAngularVelocityRad / AngularSpeedRad;
		const FQuat StepRotation(SpinAxis, AngularSpeedRad * InDeltaSeconds);
		CurrentTumbleQuat = (StepRotation * CurrentTumbleQuat).GetNormalized();
	}

	ApplyWorldTumbleToMesh();

	if (bStoppedMoving && AngularSpeedRad <= 0.05f && bHasTouchedSurface)
	{
		const FVector SafeNormal = LastSurfaceNormal.GetSafeNormal(KINDA_SMALL_NUMBER, FVector::UpVector);
		if (FMath::Abs(FVector::DotProduct(CurrentTumbleQuat.GetAxisZ(), SafeNormal)) <= 0.06f)
		{
			SetActorTickEnabled(false);
		}
	}
}

void AMyGrenadeProjectile::ApplyWorldTumbleToMesh()
{
	if (GrenadeMeshComponent == nullptr || CollisionComponent == nullptr)
	{
		return;
	}

	const FVector ScaledCenterOffset(
		MeshPivotCenterOffset.X * AppliedMeshScale.X,
		MeshPivotCenterOffset.Y * AppliedMeshScale.Y,
		MeshPivotCenterOffset.Z * AppliedMeshScale.Z);
	const FQuat RootWorldQuat = CollisionComponent->GetComponentQuat();
	const FQuat RelativeQuat = (RootWorldQuat.Inverse() * CurrentTumbleQuat).GetNormalized();
	const FVector RelativeLocation = RelativeQuat.RotateVector(ScaledCenterOffset);
	GrenadeMeshComponent->SetRelativeLocationAndRotation(RelativeLocation, RelativeQuat);
}

void AMyGrenadeProjectile::StartFuseTimer()
{
	if (HasAuthority() == false || bHasExploded)
	{
		return;
	}

	if (UWorld* World = GetWorld())
	{
		if (World->GetTimerManager().IsTimerActive(FuseTimerHandle) == false)
		{
			const float SafeFuseDuration = FMath::Max(0.2f, FuseDuration);
			World->GetTimerManager().SetTimer(
				FuseTimerHandle,
				this,
				&ThisClass::Explode,
				SafeFuseDuration,
				false);
		}
	}
}

void AMyGrenadeProjectile::OnProjectileMovementBounce(const FHitResult& InImpactResult, const FVector& InImpactVelocity)
{
	if (bHasExploded)
	{
		return;
	}

	bHasTouchedSurface = true;
	if (InImpactResult.ImpactNormal.IsNearlyZero() == false)
	{
		LastSurfaceNormal = InImpactResult.ImpactNormal.GetSafeNormal();
	}

	if (ProjectileMovementComponent)
	{
		const FVector PostBounceVelocity = ProjectileMovementComponent->Velocity;
		const FVector TangentialVelocity = PostBounceVelocity - (LastSurfaceNormal * FVector::DotProduct(PostBounceVelocity, LastSurfaceNormal));
		const float TangentialSpeed = TangentialVelocity.Size();
		if (TangentialSpeed > 15.0f)
		{
			const float EffectiveRollRadius = FMath::Max(3.5f, 4.5f * AppliedMeshScale.X);
			const FVector TangentialDir = TangentialVelocity / TangentialSpeed;
			const FVector RollAxis = FQuat::FindBetweenNormals(LastSurfaceNormal, TangentialDir).GetRotationAxis();
			const FVector BounceSpin = RollAxis * ((TangentialSpeed / EffectiveRollRadius) * 1.15f);
			CurrentAngularVelocityRad = FMath::Lerp(CurrentAngularVelocityRad, BounceSpin, 0.72f);
		}
	}

	if (BounceSound == nullptr)
	{
		return;
	}

	UWorld* World = GetWorld();
	if (World == nullptr || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	if (InImpactVelocity.SizeSquared() < FMath::Square(110.0f))
	{
		return;
	}

	const double CurrentTime = World->GetTimeSeconds();
	if ((CurrentTime - LastBounceSoundTime) < 0.08)
	{
		return;
	}

	LastBounceSoundTime = CurrentTime;
	const float VolumeMultiplier = FMath::GetMappedRangeValueClamped(
		FVector2D(110.0f, 1200.0f),
		FVector2D(0.35f, 1.0f),
		InImpactVelocity.Size());
	UGameplayStatics::PlaySoundAtLocation(this, BounceSound, InImpactResult.ImpactPoint, VolumeMultiplier);
}

void AMyGrenadeProjectile::ClearLaunchIgnoreActor()
{
	if (CollisionComponent)
	{
		if (AActor* IgnoredActor = LaunchIgnoreActor.Get())
		{
			CollisionComponent->IgnoreActorWhenMoving(IgnoredActor, false);
		}
	}
	LaunchIgnoreActor.Reset();
}

FName AMyGrenadeProjectile::ResolveThrowableAttackRowName() const
{
	if (ThrowableItemRowName.IsNone() == false)
	{
		if (const FMyItemTableRowData* ItemRowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, ThrowableItemRowName))
		{
			if (ItemRowData->ThrowableData.AttackRowName.IsNone() == false)
			{
				return ItemRowData->ThrowableData.AttackRowName;
			}
		}
	}

	return DefaultAttackRowName;
}

void AMyGrenadeProjectile::Explode()
{
	if (HasAuthority() == false || bHasExploded)
	{
		return;
	}

	bHasExploded = true;
	SetActorTickEnabled(false);

	UWorld* World = GetWorld();
	if (World)
	{
		World->GetTimerManager().ClearTimer(FuseTimerHandle);
		World->GetTimerManager().ClearTimer(ClearIgnoreTimerHandle);
	}

	if (ProjectileMovementComponent)
	{
		ProjectileMovementComponent->StopMovementImmediately();
		ProjectileMovementComponent->Deactivate();
	}

	if (CollisionComponent)
	{
		CollisionComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}

	const FVector ExplosionOrigin = GetActorLocation();
	const FName ResolvedAttackRowName = ResolveThrowableAttackRowName();
	bool bHandledByAttackSubsystem = false;
	if (ResolvedAttackRowName.IsNone() == false)
	{
		if (const UMyWeaponAttackSubsystem* AttackSubsystem = UMyWeaponAttackSubsystem::Get(this))
		{
			bHandledByAttackSubsystem = AttackSubsystem->ExecuteRadialAttack(
				ResolvedAttackRowName,
				ExplosionOrigin,
				GetInstigator(),
				this);
		}
	}

	const float EffectiveOuterRadius = FMath::Max(50.0f, ExplosionOuterRadius);
	const float EffectiveInnerRadius = FMath::Clamp(ExplosionInnerRadius, 0.0f, EffectiveOuterRadius);

	if (World && bHandledByAttackSubsystem == false)
	{
		FCollisionObjectQueryParams ObjectQueryParams;
		ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);
		ObjectQueryParams.AddObjectTypesToQuery(ECC_PhysicsBody);
		ObjectQueryParams.AddObjectTypesToQuery(ECC_WorldDynamic);

		FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(GrenadeExplosionOverlap), false, this);

		TArray<FOverlapResult> OverlapResultArray;
		World->OverlapMultiByObjectType(
			OverlapResultArray,
			ExplosionOrigin,
			FQuat::Identity,
			ObjectQueryParams,
			FCollisionShape::MakeSphere(EffectiveOuterRadius),
			QueryParams);

		TSet<AActor*> DamagedActorSet;
		for (const FOverlapResult& Overlap : OverlapResultArray)
		{
			UPrimitiveComponent* HitComponent = Overlap.GetComponent();
			if (HitComponent && HitComponent->IsSimulatingPhysics() && ExplosionImpulseStrength > KINDA_SMALL_NUMBER)
			{
				HitComponent->AddRadialImpulse(
					ExplosionOrigin,
					EffectiveOuterRadius,
					ExplosionImpulseStrength,
					ERadialImpulseFalloff::RIF_Linear,
					true);
			}

			AActor* TargetActor = Overlap.GetActor();
			if (IsValid(TargetActor) == false || TargetActor == this || DamagedActorSet.Contains(TargetActor))
			{
				continue;
			}

			if (UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor) == nullptr)
			{
				continue;
			}

			if (HasExplosionLineOfSight(ExplosionOrigin, TargetActor) == false)
			{
				continue;
			}

			DamagedActorSet.Add(TargetActor);

			float DistanceToTarget = FVector::Dist(ExplosionOrigin, TargetActor->GetActorLocation());
			if (HitComponent)
			{
				FVector ClosestPoint = TargetActor->GetActorLocation();
				if (HitComponent->GetClosestPointOnCollision(ExplosionOrigin, ClosestPoint) >= 0.0f)
				{
					DistanceToTarget = FVector::Dist(ExplosionOrigin, ClosestPoint);
				}
			}

			float FinalDamage = BaseDamage;
			if (DistanceToTarget > EffectiveInnerRadius && EffectiveOuterRadius > EffectiveInnerRadius)
			{
				const float FalloffAlpha = FMath::Clamp(
					(DistanceToTarget - EffectiveInnerRadius) / (EffectiveOuterRadius - EffectiveInnerRadius),
					0.0f,
					1.0f);
				FinalDamage = FMath::Lerp(BaseDamage, MinimumDamage, FalloffAlpha);
			}

			if (FinalDamage > KINDA_SMALL_NUMBER)
			{
				ApplyExplosionDamageToActor(TargetActor, FinalDamage, ExplosionOrigin);
			}
		}
	}

	MulticastPlayExplosionFX(ExplosionOrigin, ResolvedAttackRowName);
	ForceNetUpdate();
	SetLifeSpan(0.30f);
}

bool AMyGrenadeProjectile::HasExplosionLineOfSight(const FVector& InOrigin, const AActor* InTargetActor) const
{
	const UWorld* World = GetWorld();
	if (World == nullptr || IsValid(InTargetActor) == false)
	{
		return false;
	}

	const FVector TraceStart = InOrigin + FVector(0.0f, 0.0f, 12.0f);
	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(GrenadeExplosionLOS), false, this);
	TraceParams.AddIgnoredActor(InTargetActor);

	FHitResult HitResult;
	const FVector CenterTarget = InTargetActor->GetActorLocation();
	if (World->LineTraceSingleByChannel(HitResult, TraceStart, CenterTarget, ECC_Visibility, TraceParams) == false)
	{
		return true;
	}

	if (const APawn* TargetPawn = Cast<APawn>(InTargetActor))
	{
		const FVector ViewTarget = TargetPawn->GetPawnViewLocation();
		if (World->LineTraceSingleByChannel(HitResult, TraceStart, ViewTarget, ECC_Visibility, TraceParams) == false)
		{
			return true;
		}
	}

	return false;
}

void AMyGrenadeProjectile::ApplyExplosionDamageToActor(AActor* InTargetActor, float InDamageAmount, const FVector& InExplosionOrigin)
{
	if (IsValid(InTargetActor) == false || DamageGameplayEffectClass == nullptr || InDamageAmount <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(InTargetActor);
	if (TargetASC == nullptr)
	{
		return;
	}

	APawn* InstigatorPawn = GetInstigator();
	UAbilitySystemComponent* SourceASC = InstigatorPawn
		? UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(InstigatorPawn)
		: nullptr;
	UAbilitySystemComponent* SpecCreatorASC = SourceASC ? SourceASC : TargetASC;

	FGameplayEffectContextHandle EffectContext = SpecCreatorASC->MakeEffectContext();
	EffectContext.AddSourceObject(this);
	if (InstigatorPawn)
	{
		EffectContext.AddInstigator(InstigatorPawn, InstigatorPawn->GetController());
	}
	EffectContext.AddOrigin(InExplosionOrigin);

	const FGameplayEffectSpecHandle DamageSpecHandle = SpecCreatorASC->MakeOutgoingSpec(DamageGameplayEffectClass, 1.0f, EffectContext);
	if (DamageSpecHandle.IsValid())
	{
		DamageSpecHandle.Data->SetSetByCallerMagnitude(MyGameplayTags::Data_Damage, InDamageAmount);
		if (SourceASC)
		{
			SourceASC->ApplyGameplayEffectSpecToTarget(*DamageSpecHandle.Data.Get(), TargetASC);
		}
		else
		{
			TargetASC->ApplyGameplayEffectSpecToSelf(*DamageSpecHandle.Data.Get());
		}
	}
}

void AMyGrenadeProjectile::MulticastPlayExplosionFX_Implementation(FVector_NetQuantize InExplosionLocation, FName InAttackRowName)
{
	SetActorTickEnabled(false);

	if (GrenadeMeshComponent)
	{
		GrenadeMeshComponent->SetVisibility(false, true);
	}

	if (FirstPersonGrenadeMeshComponent)
	{
		FirstPersonGrenadeMeshComponent->SetVisibility(false, true);
	}

	UWorld* World = GetWorld();
	if (World == nullptr || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const FVector FXLocation(InExplosionLocation);
	const FName EffectiveAttackRowName = InAttackRowName.IsNone() == false
		? InAttackRowName
		: ResolveThrowableAttackRowName();
	if (EffectiveAttackRowName.IsNone() == false)
	{
		if (const UMyWeaponAttackSubsystem* AttackSubsystem = UMyWeaponAttackSubsystem::Get(this))
		{
			if (AttackSubsystem->PlayOriginAttackFX(EffectiveAttackRowName, FXLocation, FVector::UpVector, ExplosionSound))
			{
				return;
			}
		}
	}

	if (ExplosionNiagaraSystem)
	{
		UNiagaraFunctionLibrary::SpawnSystemAtLocation(
			World,
			ExplosionNiagaraSystem,
			FXLocation,
			FRotator::ZeroRotator,
			FVector::OneVector,
			true,
			true);
	}

	if (ExplosionSound)
	{
		UGameplayStatics::PlaySoundAtLocation(this, ExplosionSound, FXLocation);
	}
}
