#ifndef SERVER
class DCRDailyCheckInMenu extends UIScriptedMenu
{
    static const int MENU_ID = 82370143;
    protected ref DZWebView m_WebView;
    protected PlayerBase m_Player;
    protected ref DCRCheckInState m_State;
    protected int m_Tier = DCRCheckInAction.NORMAL;
    protected int m_Selected;
    protected int m_First;
    protected int m_Cells;
    protected bool m_PageReady;
    protected bool m_ReloadPage;
    protected bool m_Pending;
    protected int m_RequestStart;
    protected int m_ResetAt;
    protected int m_DisplayedSeconds = -1;

    override Widget Init()
    {
        layoutRoot = g_Game.GetWorkspace().CreateWidgets("DailyCheckIn/gui/layouts/webview.layout");
        m_WebView = new DZWebView(layoutRoot.FindAnyWidget("DCIHost"));
        m_Player = PlayerBase.Cast(g_Game.GetPlayer());
        ScriptCaller handler = ScriptCaller.Create(Handle);
        m_WebView.RegisterAction("closePanel", handler);
        m_WebView.RegisterAction("refreshCalendar", handler);
        m_WebView.RegisterAction("selectDay", handler);
        m_WebView.RegisterAction("goToday", handler);
        m_WebView.RegisterAction("changeTier", handler);
        m_WebView.RegisterAction("claimNormal", handler);
        m_WebView.RegisterAction("claimPremium", handler);

        m_WebView.GetOnURLLoaded().Insert(OnPageLoaded);
        Request(DCRCheckInAction.READ);
        return layoutRoot;
    }

    protected void Request(int action, bool reloadPage = false)
    {
        if (m_Pending || m_WebView.IsLoading() || !m_Player)
            return;

        int dateKey;
        if (action != DCRCheckInAction.READ)
        {
            if (!m_State || m_Selected != m_State.Today || m_State.Claimed(action, m_Selected))
                return;
            if (action == DCRCheckInAction.PREMIUM && !m_State.Eligible)
                return;

            dateKey = m_State.DateKey();
            m_Tier = action;
        }

        m_Pending = true;
        m_ReloadPage = reloadPage;
        m_RequestStart = g_Game.GetTime();
        string prompt = "正在同步签到记录…";
        if (action != DCRCheckInAction.READ)
            prompt = "正在领取奖励…";

        m_WebView.SetData("loading.message", prompt);
        if (m_PageReady)
        {
            m_WebView.SetDisabled("refresh", true);
            m_WebView.SetDisabled("claim-normal", true);
            m_WebView.SetDisabled("claim-premium", true);
            Notice(prompt);
        }
        else
        {
            // Keep the same panel on screen for both the RPC and the asset download.
            m_WebView.LoadFile("DailyCheckIn/gui/pages/loading/index.html");
        }
        m_Player.DCIRequest(action, dateKey);
    }

    void Handle(DZWebEvent e)
    {
        if (e.Action == "closePanel")
        {
            Close();
            return;
        }

        if (m_Pending || m_WebView.IsLoading() || e.Type != "click")
            return;
        if (e.Action == "refreshCalendar")
        {
            Request(DCRCheckInAction.READ, true);
            return;
        }
        if (!m_PageReady || !m_State)
            return;

        switch (e.Action)
        {
            case "changeTier":
                if (e.Argument == "normal")
                    ChangeTier(DCRCheckInAction.NORMAL);
                else if (e.Argument == "premium")
                    ChangeTier(DCRCheckInAction.PREMIUM);
                break;
            case "selectDay":
                SelectDay(e.Argument.ToInt() - m_First + 1);
                break;
            case "goToday":
                SelectDay(m_State.Today);
                break;
            case "claimNormal":
                if (e.Id == "claim-normal")
                    Request(DCRCheckInAction.NORMAL);
                break;
            case "claimPremium":
                if (e.Id == "claim-premium")
                    Request(DCRCheckInAction.PREMIUM);
                break;
        }
    }

    protected void ChangeTier(int tier)
    {
        if (m_Tier == tier)
            return;

        m_Tier = tier;
        RenderDays();
        ShowHint();
    }

