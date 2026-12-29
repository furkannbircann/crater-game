using UnrealBuildTool;

public class KraterOpening : ModuleRules
{
	public KraterOpening(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicIncludePaths.Add("KraterOpening");
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "SlateCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "PreLoadScreen", "Slate" });
	}
}
