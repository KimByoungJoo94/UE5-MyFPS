#include "Weapon/MyGrenadeProjectile.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Sound/SoundBase.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#include "Common/MyGameplayTags.h"
#include "Effect/MyDamageGameplayEffect.h"

AMyGrenadeProjectile::AMyGrenadeProjectile()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetReplicateMovement(true);

	CollisionComponent = CreateDefaultSubobject<USphereComponent>(TEXT("CollisionComponent"));
	CollisionComponent->InitSphereRadius(8.0f);
	CollisionComponent->SetCollisionObjectType(ECC_WorldDynamic);
	CollisionComponent->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	CollisionComponent->SetCollisionResponseToAllChannels(ECR_Block);
	CollisionComponent->SetCollisionResponseToChannel(ECC_Visibility, ECR_Ignore);
	CollisionComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	CollisionComponent->SetGenerateOverlapEvents(false);
	CollisionComponent->SetCanEverAffectNavigation(false);
	SetRootComponent(CollisionComponent);

	GrenadeMeshComponent = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("GrenadeMeshComponent"));
	GrenadeMeshComponent->SetupAttachment(CollisionComponent);
	GrenadeMeshComponent->SetRelativeScale3D(FVector(1.35f));
	GrenadeMeshComponent->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;
	GrenadeMeshComponent->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
	GrenadeMeshComponent->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GrenadeMeshComponent->SetGenerateOverlapEvents(false);
	GrenadeMeshComponent->SetCanEverAffectNavigation(false);

	static const ConstructorHelpers::FObjectFinder<UStaticMesh> DefaultGrenadeMeshAsset(
		TEXT("/Game/Weapons/Grenade/Mesh/SM_grenade.SM_grenade"));
	if (DefaultGrenadeMeshAsset.Succeeded())
	{
		GrenadeMeshComponent->SetStaticMesh(DefaultGrenadeMeshAsset.Object);
	}

	TrailNiagaraComponent = CreateDefaultSubobject<UNiagaraComponent>(TEXT("TrailNiagaraComponent"));
	TrailNiagaraComponent->SetupAttachment(CollisionComponent);
	TrailNiagaraComponent->bAutoActivate = true;

	static const ConstructorHelpers::FObjectFinder<UNiagaraSystem> DefaultTrailSystemAsset(
		TEXT("/Game/Effects/Particles/Explosion/NS_Grenade_Trail.NS_Grenade_Trail"));
	if (DefaultTrailSystemAsset.Succeeded())
	{
		TrailNiagaraComponent->SetAsset(DefaultTrailSystemAsset.Object);
	}

	ProjectileMovementComponent = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("ProjectileMovementComponent"));
	ProjectileMovementComponent->UpdatedComponent = CollisionComponent;
	ProjectileMovementComponent->InitialSpeed = 1650.0f;
	ProjectileMovementComponent->MaxSpeed = 2400.0f;
	ProjectileMovementComponent->ProjectileGravityScale = 1.0f;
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

void AMyGrenadeProjectile::InitializeThrow(const FVector& InThrowDirection, AActor* InIgnoreActor)
{
	if (CollisionComponent && IsValid(InIgnoreActor))
	{
		LaunchIgnoreActor = InIgnoreActor;
		CollisionComponent->IgnoreActorWhenMoving(InIgnoreActor, true);
	}

	if (ProjectileMovementComponent)
	{
		const FVector SafeDirection = InThrowDirection.GetSafeNormal();
		if (SafeDirection.IsNearlyZero() == false)
		{
			ProjectileMovementComponent->Velocity = SafeDirection * ProjectileMovementComponent->InitialSpeed;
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

	if (CollisionComponent)
	{
		AActor* EffectiveIgnoreActor = LaunchIgnoreActor.Get() ? LaunchIgnoreActor.Get() : GetInstigator();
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

	if (HasAuthority())
	{
		if (UWorld* World = GetWorld())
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

void AMyGrenadeProjectile::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(FuseTimerHandle);
		World->GetTimerManager().ClearTimer(ClearIgnoreTimerHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void AMyGrenadeProjectile::OnProjectileMovementBounce(const FHitResult& InImpactResult, const FVector& InImpactVelocity)
{
	if (bHasExploded || BounceSound == nullptr)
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

void AMyGrenadeProjectile::Explode()
{
	if (HasAuthority() == false || bHasExploded)
	{
		return;
	}

	bHasExploded = true;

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
	const float EffectiveOuterRadius = FMath::Max(50.0f, ExplosionOuterRadius);
	const float EffectiveInnerRadius = FMath::Clamp(ExplosionInnerRadius, 0.0f, EffectiveOuterRadius);

	if (World)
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

	MulticastPlayExplosionFX(ExplosionOrigin);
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

void AMyGrenadeProjectile::MulticastPlayExplosionFX_Implementation(FVector_NetQuantize InExplosionLocation)
{
	if (GrenadeMeshComponent)
	{
		GrenadeMeshComponent->SetVisibility(false, true);
	}

	if (TrailNiagaraComponent)
	{
		TrailNiagaraComponent->Deactivate();
	}

	UWorld* World = GetWorld();
	if (World == nullptr || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}

	const FVector FXLocation(InExplosionLocation);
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
