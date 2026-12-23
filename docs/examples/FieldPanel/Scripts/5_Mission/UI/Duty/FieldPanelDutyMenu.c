class FieldPanelDutyMenu extends UIScriptedMenu
{
    static const int MENU_ID = 82370142;
    protected ref DZWebView m_WebView;

    override Widget Init()
    {
        layoutRoot = g_Game.GetWorkspace().CreateWidgets("FieldPanel/gui/layouts/webview.layout");
        m_WebView = new DZWebView(layoutRoot.FindAnyWidget("FieldHost"));
        ScriptCaller handler = ScriptCaller.Create(Handle);
        m_WebView.RegisterAction("closePanel", handler);
        m_WebView.RegisterAction("editDuty", handler);
        m_WebView.RegisterAction("submitDuty", handler);
        m_WebView.RegisterAction("resetDuty", handler);
        m_WebView.SetData("shift.0.name", "清晨  06:00–10:00");
        m_WebView.SetData("shift.1.name", "午后  14:00–18:00");
        m_WebView.SetData("shift.2.name", "夜间  22:00–02:00");
        m_WebView.SetData("duty.status", "填写呼号，至少选择一个班次。");

        if (!m_WebView.LoadFile("FieldPanel/gui/pages/duty/index.html") || !m_WebView.Repeat("shifts", "shift-row", 3))
        {
            string reason = m_WebView.GetLastError();
            Print("[FieldPanel] " + reason);
            m_WebView.SetData("page.error", reason);
            m_WebView.LoadHTML("<p>{{page.error}}</p><button type='button' data-action='closePanel'>关闭</button>");
        }
        return layoutRoot;
    }

    void Handle(DZWebEvent e)
    {
        if (e.Action == "closePanel")
        {
            Close();
            return;
        }

        if (e.Action == "resetDuty")
        {
            m_WebView.ResetForm("schedule");
            m_WebView.SetData("duty.status", "已重置，请重新填写。");
            m_WebView.Focus("alias");
            return;
        }

        array<string> shifts = m_WebView.GetFormValues("schedule", "shift");
        string count = shifts.Count().ToString();
        if (e.Action == "editDuty")
        {
            m_WebView.SetData("duty.status", "已选择 " + count + " 个班次。");
            return;
        }

        if (e.Action != "submitDuty")
            return;

        string callSign = m_WebView.GetValue("alias").Trim();
        if (callSign == "")
        {
            m_WebView.SetData("duty.status", "请填写呼号。");
            m_WebView.Focus("alias");
            return;
        }
        if (shifts.Count() == 0)
        {
            m_WebView.SetData("duty.status", "请至少选择一个班次。");
            m_WebView.Focus("shift-0");
            return;
        }

        // 仅展示确认信息。实际登记由业务层另行处理。
        m_WebView.SetData("duty.status", callSign + " 已确认 " + count + " 个班次。");
    }

    override void OnShow()
    {
        super.OnShow();
        g_Game.GetMission().AddActiveInputExcludes({"menu"});
        m_WebView.Refresh();
    }

    override void OnHide()
    {
        Mission mission = g_Game.GetMission();
        if (mission)
            mission.RemoveActiveInputExcludes({"menu"}, true);
        super.OnHide();
    }

    override bool OnKeyDown(Widget w, int x, int y, int key)
    {
        if (key == KeyCode.KC_ESCAPE)
        {
            Close();
            return true;
        }
        return super.OnKeyDown(w, x, y, key);
    }

    override void Cleanup()
    {
        m_WebView = null;
        super.Cleanup();
    }
}
