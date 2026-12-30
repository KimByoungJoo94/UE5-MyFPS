#include "MyPlayerController.h"

#include "AbilitySystemBlueprintLibrary.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameplayEffectTypes.h"
#include "Misc/PackageName.h"

#include "Attribute/MyHealthAttributeSet.h"
#include "Character/MyPlayerCharacter.h"
#include "Component/MyEquipmentComponent.h"
#include "Component/MyInventoryComponent.h"
#include "Data/DataTable/MyItemTableRowData.h"
#include "Item/MyFieldItem.h"
#include "Manager/MyCheatManager.h"
#include "Player/MyPlayerCameraManager.h"
#include "Player/MyPlayerState.h"
#include "Subsystem/MyGameDataSubsystem.h"
#include "UI/Inventory/MyInventoryWidget.h"
#include "UI/MyPlayerHUDWidget.h"
#include "Weapon/MyWeapon.h"

AMyPlayerController::AMyPlayerController()
{
	PlayerCameraManagerClass = AMyPlayerCameraManager::StaticClass();
	PlayerHUDWidgetClass = UMyPlayerHUDWidget::StaticClass();
	InventoryWidgetClass = UMyInventoryWidget::StaticClass();
#if UE_WITH_CHEAT_MANAGER
	CheatClass = UMyCheatManager::StaticClass();
#endif
}

void AMyPlayerController::AddCheats(bool bForce)
{
#if UE_WITH_CHEAT_MANAGER
	Super::AddCheats(true);
#else
	Super::AddCheats(bForce);
#endif
}

void AMyPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	RefreshPlayerHUDInteractionPrompt();
	RefreshPlayerHUDCrosshair();
	RefreshPlayerHUDRespawnCountdown();
}

void AMyPlayerController::ToggleInventory()
{
	if (bIsInventoryOpen)
	{
		CloseInventory();
	}
	else
	{
		OpenInventory();
	}
}

void AMyPlayerController::OpenInventory()
{
	if (IsLocalController() == false || bIsInventoryOpen)
	{
		return;
	}

	const AMyPlayerCharacter* ControlledPlayerCharacter = Cast<AMyPlayerCharacter>(GetPawn());
	if (ControlledPlayerCharacter == nullptr || ControlledPlayerCharacter->IsAlive() == false)
	{
		return;
	}

	EnsureInventoryWidgetInitialized();
	if (InventoryWidget == nullptr)
	{
		return;
	}

	BindPlayerHUDToEquipment();
	BindToInventoryComponent();
	RefreshInventoryUI();

	bIsInventoryOpen = true;
	InventoryWidget->SetVisibility(ESlateVisibility::Visible);
	RefreshPlayerHUDCrosshair();

	FlushPressedKeys();

	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(InventoryWidget->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	SetShowMouseCursor(true);
}

void AMyPlayerController::CloseInventory()
{
	if (IsLocalController() == false || bIsInventoryOpen == false)
	{
		return;
	}

	bIsInventoryOpen = false;
	if (InventoryWidget)
	{
		InventoryWidget->SetVisibility(ESlateVisibility::Collapsed);
	}
	RefreshPlayerHUDCrosshair();

	SetInputMode(FInputModeGameOnly());
	SetShowMouseCursor(false);
}

void AMyPlayerController::BeginPlay()
{
	Super::BeginPlay();

	EnsurePlayerHUDInitialized();
	BindPlayerHUDToAbilitySystem();
	BindPlayerHUDToEquipment();
	BindToInventoryComponent();
}

void AMyPlayerController::BeginPlayingState()
{
	Super::BeginPlayingState();

	if (GetLocalPlayer() && bIsInventoryOpen == false)
	{
		SetInputMode(FInputModeGameOnly());
		SetShowMouseCursor(false);
	}

	EnsurePlayerHUDInitialized();
	BindPlayerHUDToAbilitySystem();
	BindPlayerHUDToEquipment();
	BindToInventoryComponent();
}

void AMyPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	ResetIgnoreMoveInput();
	ResetIgnoreLookInput();
	NotifyRespawnCountdownStopped();

	EnsurePlayerHUDInitialized();
	BindPlayerHUDToAbilitySystem();
	BindPlayerHUDToEquipment();
	BindToInventoryComponent();
}

