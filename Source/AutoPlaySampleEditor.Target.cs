// Copyright (c) 2026 pafuhana1213. MIT License.

using UnrealBuildTool;

public class AutoPlaySampleEditorTarget : TargetRules
{
	public AutoPlaySampleEditorTarget(TargetInfo Target) : base(Target)
	{
		Type = TargetType.Editor;
		DefaultBuildSettings = BuildSettingsVersion.V7;
		IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
		ExtraModuleNames.Add("AutoPlaySample");
	}
}
