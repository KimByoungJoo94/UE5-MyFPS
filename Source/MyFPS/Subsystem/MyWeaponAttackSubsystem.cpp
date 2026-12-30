#include "Subsystem/MyWeaponAttackSubsystem.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "CollisionQueryParams.h"
#include "Components/PrimitiveComponent.h"
#include "Components/SceneComponent.h"
#include "DrawDebugHelpers.h"
#include "Engine/AssetManager.h"
#include "Engine/Engine.h"
#include "Engine/OverlapResult.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RandomStream.h"
#include "NiagaraComponent.h"
#include "NiagaraDataInterfaceArrayFunctionLibrary.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "Perception/AISense_Hearing.h"
#include "Sound/SoundBase.h"

#include "Character/MyCharacter.h"
#include "Common/MyGameplayTags.h"
#include "Data/DataTable/MyItemTableRowData.h"
#include "Data/DataTable/MyWeaponAttackTableRowData.h"
#include "Effect/MyDamageGameplayEffect.h"
#include "Subsystem/MyGameDataSubsystem.h"

UMyWeaponAttackSubsystem* UMyWeaponAttackSubsystem::Get(const UObject* InWorldContextObject)
{
	if (InWorldContextObject == nullptr || GEngine == nullptr)
	{
		return nullptr;
	}

	UWorld* World = GEngine->GetWorldFromContextObject(InWorldContextObject, EGetWorldErrorMode::ReturnNull);
	return World ? World->GetSubsystem<UMyWeaponAttackSubsystem>() : nullptr;
}

bool UMyWeaponAttackSubsystem::IsHeadshotBone(FName InBoneName)
{
	if (InBoneName.IsNone())
	{
		return false;
	}

	static const FName HeadBoneName(TEXT("head"));
	static const FName Neck01BoneName(TEXT("neck_01"));
	static const FName Neck02BoneName(TEXT("neck_02"));
	return InBoneName == HeadBoneName || InBoneName == Neck01BoneName || InBoneName == Neck02BoneName;
}

const FMyWeaponAttackTableRowData* UMyWeaponAttackSubsystem::FindAttackRow(FName InAttackRowName) const
{
	if (InAttackRowName.IsNone())
	{
		return nullptr;
	}

	return UMyGameDataSubsystem::FindDataRow<FMyWeaponAttackTableRowData>(this, InAttackRowName);
}

void UMyWeaponAttackSubsystem::Deinitialize()
{
	PreloadedAssetSet.Reset();
	RequestedPreloadRowSet.Reset();

	Super::Deinitialize();
}

void UMyWeaponAttackSubsystem::PreloadAttackRowAssets(FName InAttackRowName)
{
	UWorld* World = GetWorld();
	if (World == nullptr || World->GetNetMode() == NM_DedicatedServer || InAttackRowName.IsNone())
	{
		return;
	}

	if (RequestedPreloadRowSet.Contains(InAttackRowName))
	{
		return;
	}

	const FMyWeaponAttackTableRowData* AttackData = FindAttackRow(InAttackRowName);
	if (AttackData == nullptr)
	{
		return;
	}

	RequestedPreloadRowSet.Add(InAttackRowName);

	TArray<FSoftObjectPath> AssetPathArray;
	if (AttackData->OriginNiagaraSystem.IsNull() == false)
	{
		AssetPathArray.AddUnique(AttackData->OriginNiagaraSystem.ToSoftObjectPath());
	}
	if (AttackData->TracerNiagaraSystem.IsNull() == false)
	{
		AssetPathArray.AddUnique(AttackData->TracerNiagaraSystem.ToSoftObjectPath());
	}
	if (AttackData->AttackSound.IsNull() == false)
	{
		AssetPathArray.AddUnique(AttackData->AttackSound.ToSoftObjectPath());
	}

	if (AssetPathArray.IsEmpty())
	{
		return;
	}

	TWeakObjectPtr<UMyWeaponAttackSubsystem> WeakThis(this);
	UAssetManager::GetStreamableManager().RequestAsyncLoad(
		AssetPathArray,
		FStreamableDelegate::CreateLambda([WeakThis, AssetPathArray]()
		{
			UMyWeaponAttackSubsystem* StrongThis = WeakThis.Get();
			if (StrongThis == nullptr)
			{
				return;
			}

			for (const FSoftObjectPath& Path : AssetPathArray)
			{
				if (UObject* ResolvedObj = Path.ResolveObject())
				{
					StrongThis->PreloadedAssetSet.Add(ResolvedObj);
				}
			}
		}));
}

