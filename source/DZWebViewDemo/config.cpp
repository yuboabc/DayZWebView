class CfgPatches
{
    class DZWebViewDemo
    {
        units[] = {};
        weapons[] = {};
        requiredVersion = 0.1;
        requiredAddons[] = {"DZWebView"};
    };
};

class CfgMods
{
    class DZWebViewDemo
    {
        dir = "DZWebViewDemo";
        name = "DZWebView Field Radio";
        type = "mod";
        inputs = "DZWebViewDemo/inputs.xml";
        dependencies[] = {"Game", "World", "Mission"};
        class defs
        {
            class missionScriptModule
            {
                value = "";
                files[] = {"DZWebViewDemo/Scripts/5_Mission"};
            };
        };
    };
};
