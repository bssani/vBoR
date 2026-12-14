// Copyright Epic Games, Inc. All Rights Reserved.

using UnrealBuildTool;

public class vBoR : ModuleRules
{
	public vBoR(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
	
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "EnhancedInput", "OculusInteraction", "OculusInteractionPrebuilts" });

		PrivateDependencyModuleNames.AddRange(new string[] { "OculusXRInput", "HeadMountedDisplay", "XRBase", "Json", "UMG", "Slate", "SlateCore", "GameplayTags", "RenderCore", "PhysicsCore", "MRUtilityKit", "BhapticsPlugin" });
		// Anchor headers included by the public MRUK subsystem header
		PrivateDependencyModuleNames.Add("OculusXRAnchors");
		if (Target.Platform == UnrealTargetPlatform.Win64)
		{
			PrivateDependencyModuleNames.AddRange(new string[] { "OpenCVHelper", "OpenCV", "RHI" });
		}

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });
		
		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
