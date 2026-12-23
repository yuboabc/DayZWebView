// The four local pages are self-contained. The optional expedition page has its own view.
class DZWRadioChannel
{
    string Name;
    string Frequency;
    string Location;
    string TimeLabel;
    string Message;
    int Strength;
    bool Favorite;

    void DZWRadioChannel(string title, string mhz, string place, string stamp, int signal, string message)
    {
        Name = title;
        Frequency = mhz;
        Location = place;
        TimeLabel = stamp;
        Strength = signal;
        Message = message;
    }
}

class DZWRadioMenu extends UIScriptedMenu
{
    static const int MENU_ID = 82370141;
    protected ref DZWebView m_View;
    protected ref DZWebView m_Expedition;
    protected ref array<ref DZWRadioChannel> m_Channels = new array<ref DZWRadioChannel>;
    protected ref array<int> m_Matches = new array<int>;
    protected int m_Current;
    protected bool m_SavedOnly;
    protected string m_Search;
    protected ref array<bool> m_Packed = {true, true, false, false, true, false, false, false};
    protected bool m_Overnight;
    protected int m_Stop;
    protected bool m_Paused;
    protected string m_Frame;

    override Widget Init()
    {
        layoutRoot = g_Game.GetWorkspace().CreateWidgets("DZWebViewDemo/gui/radio.layout");
        m_View = new DZWebView(layoutRoot.FindAnyWidget("RadioHost"));
        m_Channels.Insert(new DZWRadioChannel("北岸气象站", "87.8", "北岸灯塔", "06:20", 84, "海雾正沿着河口向内陆移动，预计八点前散去。旧码头的风向标已经修好，今天走海岸线的人记得带一件防雨外套。"));
        m_Channels.Insert(new DZWRadioChannel("山谷补给点", "91.2", "西侧林场", "07:45", 62, "沿蓝色步道向西，在第二座木桥前右转。补给箱里还剩一些绷带和两只水壶，请把空罐留在棚子后面的筐里。"));
        m_Channels.Insert(new DZWRadioChannel("巡线员", "93.6", "旧火车站", "08:10", 71, "南面的铁轨被倒树挡住了。我们沿线做了白色标记，行人可以从碎石坡绕到站台另一侧。"));
        m_Channels.Insert(new DZWRadioChannel("林间诊所", "96.4", "白桦林", "09:30", 93, "诊所今天开放到日落。路口那辆蓝色货车后面有一口井，过来换药之前可以先把水壶装满。"));
        m_Channels.Insert(new DZWRadioChannel("河口渡船", "99.0", "东岸渡口", "11:05", 46, "昨晚水位涨了两米，上午的班次暂停。我们会在下午两点再次测量河道深度，届时请留意本频道。"));
        m_Channels.Insert(new DZWRadioChannel("回声中继站", "102.5", "北山塔台", "12:40", 57, "更换电池以后，北面的两座山谷都能听见这里的信号了。下一次联络安排在傍晚六点整。"));
        m_Channels.Insert(new DZWRadioChannel("夜班守望", "106.3", "南侧防波堤", "19:15", 78, "入夜后能见度很低，堤坝尽头的两盏灯会一直亮着。看见左侧灯光时向西走，就能到达避风的小屋。"));
        m_Channels[1].Favorite = true;
        m_Channels[3].Favorite = true;
        m_View.SetData("total", m_Channels.Count().ToString());
        foreach (int i, DZWRadioChannel channel : m_Channels)
        {
            string prefix = "station." + i.ToString();
            m_View.SetData(prefix + ".name", channel.Name);
            m_View.SetData(prefix + ".freq", channel.Frequency);
        }

        ScriptCaller handler = ScriptCaller.Create(Handle);
        m_View.RegisterAction("close", handler);
        m_View.RegisterAction("tune", handler);
        m_View.RegisterAction("filter", handler);
        m_View.RegisterAction("search", handler);
        m_View.RegisterAction("clear", handler);
        m_View.RegisterAction("favorite", handler);
        m_View.RegisterAction("next", handler);
        m_View.RegisterAction("guide", handler);
        m_View.RegisterAction("radio", handler);
        m_View.RegisterAction("trip", handler);
        m_View.RegisterAction("pack", handler);
        m_View.RegisterAction("reset", handler);
        m_View.RegisterAction("route", handler);
        m_View.RegisterAction("motion", handler);
        m_View.RegisterAction("expedition", handler);
        m_View.RegisterAction("frame", handler);
        m_View.RegisterAction("pause", handler);
        m_View.RegisterAction("restart", handler);
        m_View.RegisterAction("stop", handler);
        m_View.RegisterAction("leg", handler);

        OpenRadio();
        return layoutRoot;
    }

