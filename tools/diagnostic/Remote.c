// Isolated 1920x1080 offline exercise for tools/remote/serve.py.
class DZWNetMission : MissionGameplay
{
    protected static const string HOME = "http://127.0.0.1:18647/gui/pages/";
    protected Widget m_Root;
    protected Widget m_Host;
    protected ref DZWebView m_View;
    protected DZWRadioMenu m_Radio;
    protected int m_Replies;
    protected int m_Signals;
    protected int m_Start;
    protected float m_Worst;

    override void OnInit()
    {
        super.OnInit();
        g_Game.GetWorld().SetDate(2026, 7, 1, 11, 0);
        vector pos = "4492 0 10216";
        pos[1] = g_Game.SurfaceY(pos[0], pos[2]) + 0.06;
        PlayerBase player = PlayerBase.Cast(g_Game.CreatePlayer(null, "SurvivorM_Mirek", pos, 0, "NONE"));
        g_Game.SelectPlayer(null, player);
        player.SetAllowDamage(false);
        g_Game.GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(Begin, 4000, false);
        g_Game.GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(Watch, 500, true);
    }

    void Begin()
    {
        int width, height;
        GetScreenSize(width, height);
        PrintFormat("[DZWNET] viewport=%1x%2", width, height);
        if (width != 1920 || height != 1080)
        {
            g_Game.RequestExit(1);
            return;
        }
        if (FileExist("$profile:manual.txt"))
        {
            GetUIManager().EnterScriptedMenu(DZWRadioMenu.MENU_ID, null);
            m_Radio = DZWRadioMenu.Cast(GetUIManager().GetMenu());
            PrintFormat("[DZWNET] radio=%1", m_Radio);
            return;
        }
        GetHud().ShowHudUI(false);
        GetHud().ShowQuickbarUI(false);
        m_Root = g_Game.GetWorkspace().CreateWidgets("DZWebViewDemo/gui/radio.layout");
        m_Host = m_Root.FindAnyWidget("RadioHost");
        OpenView();
    }

    void OpenView()
    {
        m_View = new DZWebView(m_Host);
        m_View.RegisterAction("acceptRoute", ScriptCaller.Create(Accept));
        m_View.GetOnURLLoaded().Insert(Loaded);
        Load("index.html");
    }

    override void OnUpdate(float timeslice)
    {
        super.OnUpdate(timeslice);
        if (m_View && m_View.IsLoading())
            m_Worst = Math.Max(m_Worst, timeslice);
    }

    void Load(string path)
    {
        m_Start = g_Game.GetTime();
        m_Worst = 0;
        string address = HOME + "expedition/" + path;
        if (path == "daily-check-in/index.html")
            address = HOME + path;
        bool started = m_View.LoadURL(address);
        PrintFormat("[DZWNET] start=%1 path=%2 reason=%3",started,path,m_View.GetLastError());
        m_View.SetData("host.name", "切尔纳鲁斯");
    }

    void Loaded(bool success, string reason)
    {
        m_Replies++;
        PrintFormat("[DZWNET] reply=%1 success=%2 pending=%3 elapsed=%4ms worst=%5ms reason=%6",m_Replies,success,m_View.IsLoading(),g_Game.GetTime()-m_Start,Math.Round(m_Worst*1000),reason);
        Snapshot();
    }

    void Accept(DZWebEvent e)
    {
        m_Signals++;
        PrintFormat("[DZWNET] host=%1 argument=%2 count=%3",e.Action,e.Argument,m_Signals);
    }

    void Snapshot()
    {
        m_View.Refresh();
        PrintFormat("[DZWNET] route=%1 title=%2 status=%3 class=%4 note=%5",m_View.GetText("route"),m_View.GetText("region"),m_View.GetText("status"),m_View.GetAttribute("plan","class"),m_View.IsChecked("night"));
        if (m_View.GetWidgetById("calendar"))
        {
            PrintFormat("[DZWNET] daily title=%1 rule=%2",m_View.GetText("tab-normal"),m_View.GetAttribute("rules-toggle","class"));
            return;
        }
        Widget hero = m_View.GetWidgetById("hero");
        if (!hero)
            return;

        DZWNode node;
        hero.GetUserData(node);
        float w,h;
        hero.GetScreenSize(w,h);
        PrintFormat("[DZWNET] hero=%1x%2 bg=%3",w,h,node.Style.ImagePath);
        m_View.GetWidgetById("badge").GetUserData(node);
        PrintFormat("[DZWNET] badge=%1 local=%2", m_View.GetAttribute("badge", "src"),node.ImagePath);
    }

    bool Take(string key)
    {
        string path = "$profile:" + key + ".txt";
        if (!FileExist(path))
            return false;
        DeleteFile(path);
        return true;
    }

    void Watch()
    {
        if (Take("quit"))
        {
            if (m_View)
            {
                m_View.Destroy();
                m_View = null;
            }
            g_Game.RequestExit(0);
            return;
        }
        if (m_Radio)
        {
            DZWebView active = m_Radio.GetWebView();
            if (Take("check"))
            {
                m_View = active;
                Snapshot();
                m_View = null;
                PrintFormat("[DZWNET] active radio=%1 loading=%2 hint=%3", active.GetWidgetById("radio"), active.IsLoading(), active.GetText("hint"));
            }
            array<string> commands = {"open-remote", "north", "coast", "night", "confirm", "refresh", "back", "openMotion", "close"};
            foreach (string command : commands)
            {
                if (Take(command))
                    PrintFormat("[DZWNET] menu click %1 accepted=%2",command,active.Click(command));
            }
            return;
        }
        if (!m_View)
            return;

        if (Take("reopen"))
        {
            m_View.Destroy();
            m_View = null;
            OpenView();
        }
        if (Take("daily"))
            Load("daily-check-in/index.html");
        if (Take("query"))
            Load("index.html?source=dayz#top");
        if (Take("reload"))
            Load("index.html");
        if (Take("cancel"))
        {
            Load("index.html");
            m_View.CancelLoad();
            PrintFormat("[DZWNET] cancelled pending=%1 replies=%2",m_View.IsLoading(),m_Replies);
        }
        if (Take("bad"))
            Load("bad.html");
        if (Take("check"))
            Snapshot();
        array<string> buttons = {"north", "coast", "night", "confirm"};
        foreach (string button : buttons)
        {
            if (Take(button))
            {
                bool clicked = m_View.Click(button);
                PrintFormat("[DZWNET] Click(%1)=%2",button,clicked);
                Snapshot();
            }
        }
    }
}

Mission CreateCustomMission(string path)
{
    return new DZWNetMission;
}