void AMyPlayerController::OnUnPossess()
{
	CloseInventory();
	UnbindFromInventoryComponent();
	UnbindPlayerHUDFromEquipment();
	RefreshPlayerHUDAmmo();
	RefreshPlayerHUDFireMode();
	RefreshPlayerHUDGrenadeCount();
	RefreshPlayerHUDInteractionPrompt();
	RefreshPlayerHUDCrosshair();

	Super::OnUnPossess();
}

void AMyPlayerController::AcknowledgePossession(APawn* InPawn)
{
	Super::AcknowledgePossession(InPawn);

	ResetIgnoreMoveInput();
	ResetIgnoreLookInput();
	bRespawnCountdownActive = false;
	if (PlayerHUDWidget)
	{
		PlayerHUDWidget->UpdateRespawnCountdown(false, 0.0f);
	}

	EnsurePlayerHUDInitialized();
	BindPlayerHUDToAbilitySystem();
	BindPlayerHUDToEquipment();
	BindToInventoryComponent();
}

void AMyPlayerController::OnRep_PlayerState()
{
	Super::OnRep_PlayerState();

	EnsurePlayerHUDInitialized();
	BindPlayerHUDToAbilitySystem();
}

void AMyPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UnbindFromInventoryComponent();
	UnbindPlayerHUDFromEquipment();
	UnbindPlayerHUDFromAbilitySystem();

	if (InventoryWidget)
	{
		InventoryWidget->OnCloseRequested.RemoveAll(this);
		InventoryWidget->RemoveFromParent();
		InventoryWidget = nullptr;
	}

	if (PlayerHUDWidget)
	{
		PlayerHUDWidget->RemoveFromParent();
		PlayerHUDWidget = nullptr;
	}

	bIsInventoryOpen = false;
	Super::EndPlay(EndPlayReason);
}

void AMyPlayerController::EnsurePlayerHUDInitialized()
{
	if (IsLocalController() == false || PlayerHUDWidget != nullptr)
	{
		return;
	}

	TSubclassOf<UMyPlayerHUDWidget> ResolvedWidgetClass = PlayerHUDWidgetClass;
	if (ResolvedWidgetClass == nullptr || ResolvedWidgetClass == UMyPlayerHUDWidget::StaticClass())
	{
		static const TCHAR* DefaultHUDAssetPackage = TEXT("/Game/MyFPS/UI/HUD/WBP_PlayerHUD");
		static const TCHAR* DefaultHUDClassPath = TEXT("/Game/MyFPS/UI/HUD/WBP_PlayerHUD.WBP_PlayerHUD_C");
		if (FPackageName::DoesPackageExist(DefaultHUDAssetPackage))
		{
			if (UClass* LoadedHUDClass = LoadClass<UMyPlayerHUDWidget>(nullptr, DefaultHUDClassPath))
			{
				ResolvedWidgetClass = LoadedHUDClass;
			}
		}
	}

	if (ResolvedWidgetClass == nullptr)
	{
		return;
	}

	PlayerHUDWidget = CreateWidget<UMyPlayerHUDWidget>(this, ResolvedWidgetClass);
	if (PlayerHUDWidget)
	{
		PlayerHUDWidget->AddToViewport(0);
	}
}

void AMyPlayerController::EnsureInventoryWidgetInitialized()
{
	if (IsLocalController() == false || InventoryWidget != nullptr)
	{
		return;
	}

	TSubclassOf<UMyInventoryWidget> ResolvedWidgetClass = InventoryWidgetClass;
	if (ResolvedWidgetClass == nullptr || ResolvedWidgetClass == UMyInventoryWidget::StaticClass())
	{
		static const TCHAR* DefaultInventoryAssetPackage = TEXT("/Game/MyFPS/UI/Inventory/WBP_Inventory");
		static const TCHAR* DefaultInventoryClassPath = TEXT("/Game/MyFPS/UI/Inventory/WBP_Inventory.WBP_Inventory_C");
		if (FPackageName::DoesPackageExist(DefaultInventoryAssetPackage))
		{
			if (UClass* LoadedInventoryClass = LoadClass<UMyInventoryWidget>(nullptr, DefaultInventoryClassPath))
			{
				ResolvedWidgetClass = LoadedInventoryClass;
			}
		}
	}

	if (ResolvedWidgetClass == nullptr)
	{
		return;
	}

	InventoryWidget = CreateWidget<UMyInventoryWidget>(this, ResolvedWidgetClass);
	if (InventoryWidget)
	{
		InventoryWidget->OnCloseRequested.AddUObject(this, &ThisClass::OnInventoryWidgetCloseRequested);
		InventoryWidget->SetVisibility(ESlateVisibility::Collapsed);
		InventoryWidget->AddToViewport(10);
	}
}

