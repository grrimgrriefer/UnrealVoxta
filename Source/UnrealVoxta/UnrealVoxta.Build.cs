// Copyright(c) 2026 grrimgrriefer & DZnnah, see LICENSE for details.

using UnrealBuildTool;

public class UnrealVoxta : ModuleRules
{
	public UnrealVoxta(ReadOnlyTargetRules target) : base(target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(["Core", "CoreUObject", "DeveloperSettings", "StateTreeModule", "GameplayTags"]);

		PrivateDependencyModuleNames.AddRange(["Engine", "Json", "JsonUtilities", "HTTP", "SignalR"]);
	}
}