void UMyWeaponAttackSubsystem::PreloadItemAttackAssets(FName InItemRowName)
{
	if (InItemRowName.IsNone())
	{
		return;
	}

	const FMyItemTableRowData* ItemRowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, InItemRowName);
	if (ItemRowData == nullptr)
	{
		return;
	}

	if (ItemRowData->ItemType == EMyItemType::Weapon)
	{
		PreloadAttackRowAssets(ItemRowData->WeaponData.AttackRowName);
	}
	else if (ItemRowData->ItemType == EMyItemType::Throwable)
	{
		PreloadAttackRowAssets(ItemRowData->ThrowableData.AttackRowName);
	}
}

void UMyWeaponAttackSubsystem::PerformLocalHitscanTraces(
	FName InAttackRowName,
	float InFallbackMaxRange,
	const FVector& InTraceStart,
	const FVector& InAimDirection,
	const AActor* InIgnoreActor1,
	const AActor* InIgnoreActor2,
	int32 InRandomSeed,
	TArray<FHitResult>& OutHitResultArray) const
{
	OutHitResultArray.Reset();

	UWorld* World = GetWorld();
	const FMyWeaponAttackTableRowData* AttackData = FindAttackRow(InAttackRowName);

	const float EffectiveMaxRange = AttackData
		? FMath::Max(50.0f, AttackData->MaxRange)
		: FMath::Max(50.0f, InFallbackMaxRange);
	const int32 RayCount = (AttackData && AttackData->AttackTraceType == EMyWeaponAttackTraceType::HitscanPellet)
		? FMath::Clamp(AttackData->PelletCount, 1, 32)
		: 1;
	const float SpreadHalfAngleRad = AttackData
		? FMath::DegreesToRadians(FMath::Max(0.0f, AttackData->SpreadHalfAngleDeg))
		: 0.0f;

	const FVector SafeAimDirection = InAimDirection.GetSafeNormal(KINDA_SMALL_NUMBER, FVector::ForwardVector);
	FRandomStream SpreadStream(InRandomSeed);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MyWeaponAttackLocalTrace), false, InIgnoreActor1);
	if (InIgnoreActor2)
	{
		QueryParams.AddIgnoredActor(InIgnoreActor2);
	}
	QueryParams.bReturnPhysicalMaterial = true;

	OutHitResultArray.Reserve(RayCount);
	for (int32 RayIndex = 0; RayIndex < RayCount; ++RayIndex)
	{
		const FVector ShotDirection = (SpreadHalfAngleRad > KINDA_SMALL_NUMBER)
			? SpreadStream.VRandCone(SafeAimDirection, SpreadHalfAngleRad)
			: SafeAimDirection;
		const FVector TraceEnd = InTraceStart + (ShotDirection * EffectiveMaxRange);

		FHitResult HitResult(InTraceStart, TraceEnd);
		if (World)
		{
			const bool bHit = World->LineTraceSingleByChannel(HitResult, InTraceStart, TraceEnd, ECC_Visibility, QueryParams);
			if (bHit == false)
			{
				HitResult.TraceStart = InTraceStart;
				HitResult.TraceEnd = TraceEnd;
				HitResult.Location = TraceEnd;
				HitResult.ImpactPoint = TraceEnd;
			}
		}

		OutHitResultArray.Add(HitResult);
	}
}