    protected void SelectDay(int day)
    {
        if (day < 1 || day > m_State.DayCount())
            return;

        int previous = m_First + m_Selected - 1;
        int next = m_First + day - 1;
        m_WebView.SetClass("day-" + previous.ToString(), "selected", false);
        m_Selected = day;
        m_WebView.SetClass("day-" + next.ToString(), "selected", true);
        RenderSelection();
        ShowHint();

        float w, h;
        m_WebView.GetRoot().GetScreenSize(w, h);
        if (w <= 960)
            m_WebView.ScrollIntoView("details", "start");
    }

    protected void Notice(string message, bool success = false, bool warning = false)
    {
        m_WebView.SetData("notice.text", message);
        m_WebView.SetClass("feedback", "success", success);
        m_WebView.SetClass("feedback", "warning", warning);
    }

    protected void ShowHint()
    {
        if (m_Selected < m_State.Today)
            Notice("过往日期仅供查看，未领的奖励不能补签。");
        else if (m_Selected > m_State.Today)
            Notice("正在预览后续奖励，点击“回到今天”可领取今日补给。");
        else if (m_State.Claimed(DCRCheckInAction.NORMAL, m_Selected) && (!m_State.Eligible || m_State.Claimed(DCRCheckInAction.PREMIUM, m_Selected)))
            Notice("今天可领取的补给已领完，明天再来。", true);
        else if (m_State.Eligible)
            Notice("普通和高级奖励每天可各领一次，物品会放入物品栏。");
        else
            Notice("每天可领取一份普通补给。选择日期可查看两档奖励。");
    }

    protected void Unavailable(string message)
    {
        m_State = null;
        m_WebView.SetData("loading.message", message);
        if (m_PageReady)
        {
            m_WebView.SetDisabled("refresh", false);
            m_WebView.SetVisible("dashboard", false);
            m_WebView.SetVisible("waiting", true);
            return;
        }

        // A retry must work even when neither the website nor the game server replied.
        string html = "<main><h2>每日签到</h2><p>{{loading.message}}</p>";
        html += "<button id='refresh' data-action='refreshCalendar'>重新加载</button>";
        html += "<button data-action='closePanel'>关闭</button></main>";
        string css = "body{padding-top:30vh;color:#f1f3e9;font-size:17px;line-height:1.5}";
        css += "main{width:94%;max-width:520px;margin:0 auto;padding:30px;background:#162326;border-radius:12px}";
        css += "p{margin:14px 0 22px;color:#c8d4cf}button{height:40px;padding:0 18px;background:#294043;color:#f1f3e9;border-radius:6px}";
        css += "#refresh{background:#89e1be;color:#102b21;margin-right:12px}button:disabled{opacity:0.55}";
        m_WebView.LoadHTML(html, css);
    }

    protected void Receive(DCRCheckInState response)
    {
        if (!response.Today)
        {
            Unavailable(response.Message);
            return;
        }

        if (!m_State || m_State.DateKey() != response.DateKey())
            m_Selected = response.Today;

        m_State = response;
        m_First = DCRCheckInCalendar.FirstColumn(m_State.Year, m_State.Month);
        // Count from receipt so the texture download consumes part of the countdown.
        m_ResetAt = g_Game.GetTime() + response.SecondsToReset * 1000;
        m_DisplayedSeconds = -1;
        if (!m_PageReady || m_ReloadPage)
        {
            m_WebView.SetData("loading.message", "正在加载签到页面…");
            if (m_PageReady)
                Notice("正在更新签到页面…");
            else
            {
                int days = m_State.DayCount();
                int slots = CalendarRows(days) * 7;
                m_WebView.Repeat("loading-days", "loading-day", slots);
                for (int slot = 0; slot < slots; slot++)
                {
                    if (slot < m_First || slot >= m_First + days)
                        m_WebView.SetClass("placeholder-" + slot.ToString(), "blank", true);
                }
                m_WebView.Refresh();
            }
            if (!m_WebView.LoadURL(m_State.PageURL))
                OnPageLoaded(false, m_WebView.GetLastError());
            return;
        }

        // Claims and midnight updates only need a new server snapshot.
        RenderCalendar();
    }

