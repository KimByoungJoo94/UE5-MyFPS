#include "Manager/MyCheatManager.h"

#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "MyFPS.h"
#include "Setting/MyGameUserSettings.h"

void UMyCheatManager::SetLookSensitivity(float InSensitivity)
{
	UMyGameUserSettings* UserSettings = UMyGameUserSettings::Get();
	if (UserSettings == nullptr)
	{
		NotifyCheatMessage(TEXT("[Cheat] UMyGameUserSettings is not available."));
		return;
	}

	UserSettings->SetMouseSensitivity(InSensitivity);
	NotifyCheatMessage(FString::Printf(TEXT("[Cheat] MouseSensitivity set to %.2f"), UserSettings->GetMouseSensitivity()));
}

void UMyCheatManager::GetLookSensitivity() const
{
	const UMyGameUserSettings* UserSettings = UMyGameUserSettings::Get();
	if (UserSettings == nullptr)
	{
		NotifyCheatMessage(TEXT("[Cheat] UMyGameUserSettings is not available."));
		return;
	}

	NotifyCheatMessage(FString::Printf(TEXT("[Cheat] Current MouseSensitivity: %.2f"), UserSettings->GetMouseSensitivity()));
}

void UMyCheatManager::ResetLookSensitivity()
{
	SetLookSensitivity(UMyGameUserSettings::DefaultMouseSensitivity);
}

void UMyCheatManager::NotifyCheatMessage(const FString& InMessage) const
{
	UE_LOG(LogMyFPS, Log, TEXT("%s"), *InMessage);

	if (APlayerController* OwnerPC = GetPlayerController())
	{
		OwnerPC->ClientMessage(InMessage);
	}

	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(-1, 3.0f, FColor::Cyan, InMessage);
	}
}