void UMyWeaponAttackSubsystem::ValidateAndApplyHitscanAttack(
	FName InAttackRowName,
	float InFallbackBaseDamage,
	float InFallbackMaxRange,
	TSubclassOf<UGameplayEffect> InFallbackDamageEffectClass,
	UAbilitySystemComponent* InSourceASC,
	AActor* InInstigatorActor,
	AActor* InCauserActor,
	const FVector& InServerViewLocation,
	const FRotator& InServerViewRotation,
	const TArray<FHitResult>& InClientHitArray,
	TArray<FVector_NetQuantize>& OutValidatedImpactPointArray) const
{
	OutValidatedImpactPointArray.Reset();

	UWorld* World = GetWorld();
	if (World == nullptr || InClientHitArray.IsEmpty())
	{
		return;
	}

	const FMyWeaponAttackTableRowData* AttackData = FindAttackRow(InAttackRowName);
	const float EffectiveMaxRange = AttackData
		? FMath::Max(50.0f, AttackData->MaxRange)
		: FMath::Max(50.0f, InFallbackMaxRange);
	const int32 MaxAllowedRays = (AttackData && AttackData->AttackTraceType == EMyWeaponAttackTraceType::HitscanPellet)
		? FMath::Clamp(AttackData->PelletCount, 1, 32)
		: 1;
	const int32 ClampedRayCount = FMath::Min(InClientHitArray.Num(), MaxAllowedRays);

	const APawn* InstigatorPawn = Cast<APawn>(InInstigatorActor);
	const bool bIsListenServerLocalOwner = InstigatorPawn != nullptr && InstigatorPawn->IsLocallyControlled();

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MyWeaponAttackServerTrace), false, InInstigatorActor);
	if (InCauserActor)
	{
		QueryParams.AddIgnoredActor(InCauserActor);
	}
	QueryParams.bReturnPhysicalMaterial = true;

	struct FPendingTargetDamage
	{
		float TotalDamage = 0.0f;
		FHitResult RepresentativeHit;
	};
	TMap<AActor*, FPendingTargetDamage> AggregatedDamageMap;
	OutValidatedImpactPointArray.Reserve(ClampedRayCount);

	for (int32 RayIndex = 0; RayIndex < ClampedRayCount; ++RayIndex)
	{
		const FHitResult& ClientHit = InClientHitArray[RayIndex];
		FHitResult ValidatedHit = ClientHit;

		if (bIsListenServerLocalOwner == false)
		{
			const FVector ClientTraceStart(ClientHit.TraceStart);
			const bool bOriginWithinTolerance = FVector::DistSquared(ClientTraceStart, InServerViewLocation) <= FMath::Square(250.0f);
			const FVector TraceStart = bOriginWithinTolerance ? ClientTraceStart : InServerViewLocation;

			const FVector ClientTargetPoint = ClientHit.bBlockingHit
				? FVector(ClientHit.ImpactPoint)
				: FVector(ClientHit.TraceEnd);
			FVector AimDirection = (ClientTargetPoint - TraceStart).GetSafeNormal();
			if (AimDirection.IsNearlyZero())
			{
				AimDirection = InServerViewRotation.Vector();
			}

			const FVector TraceEnd = TraceStart + (AimDirection * EffectiveMaxRange);
			ValidatedHit = FHitResult(TraceStart, TraceEnd);
			if (World->LineTraceSingleByChannel(ValidatedHit, TraceStart, TraceEnd, ECC_Visibility, QueryParams) == false)
			{
				ValidatedHit.TraceStart = TraceStart;
				ValidatedHit.TraceEnd = TraceEnd;
				ValidatedHit.Location = TraceEnd;
				ValidatedHit.ImpactPoint = TraceEnd;
			}
		}

		const FVector FinalImpactPoint = ValidatedHit.bBlockingHit
			? FVector(ValidatedHit.ImpactPoint)
			: FVector(ValidatedHit.TraceEnd);
		OutValidatedImpactPointArray.Add(FinalImpactPoint);

		if (ValidatedHit.bBlockingHit == false)
		{
			continue;
		}

		AActor* HitActor = ValidatedHit.GetActor();
		if (IsValid(HitActor) == false || HitActor == InInstigatorActor)
		{
			continue;
		}

		float EvaluatedHitDamage = 0.0f;
		if (AttackData)
		{
			if (AttackData->bApplyDamage == false)
			{
				continue;
			}
			EvaluatedHitDamage = EvaluateHitscanDamage(*AttackData, ValidatedHit);
		}
		else
		{
			EvaluatedHitDamage = FMath::Max(0.0f, InFallbackBaseDamage);
		}

		if (EvaluatedHitDamage <= KINDA_SMALL_NUMBER)
		{
			continue;
		}

		FPendingTargetDamage& TargetEntry = AggregatedDamageMap.FindOrAdd(HitActor);
		if (TargetEntry.TotalDamage <= 0.0f || IsHeadshotBone(ValidatedHit.BoneName))
		{
			TargetEntry.RepresentativeHit = ValidatedHit;
		}
		TargetEntry.TotalDamage += EvaluatedHitDamage;
	}

	if (AggregatedDamageMap.IsEmpty())
	{
		return;
	}

	TSubclassOf<UGameplayEffect> EffectiveDamageEffectClass = (AttackData && AttackData->DamageEffectClass)
		? AttackData->DamageEffectClass
		: InFallbackDamageEffectClass;
	if (EffectiveDamageEffectClass == nullptr)
	{
		EffectiveDamageEffectClass = UMyDamageGameplayEffect::StaticClass();
	}

	for (const TPair<AActor*, FPendingTargetDamage>& Pair : AggregatedDamageMap)
	{
		AActor* TargetActor = Pair.Key;
		if (IsValid(TargetActor) == false || Pair.Value.TotalDamage <= KINDA_SMALL_NUMBER)
		{
			continue;
		}

		if (InInstigatorActor && TargetActor != InInstigatorActor &&
			AMyCharacter::EvaluateAttitudeBetweenActors(InInstigatorActor, TargetActor) == ETeamAttitude::Friendly)
		{
			continue;
		}

		if (const AMyCharacter* TargetCharacter = Cast<AMyCharacter>(TargetActor))
		{
			if (TargetCharacter->IsDamageInvulnerable() || TargetCharacter->IsAlive() == false)
			{
				continue;
			}
		}

		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
		if (TargetASC == nullptr)
		{
			continue;
		}

		ApplyDamageEffectToTarget(
			InSourceASC,
			TargetASC,
			EffectiveDamageEffectClass,
			Pair.Value.TotalDamage,
			InInstigatorActor,
			InCauserActor,
			&Pair.Value.RepresentativeHit,
			nullptr);

		if (AMyCharacter* DamagedCharacter = Cast<AMyCharacter>(TargetActor))
		{
			DamagedCharacter->NotifyDamagedByActor(InInstigatorActor, Pair.Value.TotalDamage);
		}
	}

	if (InInstigatorActor)
	{
		UAISense_Hearing::ReportNoiseEvent(World, InServerViewLocation, 1.0f, InInstigatorActor, 2200.0f);
	}
}

