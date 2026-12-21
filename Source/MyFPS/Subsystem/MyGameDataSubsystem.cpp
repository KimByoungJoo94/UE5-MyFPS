#include "Subsystem/MyGameDataSubsystem.h"

#include "AssetRegistry/AssetData.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "MyFPS.h"

namespace
{
	const FName DataTableDirectory(TEXT("/Game/MyFPS/Data/DataTable"));
	const FString ReferencedDataTablePrefix(TEXT("/Game/MyFPS/Data/DataTable/Referenced"));
	const FName DataAssetDirectory(TEXT("/Game/MyFPS/Data/DataAsset"));

	void FindAssetsInDirectory(IAssetRegistry& InAssetRegistry, FName InDirectory, const UClass& InAssetClass, TArray<FAssetData>& OutAssetDataArray)
	{
#if WITH_EDITOR
		InAssetRegistry.ScanPathsSynchronous({ InDirectory.ToString() });
#endif

		FARFilter Filter;
		Filter.PackagePaths.Add(InDirectory);
		Filter.ClassPaths.Add(InAssetClass.GetClassPathName());
		Filter.bRecursivePaths = true;
		Filter.bRecursiveClasses = true;

		InAssetRegistry.GetAssets(Filter, OutAssetDataArray);
	}
}

UMyGameDataSubsystem* UMyGameDataSubsystem::Get(const UObject* InWorldContextObject)
{
	if (InWorldContextObject == nullptr || GEngine == nullptr)
	{
		return nullptr;
	}

	const UWorld* World = GEngine->GetWorldFromContextObject(InWorldContextObject, EGetWorldErrorMode::ReturnNull);
	UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	return GameInstance ? GameInstance->GetSubsystem<UMyGameDataSubsystem>() : nullptr;
}

const UDataTable* UMyGameDataSubsystem::FindDataTableByRowStruct(const UObject* InWorldContextObject, const UScriptStruct* InRowStruct)
{
	if (InRowStruct == nullptr)
	{
		return nullptr;
	}

	if (const UMyGameDataSubsystem* Subsystem = Get(InWorldContextObject))
	{
		return Subsystem->GetDataTableByRowStruct(InRowStruct);
	}

#if WITH_EDITOR
	IAssetRegistry& AssetRegistry = FAssetRegistryModule::GetRegistry();
	TArray<FAssetData> AssetDataArray;
	FindAssetsInDirectory(AssetRegistry, DataTableDirectory, *UDataTable::StaticClass(), AssetDataArray);

	for (const FAssetData& AssetData : AssetDataArray)
	{
		if (AssetData.PackagePath.ToString().StartsWith(ReferencedDataTablePrefix))
		{
			continue;
		}

		const UDataTable* DataTable = Cast<UDataTable>(AssetData.GetAsset());
		if (DataTable && DataTable->GetRowStruct() == InRowStruct)
		{
			return DataTable;
		}
	}
#endif

	return nullptr;
}

const UDataTable* UMyGameDataSubsystem::GetDataTableByRowStruct(const UScriptStruct* InRowStruct) const
{
	if (InRowStruct == nullptr)
	{
		return nullptr;
	}

	const TObjectPtr<UDataTable>* FoundDataTable = DataTableMap.Find(InRowStruct);
	return FoundDataTable ? FoundDataTable->Get() : nullptr;
}

void UMyGameDataSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);

	IAssetRegistry& AssetRegistry = FAssetRegistryModule::GetRegistry();
	RegisterDataTables(AssetRegistry);
	RegisterDataAssets(AssetRegistry);
}

void UMyGameDataSubsystem::Deinitialize()
{
	DataTableMap.Reset();
	AssetMap.Reset();

	Super::Deinitialize();
}

void UMyGameDataSubsystem::RegisterDataTables(IAssetRegistry& InAssetRegistry)
{
	TArray<FAssetData> AssetDataArray;
	FindAssetsInDirectory(InAssetRegistry, DataTableDirectory, *UDataTable::StaticClass(), AssetDataArray);

	for (const FAssetData& AssetData : AssetDataArray)
	{
		if (AssetData.PackagePath.ToString().StartsWith(ReferencedDataTablePrefix))
		{
			continue;
		}

		UDataTable* DataTable = Cast<UDataTable>(AssetData.GetAsset());
		if (DataTable == nullptr)
		{
			UE_LOG(LogMyFPS, Warning, TEXT("Failed to load DataTable: %s"), *AssetData.GetObjectPathString());
			continue;
		}

		const UScriptStruct* RowStruct = DataTable->GetRowStruct();
		if (RowStruct == nullptr)
		{
			UE_LOG(LogMyFPS, Warning, TEXT("DataTable has no Row Structure: %s"), *DataTable->GetPathName());
			continue;
		}

		if (TObjectPtr<UDataTable>* RegisteredDataTable = DataTableMap.Find(RowStruct))
		{
			UE_LOG(LogMyFPS, Error, TEXT("Duplicate DataTable Row Structure %s in %s. Lookup for this Row Structure is disabled."),
				*RowStruct->GetPathName(), *DataTable->GetPathName());

			*RegisteredDataTable = nullptr;
			continue;
		}

		DataTableMap.Add(RowStruct, DataTable);
	}
}

void UMyGameDataSubsystem::RegisterDataAssets(IAssetRegistry& InAssetRegistry)
{
	TArray<FAssetData> AssetDataArray;
	FindAssetsInDirectory(InAssetRegistry, DataAssetDirectory, *UDataAsset::StaticClass(), AssetDataArray);

	for (const FAssetData& AssetData : AssetDataArray)
	{
		UDataAsset* DataAsset = Cast<UDataAsset>(AssetData.GetAsset());
		if (DataAsset == nullptr)
		{
			UE_LOG(LogMyFPS, Warning, TEXT("Failed to load Data Asset: %s"), *AssetData.GetObjectPathString());
			continue;
		}

		const UClass* AssetClass = DataAsset->GetClass();
		if (TObjectPtr<UDataAsset>* RegisteredAsset = AssetMap.Find(AssetClass))
		{
			if (const UDataAsset* ExistingAsset = RegisteredAsset->Get())
			{
				UE_LOG(LogMyFPS, Error, TEXT("Duplicate Data Asset class %s in %s and %s. Lookup for this class is disabled."),
					*AssetClass->GetPathName(), *ExistingAsset->GetPathName(), *DataAsset->GetPathName());
				*RegisteredAsset = nullptr;
			}
			continue;
		}

		AssetMap.Add(AssetClass, DataAsset);
	}
}
