#pragma once

#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "MyGrenadeProjectile.generated.h"

class ACharacter;
class UGameplayEffect;
class UNiagaraSystem;
class UProjectileMovementComponent;
class USoundBase;
class USphereComponent;
class UStaticMeshComponent;
struct FHitResult;

UCLASS()
class MYFPS_API AMyGrenadeProjectile : public AActor
{
	GENERATED_BODY()

public:
	AMyGrenadeProjectile();

	void InitializeHeldInHand(ACharacter* InHolderCharacter, FName InThrowableRowName);
	void LaunchFromHand(const FVector& InLaunchLocation, const FVector& InLaunchDirection, AActor* InIgnoreActor);
	void InitializeThrow(const FVector& InThrowDirection, AActor* InIgnoreActor);

	bool IsLaunched() const { return bIsLaunched; }
	FName GetHeldHandSocketName() const { return HeldHandSocketName; }

	virtual void Tick(float DeltaSeconds) override;
	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;
	virtual void OnRep_Owner() override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayExplosionFX(FVector_NetQuantize InExplosionLocation, FName InAttackRowName);

private:
	FName ResolveThrowableAttackRowName() const;
	UFUNCTION()
	void OnRep_ThrowableItemRowName();

	UFUNCTION()
	void OnRep_IsLaunched();

	UFUNCTION()
	void OnProjectileMovementBounce(const FHitResult& InImpactResult, const FVector& InImpactVelocity);

	void ApplyThrowableVisuals();
	void AttachMeshesToCharacterHand(ACharacter* InHolderCharacter);
	void DetachMeshesToProjectileRoot();
	void StartProjectileFlight(const FVector& InLaunchLocation, const FVector& InLaunchVelocity, AActor* InIgnoreActor, bool bTeleportToLaunchLocation);
	void InitializeLaunchVisualTumble(const FVector& InLaunchVelocity);
	void UpdateVisualTumble(float InDeltaSeconds);
	void ApplyWorldTumbleToMesh();
	void StartFuseTimer();

	void ClearLaunchIgnoreActor();
	void Explode();
	bool HasExplosionLineOfSight(const FVector& InOrigin, const AActor* InTargetActor) const;
	void ApplyExplosionDamageToActor(AActor* InTargetActor, float InDamageAmount, const FVector& InExplosionOrigin);

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USphereComponent> CollisionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> GrenadeMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> FirstPersonGrenadeMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UProjectileMovementComponent> ProjectileMovementComponent;

	UPROPERTY(ReplicatedUsing = OnRep_ThrowableItemRowName)
	FName ThrowableItemRowName = NAME_None;

	UPROPERTY(ReplicatedUsing = OnRep_IsLaunched)
	bool bIsLaunched = false;

	UPROPERTY(Replicated)
	FVector_NetQuantize10 ReplicatedLaunchVelocity = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|HandAttach")
	FName HeldHandSocketName = FName(TEXT("HandGrip_L"));

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|HandAttach")
	FVector HeldHandRelativeLocation = FVector(0.0f, 0.0f, -7.68f);

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|HandAttach")
	FRotator HeldHandRelativeRotation = FRotator::ZeroRotator;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Visual", meta = (ClampMin = "0.1", ClampMax = "3.0"))
	float ProjectileScaleFromFieldScale = 0.75f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Visual")
	FVector MeshPivotCenterOffset = FVector(0.0f, 0.0f, -7.68f);

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Visual", meta = (ClampMin = "0.0", ClampMax = "1440.0"))
	float AirTumblePitchDegPerSec = 520.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Visual", meta = (ClampMin = "0.0", ClampMax = "1440.0"))
	float AirTumbleRollDegPerSec = 240.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Visual", meta = (ClampMin = "0.0", ClampMax = "1440.0"))
	float AirTumbleYawDegPerSec = 135.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Visual", meta = (ClampMin = "1.0", ClampMax = "30.0"))
	float SurfaceTipToSideInterpSpeed = 8.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Combat")
	FName DefaultAttackRowName = NAME_None;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Explosion", meta = (ClampMin = "0.2", ClampMax = "15.0"))
	float FuseDuration = 2.4f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Explosion", meta = (ClampMin = "0.0"))
	float BaseDamage = 95.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Explosion", meta = (ClampMin = "0.0"))
	float MinimumDamage = 20.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Explosion", meta = (ClampMin = "10.0"))
	float ExplosionInnerRadius = 160.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Explosion", meta = (ClampMin = "50.0"))
	float ExplosionOuterRadius = 480.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Explosion", meta = (ClampMin = "0.0"))
	float ExplosionImpulseStrength = 750.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Effect")
	TSubclassOf<UGameplayEffect> DamageGameplayEffectClass;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|FX")
	TObjectPtr<UNiagaraSystem> ExplosionNiagaraSystem;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Audio")
	TObjectPtr<USoundBase> BounceSound;

	UPROPERTY(EditDefaultsOnly, Category = "Projectile|Audio")
	TObjectPtr<USoundBase> ExplosionSound;

	FVector AppliedMeshScale = FVector(1.1f);
	FQuat CurrentTumbleQuat = FQuat::Identity;
	FVector CurrentAngularVelocityRad = FVector::ZeroVector;
	FVector LastSurfaceNormal = FVector::UpVector;
	FTimerHandle FuseTimerHandle;
	FTimerHandle ClearIgnoreTimerHandle;
	TWeakObjectPtr<AActor> LaunchIgnoreActor;
	double LastBounceSoundTime = -10.0;
	bool bHasTouchedSurface = false;
	bool bFlightStarted = false;
	bool bHasExploded = false;
};