bool UMyWeaponAttackSubsystem::ExecuteRadialAttack(
	FName InAttackRowName,
	const FVector& InOrigin,
	APawn* InInstigatorPawn,
	AActor* InCauserActor) const
{
	UWorld* World = GetWorld();
	const FMyWeaponAttackTableRowData* AttackData = FindAttackRow(InAttackRowName);
	if (World == nullptr || AttackData == nullptr)
	{
		return false;
	}

	const float EffectiveOuterRadius = FMath::Max(10.0f, AttackData->OuterRadius);
	if (AttackData->bApplyDamage == false && AttackData->PhysicsImpulseStrength <= KINDA_SMALL_NUMBER)
	{
		return true;
	}

	FCollisionObjectQueryParams ObjectQueryParams;
	ObjectQueryParams.AddObjectTypesToQuery(ECC_Pawn);
	ObjectQueryParams.AddObjectTypesToQuery(ECC_PhysicsBody);
	ObjectQueryParams.AddObjectTypesToQuery(ECC_WorldDynamic);

	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(MyWeaponAttackRadialOverlap), false, InCauserActor);

	TArray<FOverlapResult> OverlapResultArray;
	World->OverlapMultiByObjectType(
		OverlapResultArray,
		InOrigin,
		FQuat::Identity,
		ObjectQueryParams,
		FCollisionShape::MakeSphere(EffectiveOuterRadius),
		QueryParams);

	UAbilitySystemComponent* SourceASC = InInstigatorPawn
		? UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(InInstigatorPawn)
		: nullptr;
	TSubclassOf<UGameplayEffect> EffectiveDamageEffectClass = AttackData->DamageEffectClass
		? AttackData->DamageEffectClass
		: TSubclassOf<UGameplayEffect>(UMyDamageGameplayEffect::StaticClass());

	TSet<AActor*> DamagedActorSet;
	for (const FOverlapResult& Overlap : OverlapResultArray)
	{
		UPrimitiveComponent* HitComponent = Overlap.GetComponent();
		if (HitComponent && HitComponent->IsSimulatingPhysics() && AttackData->PhysicsImpulseStrength > KINDA_SMALL_NUMBER)
		{
			HitComponent->AddRadialImpulse(
				InOrigin,
				EffectiveOuterRadius,
				AttackData->PhysicsImpulseStrength,
				ERadialImpulseFalloff::RIF_Linear,
				true);
		}

		if (AttackData->bApplyDamage == false)
		{
			continue;
		}

		AActor* TargetActor = Overlap.GetActor();
		if (IsValid(TargetActor) == false || TargetActor == InCauserActor || DamagedActorSet.Contains(TargetActor))
		{
			continue;
		}

		if (InInstigatorPawn && TargetActor != InInstigatorPawn &&
			AMyCharacter::EvaluateAttitudeBetweenActors(InInstigatorPawn, TargetActor) == ETeamAttitude::Friendly)
		{
			continue;
		}

		if (const AMyCharacter* TargetCharacter = Cast<AMyCharacter>(TargetActor))
		{
			if (TargetCharacter->IsDamageInvulnerable() || TargetCharacter->IsAlive() == false)
			{
				continue;
			}
		}

		UAbilitySystemComponent* TargetASC = UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(TargetActor);
		if (TargetASC == nullptr)
		{
			continue;
		}

		if (AttackData->bRequireLineOfSight && HasRadialLineOfSight(InOrigin, TargetActor, InCauserActor) == false)
		{
			continue;
		}

		DamagedActorSet.Add(TargetActor);

		float DistanceToTarget = FVector::Dist(InOrigin, TargetActor->GetActorLocation());
		if (HitComponent)
		{
			FVector ClosestPoint = TargetActor->GetActorLocation();
			if (HitComponent->GetClosestPointOnCollision(InOrigin, ClosestPoint) >= 0.0f)
			{
				DistanceToTarget = FVector::Dist(InOrigin, ClosestPoint);
			}
		}

		const float FinalDamage = EvaluateRadialDamage(*AttackData, DistanceToTarget);
		if (FinalDamage > KINDA_SMALL_NUMBER)
		{
			ApplyDamageEffectToTarget(
				SourceASC,
				TargetASC,
				EffectiveDamageEffectClass,
				FinalDamage,
				InInstigatorPawn,
				InCauserActor,
				nullptr,
				&InOrigin);

			if (AMyCharacter* DamagedCharacter = Cast<AMyCharacter>(TargetActor))
			{
				DamagedCharacter->NotifyDamagedByActor(InInstigatorPawn, FinalDamage);
			}
		}
	}

	if (InInstigatorPawn)
	{
		UAISense_Hearing::ReportNoiseEvent(World, InOrigin, 1.25f, InInstigatorPawn, 2800.0f);
	}

	return true;
}

