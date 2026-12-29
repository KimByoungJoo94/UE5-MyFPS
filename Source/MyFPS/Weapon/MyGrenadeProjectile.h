#pragma once

#include "GameFramework/Actor.h"
#include "Engine/NetSerialization.h"
#include "MyGrenadeProjectile.generated.h"

class UGameplayEffect;
class UNiagaraComponent;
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

	void InitializeThrow(const FVector& InThrowDirection, AActor* InIgnoreActor);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(NetMulticast, Unreliable)
	void MulticastPlayExplosionFX(FVector_NetQuantize InExplosionLocation);

private:
	UFUNCTION()
	void OnProjectileMovementBounce(const FHitResult& InImpactResult, const FVector& InImpactVelocity);

	void ClearLaunchIgnoreActor();
	void Explode();
	bool HasExplosionLineOfSight(const FVector& InOrigin, const AActor* InTargetActor) const;
	void ApplyExplosionDamageToActor(AActor* InTargetActor, float InDamageAmount, const FVector& InExplosionOrigin);

private:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<USphereComponent> CollisionComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UStaticMeshComponent> GrenadeMeshComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile|FX", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UNiagaraComponent> TrailNiagaraComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UProjectileMovementComponent> ProjectileMovementComponent;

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

	FTimerHandle FuseTimerHandle;
	FTimerHandle ClearIgnoreTimerHandle;
	TWeakObjectPtr<AActor> LaunchIgnoreActor;
	double LastBounceSoundTime = -10.0;
	bool bHasExploded = false;
};
