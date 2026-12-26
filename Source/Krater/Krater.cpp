// Copyright Epic Games, Inc. All Rights Reserved.

#include "Krater.h"
#include "Gameplay/KraterTuning.h"
#include "Misc/NetworkVersion.h"
#include "Modules/ModuleManager.h"

class FKraterModule : public FDefaultGameModuleImpl
{
public:
	virtual void StartupModule() override
	{
		// Two games only meet when their tuning is the same too, or they would not dig the same pit: docs/superpowers/specs/2026-12-25-coop-design.md
		FNetworkVersion::GetLocalNetworkVersionOverride.BindLambda([] { return HashCombine(FNetworkVersion::GetLocalNetworkVersion(false), GetDefault<UKraterTuning>()->Sum()); });
		FNetworkVersion::InvalidateNetworkChecksum();
	}
};

IMPLEMENT_PRIMARY_GAME_MODULE( FKraterModule, Krater, "Krater" );

DEFINE_LOG_CATEGORY(LogKrater)