void AMyPlayerController::BindPlayerHUDToAbilitySystem()
{
	if (IsLocalController() == false || PlayerHUDWidget == nullptr)
	{
		return;
	}

	UAbilitySystemComponent* AbilitySystemComponent = ResolveAbilitySystemComponent();
	if (BoundAbilitySystemComponent.Get() != AbilitySystemComponent)
	{
		UnbindPlayerHUDFromAbilitySystem();

		if (AbilitySystemComponent)
		{
			BoundAbilitySystemComponent = AbilitySystemComponent;
			HealthChangedDelegateHandle = AbilitySystemComponent
				->GetGameplayAttributeValueChangeDelegate(UMyHealthAttributeSet::GetHealthAttribute())
				.AddUObject(this, &ThisClass::OnHealthAttributeChanged);
			MaxHealthChangedDelegateHandle = AbilitySystemComponent
				->GetGameplayAttributeValueChangeDelegate(UMyHealthAttributeSet::GetMaxHealthAttribute())
				.AddUObject(this, &ThisClass::OnMaxHealthAttributeChanged);
		}
	}

	RefreshPlayerHUDHealth();
}

void AMyPlayerController::UnbindPlayerHUDFromAbilitySystem()
{
	if (UAbilitySystemComponent* AbilitySystemComponent = BoundAbilitySystemComponent.Get())
	{
		if (HealthChangedDelegateHandle.IsValid())
		{
			AbilitySystemComponent
				->GetGameplayAttributeValueChangeDelegate(UMyHealthAttributeSet::GetHealthAttribute())
				.Remove(HealthChangedDelegateHandle);
		}

		if (MaxHealthChangedDelegateHandle.IsValid())
		{
			AbilitySystemComponent
				->GetGameplayAttributeValueChangeDelegate(UMyHealthAttributeSet::GetMaxHealthAttribute())
				.Remove(MaxHealthChangedDelegateHandle);
		}
	}

	HealthChangedDelegateHandle.Reset();
	MaxHealthChangedDelegateHandle.Reset();
	BoundAbilitySystemComponent.Reset();
}

void AMyPlayerController::RefreshPlayerHUDHealth()
{
	if (PlayerHUDWidget == nullptr)
	{
		return;
	}

	const UAbilitySystemComponent* AbilitySystemComponent = BoundAbilitySystemComponent.Get();
	if (AbilitySystemComponent == nullptr)
	{
		return;
	}

	const float CurrentHealth = AbilitySystemComponent->GetNumericAttribute(UMyHealthAttributeSet::GetHealthAttribute());
	const float MaxHealth = AbilitySystemComponent->GetNumericAttribute(UMyHealthAttributeSet::GetMaxHealthAttribute());
	PlayerHUDWidget->UpdateHealth(CurrentHealth, MaxHealth);
}

UAbilitySystemComponent* AMyPlayerController::ResolveAbilitySystemComponent() const
{
	if (const AMyPlayerState* MyPlayerState = GetPlayerState<AMyPlayerState>())
	{
		if (UAbilitySystemComponent* AbilitySystemComponent = MyPlayerState->GetAbilitySystemComponent())
		{
			return AbilitySystemComponent;
		}
	}

	return UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(GetPawn());
}

void AMyPlayerController::BindPlayerHUDToEquipment()
{
	if (IsLocalController() == false)
	{
		return;
	}

	APawn* ControlledPawn = GetPawn();
	UMyEquipmentComponent* EquipmentComponent = ControlledPawn ? ControlledPawn->FindComponentByClass<UMyEquipmentComponent>() : nullptr;
	if (BoundEquipmentComponent.Get() != EquipmentComponent)
	{
		UnbindPlayerHUDFromEquipment();

		if (EquipmentComponent)
		{
			BoundEquipmentComponent = EquipmentComponent;
			EquippedWeaponChangedDelegateHandle = EquipmentComponent->OnEquippedWeaponChanged.AddUObject(
				this, &ThisClass::OnEquippedWeaponChanged);
			WeaponSlotArrayChangedDelegateHandle = EquipmentComponent->OnWeaponSlotArrayChanged.AddUObject(
				this, &ThisClass::OnWeaponSlotArrayChanged);
		}
	}

	BindPlayerHUDToWeapon(EquipmentComponent ? EquipmentComponent->GetEquippedWeapon() : nullptr);
	RefreshPlayerHUDGrenadeCount();
	RefreshInventoryUI();
}