    DZWebView GetWebView()
    {
        if (m_Expedition)
            return m_Expedition;

        return m_View;
    }

    // Use a separate instance so downloaded markup cannot call local radio actions.
    protected void OpenExpedition()
    {
        if (!m_Expedition)
        {
            m_View.Show(false);
            m_Expedition = new DZWebView(layoutRoot.FindAnyWidget("RadioHost"));
            m_Expedition.SetData("host.name", "切尔纳鲁斯");
            ScriptCaller callback = ScriptCaller.Create(ExpeditionAction);
            m_Expedition.RegisterAction("acceptRoute", callback);
            m_Expedition.RegisterAction("backRadio", callback);
            m_Expedition.RegisterAction("reloadPage", callback);
            m_Expedition.GetOnURLLoaded().Insert(ExpeditionLoaded);
        }

        if (!m_Expedition.IsLoading() && !m_Expedition.LoadURL("http://127.0.0.1:18647/gui/pages/expedition/index.html"))
            ExpeditionLoaded(false, m_Expedition.GetLastError());
    }

    protected void ExpeditionLoaded(bool success, string reason)
    {
        if (success)
            return;

        Print("[DZWebViewDemo] " + reason);
        if (m_Expedition.GetWidgetById("plan"))
            m_Expedition.SetData("ui.message", "更新失败，已保留当前路线，请检查本地服务。");
        else
        {
            BackToRadio();
            m_View.SetData("hint", "远程路书未连接，请启动 tools/remote/serve.py");
        }
    }

    protected void BackToRadio()
    {
        m_Expedition = null;
        m_View.Show();
    }

    protected void ExpeditionAction(DZWebEvent e)
    {
        if (e.Action == "backRadio")
            g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(BackToRadio);
        else if (e.Action == "reloadPage")
            g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(OpenExpedition);
        else if (e.Action == "acceptRoute")
            Print("[DZWebViewDemo] Selected route: " + m_Expedition.GetText("route"));
    }

    protected void OpenRadio()
    {
        if (!m_View.LoadFile("DZWebViewDemo/gui/radio.html") || !m_View.Repeat("stations", "station-row", m_Channels.Count()))
        {
            PageError();
            return;
        }

        m_View.SetValue("query", m_Search);
        Tune(m_Current);
        Filter();
        m_View.ScrollIntoView("station" + m_Current.ToString());
    }

    protected void PageError()
    {
        string reason = m_View.GetLastError();
        Print("[DZWebViewDemo] " + reason);
        m_View.SetData("reason", reason);
        m_View.LoadHTML("<div style='padding:32px;background:#142126'><h2>页面加载失败</h2><p style='margin:18px 0'>{{reason}}</p><button data-action='close'>关闭</button></div>");
    }

    protected void OpenGuide()
    {
        if (m_View.GetWidgetById("query"))
            m_Search = m_View.GetValue("query");

        if (!m_View.LoadFile("DZWebViewDemo/gui/checklist.html"))
        {
            PageError();
            return;
        }

        ShowPlan();
    }

    protected void OpenRoute()
    {
        if (m_View.GetWidgetById("query"))
            m_Search = m_View.GetValue("query");

        if (!m_View.LoadFile("DZWebViewDemo/gui/route.html"))
        {
            PageError();
            return;
        }

        SelectStop(m_Stop);
    }

    protected void OpenMotion()
    {
        m_Search = m_View.GetValue("query");
        m_Paused = false;
        m_Frame = "";
        if (!m_View.LoadFile("DZWebViewDemo/gui/motion.html"))
            PageError();
    }

    // Negative CSS delays seek all five animations together. Clearing the
    // names for a single synchronous refresh resets their local clocks.
    protected void SeekMotion(string frame)
    {
        m_View.SetClass("lab", "reset", true);
        m_View.Refresh();
        m_View.SetClass("lab", "reset", false);
        m_View.SetClass("lab", "mid", frame == "50");
        m_View.SetClass("lab", "end", frame == "100");
        if (m_Frame != "")
            m_View.SetClass("frame" + m_Frame, "selected", false);

        m_Frame = frame;
        m_Paused = frame != "";
        m_View.SetClass("lab", "paused", m_Paused);
        if (m_Paused)
        {
            m_View.SetClass("frame" + frame, "selected", true);
            m_View.SetText("pause", "继续");
        }
        else
            m_View.SetText("pause", "暂停");
    }