bool UMyWeaponAttackSubsystem::PlayWeaponFireAttackFX(
	FName InAttackRowName,
	USceneComponent* InMuzzleAttachComponent,
	FName InMuzzleSocketName,
	bool bInUseFirstPersonPrimitive,
	const FVector& InFallbackMuzzleLocation,
	const TArray<FVector>& InImpactPointArray,
	USoundBase* InFallbackSound,
	bool bInDrawDebug,
	float InDebugDuration) const
{
	UWorld* World = GetWorld();
	if (World == nullptr || World->GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}

	FVector MuzzleLocation = InFallbackMuzzleLocation;
	FRotator MuzzleRotation = FRotator::ZeroRotator;
	if (IsValid(InMuzzleAttachComponent))
	{
		if (InMuzzleSocketName.IsNone() == false && InMuzzleAttachComponent->DoesSocketExist(InMuzzleSocketName))
		{
			const FTransform SocketTransform = InMuzzleAttachComponent->GetSocketTransform(InMuzzleSocketName, RTS_World);
			MuzzleLocation = SocketTransform.GetLocation();
			MuzzleRotation = SocketTransform.Rotator();
		}
		else
		{
			MuzzleLocation = InMuzzleAttachComponent->GetComponentLocation();
			MuzzleRotation = InMuzzleAttachComponent->GetComponentRotation();
		}
	}

	FVector ShotDirection = MuzzleRotation.Vector();
	if (InImpactPointArray.IsEmpty() == false)
	{
		const FVector ToImpact = (InImpactPointArray[0] - MuzzleLocation).GetSafeNormal();
		if (ToImpact.IsNearlyZero() == false)
		{
			ShotDirection = ToImpact;
			MuzzleRotation = ShotDirection.Rotation();
		}
	}

	const FMyWeaponAttackTableRowData* AttackData = FindAttackRow(InAttackRowName);
	USoundBase* ResolvedSound = (AttackData && AttackData->AttackSound.IsNull() == false)
		? AttackData->AttackSound.LoadSynchronous()
		: InFallbackSound;
	if (ResolvedSound)
	{
		UGameplayStatics::PlaySoundAtLocation(World, ResolvedSound, MuzzleLocation);
	}

	if (AttackData)
	{
		static const FName TriggerParamName(TEXT("User.Trigger"));
		static const FName DirectionParamName(TEXT("User.Direction"));
		static const FName MuzzlePosParamName(TEXT("User.MuzzlePosition"));
		static const FName ImpactArrayParamName(TEXT("User.ImpactPositions"));

		if (AttackData->OriginNiagaraSystem.IsNull() == false)
		{
			if (UNiagaraSystem* OriginSystem = AttackData->OriginNiagaraSystem.LoadSynchronous())
			{
				UNiagaraComponent* MuzzleFXComp = nullptr;
				if (IsValid(InMuzzleAttachComponent))
				{
					MuzzleFXComp = UNiagaraFunctionLibrary::SpawnSystemAttached(
						OriginSystem,
						InMuzzleAttachComponent,
						InMuzzleSocketName,
						FVector::ZeroVector,
						FRotator::ZeroRotator,
						AttackData->OriginFXScale,
						EAttachLocation::SnapToTarget,
						true,
						ENCPoolMethod::None,
						false,
						false);
				}
				else
				{
					MuzzleFXComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
						World,
						OriginSystem,
						MuzzleLocation,
						MuzzleRotation,
						AttackData->OriginFXScale,
						true,
						false,
						ENCPoolMethod::None,
						false);
				}

				if (MuzzleFXComp)
				{
#if WITH_EDITORONLY_DATA
					MuzzleFXComp->bWaitForCompilationOnActivate = true;
#endif
					if (bInUseFirstPersonPrimitive)
					{
						MuzzleFXComp->SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
						MuzzleFXComp->SetOnlyOwnerSee(true);
					}
					MuzzleFXComp->SetVariableVec3(DirectionParamName, ShotDirection);
					MuzzleFXComp->SetVariableBool(TriggerParamName, true);
					MuzzleFXComp->Activate(true);
				}
			}
		}

		if (AttackData->TracerNiagaraSystem.IsNull() == false && InImpactPointArray.IsEmpty() == false)
		{
			if (UNiagaraSystem* TracerSystem = AttackData->TracerNiagaraSystem.LoadSynchronous())
			{
				UNiagaraComponent* TracerFXComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
					World,
					TracerSystem,
					MuzzleLocation,
					MuzzleRotation,
					FVector::OneVector,
					true,
					false,
					ENCPoolMethod::None,
					false);
				if (TracerFXComp)
				{
#if WITH_EDITORONLY_DATA
					TracerFXComp->bWaitForCompilationOnActivate = true;
#endif
					TracerFXComp->SetVariablePosition(MuzzlePosParamName, MuzzleLocation);
					UNiagaraDataInterfaceArrayFunctionLibrary::SetNiagaraArrayVector(
						TracerFXComp,
						ImpactArrayParamName,
						InImpactPointArray);
					TracerFXComp->SetVariableBool(TriggerParamName, true);
					TracerFXComp->Activate(true);
				}
			}
		}
	}

