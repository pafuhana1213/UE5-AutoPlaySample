// Copyright (c) 2026 pafuhana1213. MIT License.

using UnrealBuildTool;

public class AutoPlaySampleTarget : TargetRules
{
	public AutoPlaySampleTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Game;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("AutoPlaySample");
	}
}
