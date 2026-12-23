#ifndef SERVER
modded class MissionGameplay
{
    override UIScriptedMenu CreateScriptedMenu(int id)
    {
        if (id != DCRDailyCheckInMenu.MENU_ID)
            return super.CreateScriptedMenu(id);

        DCRDailyCheckInMenu daily = new DCRDailyCheckInMenu;
        daily.SetID(id);
        return daily;
    }

    void OpenDailyCheckIn()
    {
        if (IsPaused() || GetUIManager().GetMenu() || GetUIManager().IsDialogVisible())
            return;

        PlayerBase player = PlayerBase.Cast(g_Game.GetPlayer());
        if (!player || !player.IsAlive() || player.IsUnconscious() || player.IsRestrained())
            return;

        GetUIManager().EnterScriptedMenu(DCRDailyCheckInMenu.MENU_ID, null);
    }

    override void OnUpdate(float timeslice)
    {
        super.OnUpdate(timeslice);
        if (g_Game.IsHeadlessOrDedicatedServer() || !g_Game.GetInput().HasGameFocus())
            return;

        UAInput key = GetUApi().GetInputByName("UADCRDailyCheckIn");
        if (key && key.LocalPress())
            OpenDailyCheckIn();
    }
}
#endif
