#pragma once

#include "Engine/DataAsset.h"
#include "Engine/DataTable.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "MyGameDataSubsystem.generated.h"

class IAssetRegistry;
class UObject;
class UScriptStruct;

UCLASS()
class MYFPS_API UMyGameDataSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	static UMyGameDataSubsystem* Get(const UObject* InWorldContextObject);

	template <typename T>
	static const T* FindDataAsset(const UObject* InWorldContextObject)
	{
		static_assert(TIsDerivedFrom<T, UDataAsset>::IsDerived, "T must derive from UDataAsset.");
		const UMyGameDataSubsystem* Subsystem = Get(InWorldContextObject);
		return Subsystem ? Subsystem->GetDataAsset<T>() : nullptr;
	}

	template <typename T>
	static const UDataTable* FindDataTable(const UObject* InWorldContextObject)
	{
		static_assert(TIsDerivedFrom<T, FTableRowBase>::IsDerived, "T must derive from FTableRowBase.");
		return FindDataTableByRowStruct(InWorldContextObject, T::StaticStruct());
	}

	template <typename T>
	static const T* FindDataRow(const UObject* InWorldContextObject, FName InRowName)
	{
		static_assert(TIsDerivedFrom<T, FTableRowBase>::IsDerived, "T must derive from FTableRowBase.");
		if (InRowName.IsNone())
		{
			return nullptr;
		}

		const UDataTable* DataTable = FindDataTable<T>(InWorldContextObject);
		return DataTable ? DataTable->FindRow<T>(InRowName, TEXT("UMyGameDataSubsystem::FindDataRow"), false) : nullptr;
	}

	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

public:
	template <typename T>
	const T* GetDataAsset() const
	{
		static_assert(TIsDerivedFrom<T, UDataAsset>::IsDerived, "T must derive from UDataAsset.");

		const TObjectPtr<UDataAsset>* FoundAsset = AssetMap.Find(T::StaticClass());
		return FoundAsset ? Cast<T>(FoundAsset->Get()) : nullptr;
	}

	template <typename T>
	const UDataTable* GetDataTable() const
	{
		static_assert(TIsDerivedFrom<T, FTableRowBase>::IsDerived, "T must derive from FTableRowBase.");

		return GetDataTableByRowStruct(T::StaticStruct());
	}

	template <typename T>
	const T* GetDataRow(FName InRowName) const
	{
		if (InRowName.IsNone())
		{
			return nullptr;
		}

		const UDataTable* DataTable = GetDataTable<T>();
		if (DataTable == nullptr)
		{
			return nullptr;
		}

		return DataTable->FindRow<T>(InRowName, TEXT("UMyGameDataSubsystem::GetDataRow"), false);
	}

private:
	static const UDataTable* FindDataTableByRowStruct(const UObject* InWorldContextObject, const UScriptStruct* InRowStruct);
	const UDataTable* GetDataTableByRowStruct(const UScriptStruct* InRowStruct) const;

	void RegisterDataTables(IAssetRegistry& InAssetRegistry);
	void RegisterDataAssets(IAssetRegistry& InAssetRegistry);

private:
	UPROPERTY(Transient)
	TMap<TObjectPtr<const UScriptStruct>, TObjectPtr<UDataTable>> DataTableMap;

	UPROPERTY(Transient)
	TMap<TObjectPtr<const UClass>, TObjectPtr<UDataAsset>> AssetMap;
};