    protected void ToggleMotion()
    {
        if (m_Frame == "100")
        {
            SeekMotion("");
            return;
        }

        if (m_Frame != "")
        {
            m_View.SetClass("frame" + m_Frame, "selected", false);
            m_Frame = "";
        }

        m_Paused = !m_Paused;
        m_View.SetClass("lab", "paused", m_Paused);
        if (m_Paused)
            m_View.SetText("pause", "继续");
        else
            m_View.SetText("pause", "暂停");
    }

    protected void SelectStop(int index)
    {
        m_Stop = index;
        for (int i = 0; i < 3; i++)
        {
            string key = i.ToString();
            bool selected = i == index;
            m_View.SetClass("stop" + key, "current", selected);
            m_View.SetClass("point" + key, "current", selected);
            string pressed = "false";
            if (selected)
                pressed = "true";

            m_View.SetAttribute("point" + key, "aria-pressed", pressed);
            m_View.SetOpen("leg" + key, selected);
        }
    }

    protected void ShowPlan()
    {
        m_View.SetChecked("day", !m_Overnight);
        m_View.SetChecked("night", m_Overnight);
        foreach (int i, bool packed : m_Packed)
            m_View.SetChecked("kit" + i.ToString(), packed);

        if (m_Overnight)
        {
            m_View.SetText("duration", "预计 1 晚");
            m_View.SetText("meals", "3 餐");
            m_View.SetText("shelter", "防潮睡袋");
        }
        else
        {
            m_View.SetText("duration", "预计 2 小时");
            m_View.SetText("meals", "1 餐");
            m_View.SetText("shelter", "保温毯");
        }

        ShowCounts();
    }

    protected void ShowCounts()
    {
        int food = m_View.QueryIDs("input[name=food]:checked").Count();
        int gear = m_View.QueryIDs("input[name=gear]:checked").Count();
        int count = food + gear;
        float percent = 100.0 * count / m_Packed.Count();
        m_View.SetText("foodCount", food.ToString() + " / 4");
        m_View.SetText("gearCount", gear.ToString() + " / 4");
        m_View.SetText("packed", "已备齐 " + count.ToString() + " / " + m_Packed.Count().ToString());
        m_View.SetStyleProperty("completion", "width", percent.ToString() + "%");
    }

    protected void Tune(int index)
    {
        m_View.SetClass("station" + m_Current.ToString(), "selected", false);
        m_Current = index;
        DZWRadioChannel channel = m_Channels[index];
        int number = index + 1;
        m_View.SetClass("station" + index.ToString(), "selected", true);
        m_View.SetData("number", "0" + number.ToString());
        m_View.SetData("frequency", channel.Frequency);
        m_View.SetData("strength", channel.Strength.ToString());
        m_View.SetData("name", channel.Name);
        m_View.SetData("time", channel.TimeLabel);
        m_View.SetData("location", channel.Location);
        m_View.SetData("message", channel.Message);
        m_View.SetStyleProperty("signal", "width", channel.Strength.ToString() + "%");
        m_View.SetStyleProperty("needle", "left", "calc(" + channel.Strength.ToString() + "% - 1px)");
        m_View.SetClass("favorite", "saved", channel.Favorite);
        if (channel.Favorite)
            m_View.SetData("favorite", "取消收藏");
        else
            m_View.SetData("favorite", "收藏频道");

        UpdateNext();
    }

    protected void UpdateNext()
    {
        bool available = m_Matches.Count() > 1 || (m_Matches.Count() == 1 && m_Matches[0] != m_Current);
        m_View.SetDisabled("next", !available);
    }

    protected void Filter()
    {
        string query = m_View.GetValue("query").Trim();
        int count = 0;
        m_Matches.Clear();
        foreach (int i, DZWRadioChannel channel : m_Channels)
        {
            if (channel.Favorite)
                count++;

            bool match = query == "" || channel.Name.Contains(query) || channel.Frequency.Contains(query) || channel.Location.Contains(query);
            bool show = match && (!m_SavedOnly || channel.Favorite);
            if (show)
                m_Matches.Insert(i);

            m_View.SetVisible("station" + i.ToString(), show);
            m_View.SetVisible("pin" + i.ToString(), channel.Favorite);
        }

        m_View.SetVisible("stations", m_Matches.Count() > 0);
        m_View.SetVisible("empty", m_Matches.Count() == 0);
        m_View.SetData("matches", m_Matches.Count().ToString());
        m_View.SetData("pins", count.ToString());
        m_View.SetClass("all", "selected", !m_SavedOnly);
        m_View.SetClass("saved", "selected", m_SavedOnly);
        m_View.SetDisabled("clear", m_View.GetValue("query") == "");
        UpdateNext();
        if (query == "" && !m_SavedOnly)
            m_View.SetData("hint", "可按名称、发信地或频率搜索");
        else
            m_View.SetData("hint", "筛选仅影响列表，当前频道保持不变");
    }

