/*
* MassAPI
* Created: 2025
* Author: Leroy Works, All Rights Reserved.
*/
using UnrealBuildTool;

public class MassAPI : ModuleRules
{
    public MassAPI(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = ModuleRules.PCHUsageMode.UseExplicitOrSharedPCHs;
        bUseUnity = false;

        PublicIncludePaths.AddRange(
            new string[] {
                ModuleDirectory
            }
        );

        PrivateIncludePaths.AddRange(
            new string[] {

            }
            );

        PublicDependencyModuleNames.AddRange(
            new string[] {
                "Core",
                "CoreUObject",
                "Engine",
                "InputCore",
                "MassEntity",
                "MassCommon",
                "MassSpawner",
                "DeveloperSettings"
                // "BlueprintGraph" was moved below
            }
        );

        // FInstancedStruct lives in the Experimental StructUtils plugin module on
        // 5.4/5.5 — there it is only an INDIRECT dependency through MassEntity, and
        // UBT does not link indirect deps (unresolved __imp_ copy-ctor). From 5.6
        // the type moved into CoreUObject (a direct dep), so the module is not
        // needed.
        if (Target.Version.MajorVersion == 5 && Target.Version.MinorVersion <= 5)
        {
            PublicDependencyModuleNames.Add("StructUtils");
        }

        if (Target.Version.MajorVersion >= 5 && Target.Version.MinorVersion >= 8)
        {
            PublicDependencyModuleNames.Add("MassCore");
        }

        if (Target.bBuildEditor == true)
        {
            PublicDependencyModuleNames.AddRange(
                new string[]
                {
                    "BlueprintGraph"
                }
            );

            PrivateDependencyModuleNames.AddRange(
                new string[]
                {
                    "Slate",
                    "SlateCore",
                    "PropertyEditor",
                    "AppFramework",
                    "UnrealEd",
                    "EditorStyle"
                }
            );
        }

        PrivateDependencyModuleNames.AddRange(
            new string[] {

            }
        );
    }
}
