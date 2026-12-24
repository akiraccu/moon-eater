using UnrealBuildTool;
public class DuelTarget : TargetRules {
  public DuelTarget(TargetInfo Target) : base(Target) {
    Type = TargetType.Game; DefaultBuildSettings = BuildSettingsVersion.Latest;
    IncludeOrderVersion = EngineIncludeOrderVersion.Latest; ExtraModuleNames.Add("Duel");
  }
}