void AMyPlayerController::UnbindPlayerHUDFromEquipment()
{
	UnbindPlayerHUDFromWeapon();

	if (UMyEquipmentComponent* EquipmentComponent = BoundEquipmentComponent.Get())
	{
		if (EquippedWeaponChangedDelegateHandle.IsValid())
		{
			EquipmentComponent->OnEquippedWeaponChanged.Remove(EquippedWeaponChangedDelegateHandle);
		}
		if (WeaponSlotArrayChangedDelegateHandle.IsValid())
		{
			EquipmentComponent->OnWeaponSlotArrayChanged.Remove(WeaponSlotArrayChangedDelegateHandle);
		}
	}

	EquippedWeaponChangedDelegateHandle.Reset();
	WeaponSlotArrayChangedDelegateHandle.Reset();
	BoundEquipmentComponent.Reset();
}

void AMyPlayerController::BindPlayerHUDToWeapon(AMyWeapon* InWeapon)
{
	if (BoundWeapon.Get() != InWeapon)
	{
		UnbindPlayerHUDFromWeapon();

		if (IsValid(InWeapon))
		{
			BoundWeapon = InWeapon;
			WeaponAmmoChangedDelegateHandle = InWeapon->OnAmmoChanged.AddUObject(
				this, &ThisClass::OnWeaponAmmoChanged);
			WeaponFireModeChangedDelegateHandle = InWeapon->OnFireModeChanged.AddUObject(
				this, &ThisClass::OnWeaponFireModeChanged);
		}
	}

	RefreshPlayerHUDAmmo();
	RefreshPlayerHUDFireMode();
}

void AMyPlayerController::UnbindPlayerHUDFromWeapon()
{
	if (AMyWeapon* Weapon = BoundWeapon.Get())
	{
		if (WeaponAmmoChangedDelegateHandle.IsValid())
		{
			Weapon->OnAmmoChanged.Remove(WeaponAmmoChangedDelegateHandle);
		}
		if (WeaponFireModeChangedDelegateHandle.IsValid())
		{
			Weapon->OnFireModeChanged.Remove(WeaponFireModeChangedDelegateHandle);
		}
	}

	WeaponAmmoChangedDelegateHandle.Reset();
	WeaponFireModeChangedDelegateHandle.Reset();
	BoundWeapon.Reset();
}

void AMyPlayerController::RefreshPlayerHUDAmmo()
{
	if (PlayerHUDWidget == nullptr)
	{
		return;
	}

	const AMyWeapon* Weapon = BoundWeapon.Get();
	if (IsValid(Weapon))
	{
		const UMyInventoryComponent* InventoryComponent = BoundInventoryComponent.Get();
		const int32 ReserveAmmo = InventoryComponent
			? InventoryComponent->GetAmmoCountByWeaponType(Weapon->GetWeaponTypeTag())
			: 0;
		PlayerHUDWidget->UpdateAmmo(true, Weapon->GetCurrentAmmo(), ReserveAmmo);
	}
	else
	{
		PlayerHUDWidget->UpdateAmmo(false, 0, 0);
	}
}

void AMyPlayerController::RefreshPlayerHUDFireMode()
{
	if (PlayerHUDWidget == nullptr)
	{
		return;
	}

	const AMyWeapon* Weapon = BoundWeapon.Get();
	if (IsValid(Weapon))
	{
		PlayerHUDWidget->UpdateFireMode(true, Weapon->GetCurrentFireMode());
	}
	else
	{
		PlayerHUDWidget->UpdateFireMode(false, EMyWeaponFireMode::Single);
	}
}