#if ENABLE_DRAW_DEBUG
	if (bInDrawDebug && InDebugDuration > 0.0f)
	{
		for (const FVector& ImpactPoint : InImpactPointArray)
		{
			DrawDebugLine(World, MuzzleLocation, ImpactPoint, FColor::Yellow, false, InDebugDuration, 0, 0.7f);
			DrawDebugPoint(World, ImpactPoint, 7.0f, FColor::Orange, false, InDebugDuration);
		}
	}
#endif

	return AttackData != nullptr;
}

bool UMyWeaponAttackSubsystem::PlayOriginAttackFX(
	FName InAttackRowName,
	const FVector& InOriginLocation,
	const FVector& InDirection,
	USoundBase* InFallbackSound) const
{
	UWorld* World = GetWorld();
	if (World == nullptr || World->GetNetMode() == NM_DedicatedServer)
	{
		return false;
	}

	const FMyWeaponAttackTableRowData* AttackData = FindAttackRow(InAttackRowName);
	USoundBase* ResolvedSound = (AttackData && AttackData->AttackSound.IsNull() == false)
		? AttackData->AttackSound.LoadSynchronous()
		: InFallbackSound;
	if (ResolvedSound)
	{
		UGameplayStatics::PlaySoundAtLocation(World, ResolvedSound, InOriginLocation);
	}

	if (AttackData && AttackData->OriginNiagaraSystem.IsNull() == false)
	{
		if (UNiagaraSystem* OriginSystem = AttackData->OriginNiagaraSystem.LoadSynchronous())
		{
			const FVector SafeDir = InDirection.GetSafeNormal(KINDA_SMALL_NUMBER, FVector::UpVector);
			UNiagaraComponent* SpawnedComp = UNiagaraFunctionLibrary::SpawnSystemAtLocation(
				World,
				OriginSystem,
				InOriginLocation,
				FRotator::ZeroRotator,
				AttackData->OriginFXScale,
				true,
				false,
				ENCPoolMethod::None,
				false);
			if (SpawnedComp)
			{
#if WITH_EDITORONLY_DATA
				SpawnedComp->bWaitForCompilationOnActivate = true;
#endif
				SpawnedComp->SetVariableVec3(FName(TEXT("User.Direction")), SafeDir);
				SpawnedComp->SetVariableBool(FName(TEXT("User.Trigger")), true);
				SpawnedComp->Activate(true);
			}
			return true;
		}
	}

	return AttackData != nullptr;
}

