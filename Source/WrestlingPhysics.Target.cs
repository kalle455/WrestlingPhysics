using UnrealBuildTool;
public class WrestlingPhysicsTarget : TargetRules
{
    public WrestlingPhysicsTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("WrestlingPhysics");
    }
}
