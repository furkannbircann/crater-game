// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class Krater : ModuleRules
{
	public Krater(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"SlateCore",
			"DeveloperSettings",
			"ApplicationCore",
			"ProceduralMeshComponent",
			"CableComponent",
			"MeshDescription",
			"StaticMeshDescription"
		});

		PrivateDependencyModuleNames.AddRange(new string[] { "CoreOnline", "KraterOpening", "AssetRegistry", "OnlineSubsystem", "OnlineSubsystemUtils", "RenderCore", "RHI" });
		if (Target.bBuildEditor)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "CQTest", "NetCore", "UnrealEd" }); // tests with a host and friends in one editor
			SetupIrisSupport(Target); // which that tool's headers ask for
		}

		PublicIncludePaths.AddRange(new string[] {
			"Krater",
			"Krater/Gameplay",
			"Krater/UI",
			"Krater/Variant_Horror",
			"Krater/Variant_Horror/UI",
			"Krater/Variant_Shooter",
			"Krater/Variant_Shooter/AI",
			"Krater/Variant_Shooter/UI",
			"Krater/Variant_Shooter/Weapons"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
	}
}
