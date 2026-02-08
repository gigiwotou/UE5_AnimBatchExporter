using UnrealBuildTool;
using UnrealBuildTool.Rules;

public class AnimBatchExporter : ModuleRules
{
    public AnimBatchExporter(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;

        PublicDependencyModuleNames.AddRange(
            new string[]
            {
                "Core", "CoreUObject", "Engine", "InputCore"
            });

        PrivateDependencyModuleNames.AddRange(
            new string[] {           
            "UnrealEd",
            "AssetTools",
            "AnimationDataController",
             "AnimationModifiers",
            "EditorStyle",
            "LevelEditor",
            "Slate",
            "SlateCore",
            "EditorFramework",
        });

        PrivateIncludePaths.Add("AnimBatchExporter/Private");
    }
}
