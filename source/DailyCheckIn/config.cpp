class CfgPatches
{
    class DailyCheckIn
    {
        units[] = {};
        weapons[] = {};
        requiredVersion = 0.1;
        requiredAddons[] = {"DZ_Data", "DZ_Scripts", "DZWebView"};
    };
};

class CfgMods
{
    class DailyCheckIn
    {
        dir = "DailyCheckIn";
        name = "每日签到";
        type = "mod";
        inputs = "DailyCheckIn/inputs.xml";
        dependencies[] = {"Game", "World", "Mission"};

        class defs
        {
            class gameScriptModule
            {
                value = "";
                files[] = {"DailyCheckIn/Scripts/3_Game"};
            };
            class worldScriptModule
            {
                value = "";
                files[] = {"DailyCheckIn/Scripts/4_World"};
            };
            class missionScriptModule
            {
                value = "";
                files[] = {"DailyCheckIn/Scripts/5_Mission"};
            };
        };
    };
};