float UMyWeaponAttackSubsystem::EvaluateHitscanDamage(
	const FMyWeaponAttackTableRowData& InAttackData, const FHitResult& InHitResult) const
{
	if (InAttackData.bApplyDamage == false)
	{
		return 0.0f;
	}

	float FinalDamage = FMath::Max(0.0f, InAttackData.BaseDamage);
	if (InAttackData.bEnableDistanceFalloff)
	{
		const float HitDistance = FVector::Dist(InHitResult.TraceStart, InHitResult.ImpactPoint);
		const float FalloffStart = FMath::Max(0.0f, InAttackData.FalloffStartDistance);
		const float FalloffEnd = FMath::Max(FalloffStart + 1.0f, InAttackData.MaxRange);
		if (HitDistance > FalloffStart)
		{
			const float Alpha = FMath::Clamp((HitDistance - FalloffStart) / (FalloffEnd - FalloffStart), 0.0f, 1.0f);
			FinalDamage = FMath::Lerp(FinalDamage, FMath::Max(0.0f, InAttackData.MinimumDamage), Alpha);
		}
	}

	if (InAttackData.bAllowHeadshot && IsHeadshotBone(InHitResult.BoneName))
	{
		if (Cast<AMyCharacter>(InHitResult.GetActor()) != nullptr)
		{
			FinalDamage *= FMath::Max(1.0f, InAttackData.HeadshotMultiplier);
		}
	}

	return FinalDamage;
}