    void OnPageLoaded(bool success, string reason)
    {
        if (!success)
        {
            Print("[DailyCheckIn] " + reason);
            if (m_PageReady)
                RenderCalendar("页面更新失败，已沿用上次界面。签到记录已同步。");
            else
                Unavailable("无法加载签到页面，请检查网络后重试。");
            return;
        }

        // Repeat owns the tile nodes. A new document needs a new grid even
        // when it has the same number of weeks as the previous document.
        m_PageReady = true;
        m_Cells = 0;
        RenderCalendar();
        m_WebView.Refresh();
    }

    protected int CalendarRows(int days)
    {
        return (m_First + days + 6) / 7;
    }

    protected void RenderCalendar(string warning = "")
    {
        m_WebView.SetDisabled("refresh", false);
        int days = m_State.DayCount();
        int rows = CalendarRows(days);
        int cells = rows * 7;
        if (cells != m_Cells)
        {
            if (!m_WebView.Repeat("days", "day-tile", cells))
            {
                Print("[DailyCheckIn] " + m_WebView.GetLastError());
                m_PageReady = false;
                Unavailable("日历模板加载失败，请重新加载。");
                return;
            }
            m_Cells = cells;
        }

        m_WebView.SetClass("days", "six-weeks", rows == 6);
        m_WebView.SetClass("days", "four-weeks", rows == 4);
        m_WebView.SetData("calendar.month", m_State.Year.ToString() + " 年 " + m_State.Month.ToString() + " 月");
        m_WebView.SetVisible("waiting", false);
        m_WebView.SetVisible("dashboard", true);
        RenderDays();
        RenderSelection();
        RenderProgress("normal", m_State.NormalDays.Count(), days);
        RenderProgress("premium", m_State.PremiumDays.Count(), days);

        string access = "高级签到未开通，普通奖励可正常领取。";
        if (m_State.Eligible)
        {
            access = "高级签到已开通，两档奖励均可领取。";
            if (m_State.PremiumUntil > 0)
            {
                int expiryYear = m_State.PremiumUntil / 10000;
                int expiryMonth = m_State.PremiumUntil / 100 % 100;
                int expiryDay = m_State.PremiumUntil % 100;
                access = "高级签到有效至 " + expiryYear.ToString() + " 年 " + expiryMonth.ToString() + " 月 " + expiryDay.ToString() + " 日";
            }
        }
        else if (m_State.PremiumUntil > 0)
            access = "高级资格已到期，普通签到仍可使用。";
        m_WebView.SetData("premium.access", access);

        if (warning != "")
            Notice(warning, false, true);
        else if (m_State.Message != "")
            Notice(m_State.Message, m_State.Granted > 0, m_State.Granted == 0);
        else
            ShowHint();
    }

    protected void RenderProgress(string prefix, int count, int days)
    {
        m_WebView.SetData(prefix + ".progress", count.ToString() + " / " + days.ToString());
        int percent = Math.Round(100.0 * count / days);
        m_WebView.SetStyleProperty(prefix + "-fill", "width", percent.ToString() + "%");
    }

    protected void RenderDays()
    {
        bool premium = m_Tier == DCRCheckInAction.PREMIUM;
        m_WebView.SetClass("tab-normal", "selected", !premium);
        m_WebView.SetClass("tab-premium", "selected", premium);
        m_WebView.SetClass("days", "premium-view", premium);

        int days = m_State.DayCount();
        for (int slot = 0; slot < m_Cells; slot++)
        {
            int day = slot - m_First + 1;
            string index = slot.ToString();
            string id = "day-" + index;
            bool blank = day < 1 || day > days;
            m_WebView.SetDisabled(id, blank);
            if (blank)
            {
                // An invisible grid item preserves the weekday of subsequent dates.
                m_WebView.SetAttribute(id, "class", "day blank");
                continue;
            }

            string prefix = "cell." + index;
            string classes = "day";
            string badge = "";
            if (m_State.Claimed(m_Tier, day))
            {
                badge = "已签";
                classes += " claimed";
            }
            else if (day < m_State.Today)
            {
                badge = "未签";
                classes += " missed";
            }
            else if (day == m_State.Today)
                badge = "今天";

            if (day == m_State.Today)
                classes += " today";
            if (day == m_Selected)
                classes += " selected";

            m_WebView.SetAttribute(id, "class", classes);
            m_WebView.SetData(prefix + ".date", day.ToString());
            m_WebView.SetData(prefix + ".state", badge);
            m_WebView.SetData(prefix + ".reward", m_State.RewardName(m_Tier, day));
            m_WebView.SetAttribute("pic-" + index, "src", m_State.RewardIcon(m_Tier, day));
        }
    }

