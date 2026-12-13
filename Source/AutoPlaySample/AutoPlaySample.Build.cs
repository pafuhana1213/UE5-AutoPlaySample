// Copyright (c) 2026 pafuhana1213. MIT License.

using UnrealBuildTool;

public class AutoPlaySample : ModuleRules
{
	public AutoPlaySample(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		// AutoPlayBot から、ゲームのクラスを参照できるようにする。
		PublicIncludePaths.Add(ModuleDirectory);

		PublicDependencyModuleNames.AddRange(
			new string[]
			{
				"Core",
				"CoreUObject",
				"Engine",
				"EnhancedInput",
				"InputCore",
			}
		);
	}
}
