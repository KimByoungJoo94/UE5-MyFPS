#include "Data/DataAsset/MyWeaponAnimDataAsset.h"

const FMyWeaponAnimSet* UMyWeaponAnimDataAsset::FindAnimSet(const FGameplayTag& InWeaponTypeTag) const
{
	if (InWeaponTypeTag.IsValid() == false)
	{
		return nullptr;
	}

	FGameplayTag QueryTag = InWeaponTypeTag;
	while (QueryTag.IsValid())
	{
		if (const FMyWeaponAnimSet* FoundSet = WeaponAnimMap.Find(QueryTag))
		{
			return FoundSet;
		}

		QueryTag = QueryTag.RequestDirectParent();
	}

	return nullptr;
}
