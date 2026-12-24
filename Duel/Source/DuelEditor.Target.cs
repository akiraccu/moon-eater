using UnrealBuildTool;
public class DuelEditorTarget : TargetRules {
  public DuelEditorTarget(TargetInfo Target) : base(Target) {
    Type = TargetType.Editor; DefaultBuildSettings = BuildSettingsVersion.Latest;
    IncludeOrderVersion = EngineIncludeOrderVersion.Latest; ExtraModuleNames.Add("Duel");
  }
}
