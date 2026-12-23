modded class MissionGameplay
{
    override UIScriptedMenu CreateScriptedMenu(int id)
    {
        if (id != FieldPanelDutyMenu.MENU_ID)
            return super.CreateScriptedMenu(id);

        FieldPanelDutyMenu menu = new FieldPanelDutyMenu;
        menu.SetID(id);
        return menu;
    }

    // 从现有客户端入口调用一次，例如由当前 Mod 的按键处理器触发。
    void OpenFieldPanel()
    {
        if (!g_Game.IsHeadlessOrDedicatedServer() && !IsPaused() && !GetUIManager().GetMenu() && !GetUIManager().IsDialogVisible())
            GetUIManager().EnterScriptedMenu(FieldPanelDutyMenu.MENU_ID, null);
    }
}