void AMyPlayerController::RefreshPlayerHUDGrenadeCount()
{
	if (PlayerHUDWidget == nullptr)
	{
		return;
	}

	const UMyEquipmentComponent* EquipmentComponent = BoundEquipmentComponent.Get();
	const UMyInventoryComponent* InventoryComponent = BoundInventoryComponent.Get();
	const FName EquippedThrowableRowName = EquipmentComponent ? EquipmentComponent->GetThrowableSlotRowName() : NAME_None;

	if (EquippedThrowableRowName.IsNone() == false && InventoryComponent != nullptr)
	{
		const int32 OwnedCount = InventoryComponent->GetItemCountByRowName(EquippedThrowableRowName);
		if (OwnedCount > 0)
		{
			const FMyItemTableRowData* RowData = UMyGameDataSubsystem::FindDataRow<FMyItemTableRowData>(this, EquippedThrowableRowName);
			const FText DisplayName = (RowData && RowData->DisplayName.IsEmpty() == false)
				? RowData->DisplayName
				: FText::FromName(EquippedThrowableRowName);
			PlayerHUDWidget->UpdateThrowable(true, DisplayName, OwnedCount);
			return;
		}
	}

	PlayerHUDWidget->UpdateThrowable(false, FText::GetEmpty(), 0);
}

void AMyPlayerController::RefreshPlayerHUDInteractionPrompt()
{
	if (IsLocalController() == false || PlayerHUDWidget == nullptr)
	{
		return;
	}

	const AMyPlayerCharacter* PlayerCharacter = bIsInventoryOpen ? nullptr : Cast<AMyPlayerCharacter>(GetPawn());
	const AMyFieldItem* BestFieldItem = (PlayerCharacter && PlayerCharacter->IsAlive())
		? PlayerCharacter->FindBestInteractableFieldItem()
		: nullptr;
	const bool bNewVisible = IsValid(BestFieldItem);
	const FText NewPromptText = bNewVisible ? BestFieldItem->GetInteractionPromptText() : FText::GetEmpty();

	if (bCachedInteractionVisible != bNewVisible || CachedInteractionText.EqualTo(NewPromptText) == false)
	{
		bCachedInteractionVisible = bNewVisible;
		CachedInteractionText = NewPromptText;
		PlayerHUDWidget->UpdateInteractionPrompt(bNewVisible, NewPromptText);
	}
}

void AMyPlayerController::RefreshPlayerHUDCrosshair()
{
	if (IsLocalController() == false || PlayerHUDWidget == nullptr)
	{
		return;
	}

	const AMyPlayerCharacter* PlayerCharacter = bIsInventoryOpen ? nullptr : Cast<AMyPlayerCharacter>(GetPawn());
	bool bNewVisible = false;
	float NewOpacity = 0.0f;

	if (PlayerCharacter && PlayerCharacter->IsAlive())
	{
		const float AimAlpha = PlayerCharacter->GetAimAlpha();
		NewOpacity = 1.0f - FMath::Clamp(AimAlpha / 0.2f, 0.0f, 1.0f);
		bNewVisible = NewOpacity > KINDA_SMALL_NUMBER;
	}

	if (bCachedCrosshairVisible != bNewVisible || FMath::IsNearlyEqual(CachedCrosshairOpacity, NewOpacity, 0.005f) == false)
	{
		bCachedCrosshairVisible = bNewVisible;
		CachedCrosshairOpacity = NewOpacity;
		PlayerHUDWidget->UpdateCrosshair(bNewVisible, NewOpacity);
	}
}

void AMyPlayerController::NotifyRespawnCountdownStarted(float InCountdownDuration)
{
	if (InCountdownDuration <= 0.0f)
	{
		return;
	}

	ClientStartRespawnCountdown(InCountdownDuration);
}

void AMyPlayerController::NotifyRespawnCountdownStopped()
{
	bRespawnCountdownActive = false;
	if (PlayerHUDWidget)
	{
		PlayerHUDWidget->UpdateRespawnCountdown(false, 0.0f);
	}

	if (HasAuthority() && IsLocalController() == false)
	{
		ClientStopRespawnCountdown();
	}
}

void AMyPlayerController::ClientStartRespawnCountdown_Implementation(float InCountdownDuration)
{
	EnsurePlayerHUDInitialized();

	const UWorld* World = GetWorld();
	const double CurrentRealTime = World ? static_cast<double>(World->GetRealTimeSeconds()) : 0.0;
	RespawnCountdownEndRealTime = CurrentRealTime + static_cast<double>(FMath::Max(0.1f, InCountdownDuration));
	bRespawnCountdownActive = true;
	RefreshPlayerHUDRespawnCountdown();
}

