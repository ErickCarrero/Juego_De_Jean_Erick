// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

using UnrealBuildTool;

public class JeanErick : ModuleRules
{
	public JeanErick(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

		PublicDependencyModuleNames.AddRange(new string[] {
			"Core",
			"CoreUObject",
			"Engine", "EngineSettings", "Sockets", "ApplicationCore",
			"InputCore",
			"EnhancedInput",
			"AIModule",
			"StateTreeModule",
			"GameplayStateTreeModule",
			"UMG",
			"Slate",
			"SlateCore",
			"MotionWarping",
			"AnimGraphRuntime",
			"PoseSearch", "BlendStack",
			"GameplayAbilities",
			"GameplayTags",
			"GameplayTasks",
			"Niagara"
		});

		// Panel F7 (vuelo, enemigos, dificultad). Activo también en la versión de doble clic mientras el juego
		// está en desarrollo. Poner 0 antes de publicar.
		PublicDefinitions.Add("JE_PANEL_PRUEBAS=1");

		PrivateDependencyModuleNames.AddRange(new string[] { "OnlineSubsystem", "RenderCore", "RHI" });

		PublicIncludePaths.AddRange(new string[] {
			"JeanErick",
			"JeanErick/Sistema",
			"JeanErick/Variant_Platforming",
			"JeanErick/Variant_Platforming/Animation",
			"JeanErick/Variant_Combat",
			"JeanErick/Variant_Combat/AI",
			"JeanErick/Variant_Combat/Animation",
			"JeanErick/Variant_Combat/Gameplay",
			"JeanErick/Variant_Combat/Interfaces",
			"JeanErick/Variant_Combat/UI",
			"JeanErick/Variant_SideScrolling",
			"JeanErick/Variant_SideScrolling/AI",
			"JeanErick/Variant_SideScrolling/Gameplay",
			"JeanErick/Variant_SideScrolling/Interfaces",
			"JeanErick/Variant_SideScrolling/UI"
		});

		// Uncomment if you are using Slate UI
		// PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore" });

		// Uncomment if you are using online features
		// PrivateDependencyModuleNames.Add("OnlineSubsystem");

		// To include OnlineSubsystemSteam, add it to the plugins section in your uproject file with the Enabled attribute set to true
	}
}