float UMyWeaponAttackSubsystem::EvaluateRadialDamage(
	const FMyWeaponAttackTableRowData& InAttackData, float InDistance) const
{
	if (InAttackData.bApplyDamage == false)
	{
		return 0.0f;
	}

	const float MaxDmg = FMath::Max(0.0f, InAttackData.BaseDamage);
	if (InAttackData.bEnableDistanceFalloff == false)
	{
		return MaxDmg;
	}

	const float EffectiveOuter = FMath::Max(10.0f, InAttackData.OuterRadius);
	const float EffectiveInner = FMath::Clamp(InAttackData.InnerRadius, 0.0f, EffectiveOuter);
	if (InDistance <= EffectiveInner || EffectiveOuter <= EffectiveInner)
	{
		return MaxDmg;
	}

	const float FalloffAlpha = FMath::Clamp((InDistance - EffectiveInner) / (EffectiveOuter - EffectiveInner), 0.0f, 1.0f);
	return FMath::Lerp(MaxDmg, FMath::Max(0.0f, InAttackData.MinimumDamage), FalloffAlpha);
}

bool UMyWeaponAttackSubsystem::HasRadialLineOfSight(
	const FVector& InOrigin, const AActor* InTargetActor, const AActor* InIgnoreActor) const
{
	const UWorld* World = GetWorld();
	if (World == nullptr || IsValid(InTargetActor) == false)
	{
		return false;
	}

	const FVector TraceStart = InOrigin + FVector(0.0f, 0.0f, 12.0f);
	FCollisionQueryParams TraceParams(SCENE_QUERY_STAT(MyWeaponAttackRadialLOS), false, InIgnoreActor);
	TraceParams.AddIgnoredActor(InTargetActor);

	FHitResult HitResult;
	if (World->LineTraceSingleByChannel(HitResult, TraceStart, InTargetActor->GetActorLocation(), ECC_Visibility, TraceParams) == false)
	{
		return true;
	}

	if (const APawn* TargetPawn = Cast<APawn>(InTargetActor))
	{
		if (World->LineTraceSingleByChannel(HitResult, TraceStart, TargetPawn->GetPawnViewLocation(), ECC_Visibility, TraceParams) == false)
		{
			return true;
		}
	}

	return false;
}

void UMyWeaponAttackSubsystem::ApplyDamageEffectToTarget(
	UAbilitySystemComponent* InSourceASC,
	UAbilitySystemComponent* InTargetASC,
	TSubclassOf<UGameplayEffect> InDamageEffectClass,
	float InDamageAmount,
	AActor* InInstigatorActor,
	AActor* InCauserActor,
	const FHitResult* InOptionalHitResult,
	const FVector* InOptionalOrigin) const
{
	if (InTargetASC == nullptr || InDamageEffectClass == nullptr || InDamageAmount <= KINDA_SMALL_NUMBER)
	{
		return;
	}

	UAbilitySystemComponent* SpecCreatorASC = InSourceASC ? InSourceASC : InTargetASC;
	FGameplayEffectContextHandle EffectContext = SpecCreatorASC->MakeEffectContext();
	if (InCauserActor)
	{
		EffectContext.AddSourceObject(InCauserActor);
	}
	if (InInstigatorActor)
	{
		APawn* InstigatorPawn = Cast<APawn>(InInstigatorActor);
		EffectContext.AddInstigator(InInstigatorActor, InstigatorPawn ? InstigatorPawn->GetController() : nullptr);
	}
	if (InOptionalHitResult)
	{
		EffectContext.AddHitResult(*InOptionalHitResult);
	}
	if (InOptionalOrigin)
	{
		EffectContext.AddOrigin(*InOptionalOrigin);
	}

	const FGameplayEffectSpecHandle DamageSpecHandle = SpecCreatorASC->MakeOutgoingSpec(InDamageEffectClass, 1.0f, EffectContext);
	if (DamageSpecHandle.IsValid())
	{
		DamageSpecHandle.Data->SetSetByCallerMagnitude(MyGameplayTags::Data_Damage, InDamageAmount);
		if (InSourceASC)
		{
			InSourceASC->ApplyGameplayEffectSpecToTarget(*DamageSpecHandle.Data.Get(), InTargetASC);
		}
		else
		{
			InTargetASC->ApplyGameplayEffectSpecToSelf(*DamageSpecHandle.Data.Get());
		}
	}
}
