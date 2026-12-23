class CfgPatches
{
    class DZWebView
    {
        units[] = {};
        weapons[] = {};
        requiredVersion = 0.1;
        requiredAddons[] = {"DZ_Data", "DZ_Scripts"};
    };
};

class CfgMods
{
    class DZWebView
    {
        dir = "DZWebView";
        name = "DZWebView";
        type = "mod";
        dependencies[] = {"Game"};
        class defs
        {
            class gameScriptModule
            {
                value = "";
                files[] = {"DZWebView/Scripts/3_Game"};
            };
        };
    };
};