    protected void RenderSelection()
    {
        string tag = "今天";
        if (m_Selected < m_State.Today)
            tag = "往日记录";
        else if (m_Selected > m_State.Today)
            tag = "奖励预览";
        m_WebView.SetData("selection.date", m_State.Month.ToString() + " 月 " + m_Selected.ToString() + " 日");
        m_WebView.SetData("selection.tag", tag);
        m_WebView.SetClass("date-tag", "current", m_Selected == m_State.Today);
        RenderTier(DCRCheckInAction.NORMAL, "normal", "领取普通奖励");
        RenderTier(DCRCheckInAction.PREMIUM, "premium", "领取高级奖励");
    }

    protected void RenderTier(int tier, string prefix, string label)
    {
        bool enabled = false;
        if (m_State.Claimed(tier, m_Selected))
            label = "已领取";
        else if (m_Selected < m_State.Today)
            label = "已过期";
        else if (m_Selected > m_State.Today)
            label = "尚未到领取日";
        else if (tier == DCRCheckInAction.PREMIUM && !m_State.Eligible)
            label = "高级资格未开通";
        else
            enabled = true;

        m_WebView.SetData(prefix + ".reward", m_State.RewardName(tier, m_Selected));
        m_WebView.SetAttribute(prefix + "-art", "src", m_State.RewardIcon(tier, m_Selected));
        m_WebView.SetData(prefix + ".button", label);
        m_WebView.SetDisabled("claim-" + prefix, !enabled);
    }

    override void Update(float timeslice)
    {
        super.Update(timeslice);
        if (!m_Player || !m_Player.IsAlive() || m_Player.IsUnconscious() || m_Player.IsRestrained() || g_Game.GetInput().LocalPress("UAUIBack", false))
        {
            Close();
            return;
        }

        int now = g_Game.GetTime();
        if (m_Pending)
        {
            DCRCheckInState reply = m_Player.DCIResponse();
            if (!reply && now - m_RequestStart < 10000)
                return;
            m_Pending = false;
            if (reply)
                Receive(reply);
            else
                Unavailable("服务器暂未响应。请点击刷新核对领取记录。");
        }

        if (!m_State || m_WebView.IsLoading())
            return;

        int seconds = (m_ResetAt - now + 999) / 1000;
        if (seconds <= 0)
        {
            Request(DCRCheckInAction.READ);
            return;
        }
        if (seconds == m_DisplayedSeconds)
            return;

        m_DisplayedSeconds = seconds;
        string timeText = DCRCheckInCalendar.TwoDigits(seconds / 3600);
        timeText += ":" + DCRCheckInCalendar.TwoDigits(seconds / 60 % 60);
        timeText += ":" + DCRCheckInCalendar.TwoDigits(seconds % 60);
        m_WebView.SetData("reset.time", timeText);
    }

    override void OnShow()
    {
        super.OnShow();
        g_Game.GetMission().AddActiveInputExcludes({"menu"});
        g_Game.GetMission().GetHud().ShowHudUI(false);
        g_Game.GetMission().GetHud().ShowQuickbarUI(false);
        m_WebView.Refresh();
    }

    override void OnHide()
    {
        if (m_WebView)
            m_WebView.CancelLoad();

        Mission mission = g_Game.GetMission();
        if (mission)
        {
            mission.RemoveActiveInputExcludes({"menu"}, true);
            mission.GetHud().ShowHudUI(true);
            mission.GetHud().ShowQuickbarUI(true);
        }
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
        if (m_WebView)
            m_WebView.GetOnURLLoaded().Remove(OnPageLoaded);
        m_WebView = null;
        m_State = null;
        super.Cleanup();
    }
}
#endif
