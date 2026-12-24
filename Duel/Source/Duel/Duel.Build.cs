using UnrealBuildTool;
public class Duel : ModuleRules {
  public Duel(ReadOnlyTargetRules Target) : base(Target) {
    PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs; bUseUnity = false;
    CppCompileWarningSettings.ShadowVariableWarningLevel = WarningLevel.Off;
    PublicDependencyModuleNames.AddRange(new string[] { "Core","CoreUObject","Engine","InputCore","RenderCore","RHI","Slate","SlateCore","AudioMixer","Json","ApplicationCore" });
  }
}