void AMyPlayerController::ClientStopRespawnCountdown_Implementation()
{
	bRespawnCountdownActive = false;
	if (PlayerHUDWidget)
	{
		PlayerHUDWidget->UpdateRespawnCountdown(false, 0.0f);
	}
}

void AMyPlayerController::RefreshPlayerHUDRespawnCountdown()
{
	if (IsLocalController() == false || PlayerHUDWidget == nullptr)
	{
		return;
	}

	if (bRespawnCountdownActive == false)
	{
		PlayerHUDWidget->UpdateRespawnCountdown(false, 0.0f);
		return;
	}

	const UWorld* World = GetWorld();
	const double CurrentRealTime = World ? static_cast<double>(World->GetRealTimeSeconds()) : 0.0;
	const float RemainingSeconds = static_cast<float>(FMath::Max(0.0, RespawnCountdownEndRealTime - CurrentRealTime));
	if (RemainingSeconds <= KINDA_SMALL_NUMBER)
	{
		bRespawnCountdownActive = false;
		PlayerHUDWidget->UpdateRespawnCountdown(false, 0.0f);
		return;
	}

	PlayerHUDWidget->UpdateRespawnCountdown(true, RemainingSeconds);
}

void AMyPlayerController::BindToInventoryComponent()
{
	if (IsLocalController() == false)
	{
		return;
	}

	APawn* ControlledPawn = GetPawn();
	UMyInventoryComponent* InventoryComponent = ControlledPawn ? ControlledPawn->FindComponentByClass<UMyInventoryComponent>() : nullptr;
	if (BoundInventoryComponent.Get() != InventoryComponent)
	{
		UnbindFromInventoryComponent();

		if (InventoryComponent)
		{
			BoundInventoryComponent = InventoryComponent;
			InventoryChangedDelegateHandle = InventoryComponent->OnInventoryChanged.AddUObject(
				this, &ThisClass::OnInventoryChanged);
		}
	}

	RefreshPlayerHUDAmmo();
	RefreshPlayerHUDGrenadeCount();
	RefreshInventoryUI();
}

void AMyPlayerController::UnbindFromInventoryComponent()
{
	if (UMyInventoryComponent* InventoryComponent = BoundInventoryComponent.Get())
	{
		if (InventoryChangedDelegateHandle.IsValid())
		{
			InventoryComponent->OnInventoryChanged.Remove(InventoryChangedDelegateHandle);
		}
	}

	InventoryChangedDelegateHandle.Reset();
	BoundInventoryComponent.Reset();
}

void AMyPlayerController::RefreshInventoryUI()
{
	if (InventoryWidget)
	{
		InventoryWidget->RefreshInventoryState(BoundInventoryComponent.Get(), BoundEquipmentComponent.Get());
	}
}

void AMyPlayerController::OnHealthAttributeChanged(const FOnAttributeChangeData& InChangeData)
{
	RefreshPlayerHUDHealth();
}

void AMyPlayerController::OnMaxHealthAttributeChanged(const FOnAttributeChangeData& InChangeData)
{
	RefreshPlayerHUDHealth();
}

void AMyPlayerController::OnEquippedWeaponChanged()
{
	const UMyEquipmentComponent* EquipmentComponent = BoundEquipmentComponent.Get();
	BindPlayerHUDToWeapon(EquipmentComponent ? EquipmentComponent->GetEquippedWeapon() : nullptr);
	RefreshPlayerHUDGrenadeCount();
	RefreshInventoryUI();
}

void AMyPlayerController::OnWeaponSlotArrayChanged()
{
	RefreshPlayerHUDGrenadeCount();
	RefreshInventoryUI();
}

void AMyPlayerController::OnWeaponAmmoChanged(int32 InCurrentAmmo, int32 InMaxAmmo)
{
	RefreshPlayerHUDAmmo();
}

void AMyPlayerController::OnWeaponFireModeChanged(EMyWeaponFireMode InFireMode)
{
	RefreshPlayerHUDFireMode();
}

void AMyPlayerController::OnInventoryChanged()
{
	RefreshPlayerHUDAmmo();
	RefreshPlayerHUDGrenadeCount();
	RefreshInventoryUI();
}

void AMyPlayerController::OnInventoryWidgetCloseRequested()
{
	CloseInventory();
}