    protected void Handle(DZWebEvent e)
    {
        switch (e.Action)
        {
            case "close":
                Close();
                break;
            case "guide":
                g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(OpenGuide);
                break;
            case "route":
                g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(OpenRoute);
                break;
            case "expedition":
                g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(OpenExpedition);
                break;
            case "motion":
                g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(OpenMotion);
                break;
            case "frame":
                SeekMotion(e.Argument);
                break;
            case "pause":
                ToggleMotion();
                break;
            case "restart":
                SeekMotion("");
                break;
            case "stop":
                SelectStop(e.Argument.ToInt());
                m_View.ScrollIntoView("leg" + e.Argument);
                break;
            case "leg":
                if (e.Checked)
                {
                    SelectStop(e.Argument.ToInt());
                    m_View.ScrollIntoView(e.Id);
                }
                break;
            case "radio":
                g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(OpenRadio);
                break;
            case "trip":
                m_Overnight = e.Value == "night";
                m_Packed[1] = false;
                m_Packed[7] = false;
                ShowPlan();
                break;
            case "pack":
                int itemIndex = e.Id.Substring(3, e.Id.Length() - 3).ToInt();
                m_Packed[itemIndex] = e.Checked;
                ShowCounts();
                break;
            case "reset":
                m_Overnight = false;
                m_Packed = {true, true, false, false, true, false, false, false};
                ShowPlan();
                break;
            case "tune":
                Tune(e.Argument.ToInt());
                m_View.ScrollTo("detail", 0);
                break;
            case "filter":
                m_SavedOnly = e.Argument == "saved";
                Filter();
                m_View.ScrollTo("stations", 0);
                break;
            case "clear":
                m_View.SetValue("query", "");
                Filter();
                m_View.ScrollTo("stations", 0);
                break;
            case "search":
                Filter();
                m_View.ScrollTo("stations", 0);
                break;
            case "favorite":
                DZWRadioChannel current = m_Channels[m_Current];
                current.Favorite = !current.Favorite;
                Tune(m_Current);
                Filter();
                break;
            case "next":
                int next = (m_Matches.Find(m_Current) + 1) % m_Matches.Count();
                Tune(m_Matches[next]);
                m_View.ScrollIntoView("station" + m_Current.ToString());
                m_View.ScrollTo("detail", 0);
                break;
        }
    }

    override void OnShow()
    {
        super.OnShow();
        g_Game.GetMission().AddActiveInputExcludes({"menu"});
        g_Game.GetMission().GetHud().ShowHudUI(false);
        g_Game.GetMission().GetHud().ShowQuickbarUI(false);
        m_View.Refresh();
    }

    override void OnHide()
    {
        // During client shutdown the mission can be gone before the menu closes.
        Mission mission = g_Game.GetMission();
        if (mission)
        {
            mission.RemoveActiveInputExcludes({"menu"}, true);
            mission.GetHud().ShowHudUI(true);
            mission.GetHud().ShowQuickbarUI(true);
        }

        super.OnHide();
    }

    override void Update(float timeslice)
    {
        super.Update(timeslice);
        if (g_Game.GetInput().LocalPress("UAUIBack", false))
            Close();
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
        // The engine can call Cleanup after the menu's script fields are released.
        m_Expedition = null;
        m_View = null;
        super.Cleanup();
    }
}

modded class MissionGameplay
{
    override UIScriptedMenu CreateScriptedMenu(int id)
    {
        if (id != DZWRadioMenu.MENU_ID)
            return super.CreateScriptedMenu(id);

        DZWRadioMenu menu = new DZWRadioMenu;
        menu.SetID(id);
        return menu;
    }

    override void OnUpdate(float timeslice)
    {
        super.OnUpdate(timeslice);
        if (g_Game.IsHeadlessOrDedicatedServer() || IsPaused() || GetUIManager().GetMenu() || GetUIManager().IsDialogVisible())
            return;

        UAInput toggle = GetUApi().GetInputByName("UADZWebViewRadio");
        if (toggle && toggle.LocalPress())
        {
            PlayerBase player = PlayerBase.Cast(g_Game.GetPlayer());
            if (player && player.IsAlive() && !player.IsUnconscious())
                GetUIManager().EnterScriptedMenu(DZWRadioMenu.MENU_ID, null);
        }
    }
}
