// Copyright (c) 2026 pafuhana1213. MIT License.

using UnrealBuildTool;

public class AutoPlayBot : ModuleRules
{
	public AutoPlayBot(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PrivateDependencyModuleNames.AddRange(
			new string[]
			{
				"AutoPlaySample",
				"Core",
				"CoreUObject",
				"Engine",
				"InputCore",
				"SlateAutoPlay",
			}
		);
	}
}
