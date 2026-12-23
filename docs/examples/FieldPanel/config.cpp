class CfgPatches
{
    class FieldPanel
    {
        units[] = {};
        weapons[] = {};
        requiredVersion = 0.1;
        requiredAddons[] = {"DZWebView"};
    };
};

class CfgMods
{
    class FieldPanel
    {
        dir = "FieldPanel";
        name = "Field Panel";
        type = "mod";
        dependencies[] = {"Game", "World", "Mission"};
        class defs
        {
            class missionScriptModule
            {
                value = "";
                files[] = {"FieldPanel/Scripts/5_Mission"};
            };
        };
    };
};
