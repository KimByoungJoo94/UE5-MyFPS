#pragma once

#include "GameFramework/PlayerState.h"
#include "AbilitySystemInterface.h"
#include "Item/MyInventoryTypes.h"
#include "MyPlayerState.generated.h"

class AMyPlayerCharacter;
class UAbilitySystemComponent;
class UMyHealthAttributeSet;

struct FMySavedPlayerLoadout
{
	TArray<FMyInventoryItem> SavedItemArray;
	TArray<int32> SavedWeaponSlotArray;
	int32 SavedActiveSlotIndex = INDEX_NONE;
	FName SavedThrowableSlotRowName = NAME_None;
	int32 SavedNextInstanceId = 1;
	bool bHasSavedData = false;
};

UCLASS()
class MYFPS_API AMyPlayerState : public APlayerState, public IAbilitySystemInterface
{
	GENERATED_BODY()

public:
	AMyPlayerState();

	virtual UAbilitySystemComponent* GetAbilitySystemComponent() const override;
	UMyHealthAttributeSet* GetHealthAttributeSet() const { return HealthAttributeSet; }

	void SaveLoadoutFromCharacter(const AMyPlayerCharacter* InCharacter);
	void ApplySavedLoadoutToCharacter(AMyPlayerCharacter* InCharacter) const;
	void ClearSavedLoadout();
	bool HasSavedLoadout() const { return SavedPlayerLoadout.bHasSavedData; }

protected:
	virtual void OnRep_Owner() override;

private:
	UPROPERTY(VisibleAnywhere, Category = "Abilities")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, Category = "Attributes")
	TObjectPtr<UMyHealthAttributeSet> HealthAttributeSet;

	FMySavedPlayerLoadout SavedPlayerLoadout;
};
