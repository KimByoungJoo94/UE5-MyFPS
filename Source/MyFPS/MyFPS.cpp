// Copyright Epic Games, Inc. All Rights Reserved.

#include "MyFPS.h"

#include "GenericTeamAgentInterface.h"
#include "Modules/ModuleManager.h"

#include "Character/MyCharacter.h"

class FMyFPSModule final : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		FDefaultGameModuleImpl::StartupModule();
		FGenericTeamId::SetAttitudeSolver(&AMyCharacter::EvaluateAttitudeBetweenTeams);
	}
};

IMPLEMENT_PRIMARY_GAME_MODULE(FMyFPSModule, MyFPS, "MyFPS");

DEFINE_LOG_CATEGORY(LogMyFPS);
