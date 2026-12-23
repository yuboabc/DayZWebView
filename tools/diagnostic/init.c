class DZWDiagMission : MissionGameplay
{
    protected Widget m_Meter;
    protected Widget m_LampStage;
    protected Widget m_CompassStage;
    protected int m_Foreground;
    protected Widget m_Light;
    protected Widget m_Picture;
    protected float m_Seconds;
    protected float m_Longest;
    protected int m_Samples;
    protected int m_Slow;
    protected float m_Wobble;
    protected float m_PictureDrift;
    protected float m_InitialLight;
    protected float m_InitialImage;
    protected float m_Previous;
    protected float m_Widest;
    protected int m_Held;

    void SampleCadence(float dt)
    {
        if (!m_Meter)
            return;

        if (!m_Light || !m_Picture)
        {
            m_Meter = null;
            return;
        }

        if (g_Game.IsAppActive())
            m_Foreground++;

        m_Seconds += dt;
        m_Longest = Math.Max(m_Longest, dt);
        m_Samples++;
        if (dt > 0.018)
            m_Slow++;

        float x,y,w,h,px,py,pw,ph;
        m_Light.GetScreenPos(x,y);
        m_Light.GetScreenSize(w,h);
        m_LampStage.GetScreenPos(px,py);
        m_LampStage.GetScreenSize(pw,ph);
        float center = x + w * 0.5 - px - pw * 0.5;
        if (m_Samples == 1)
            m_InitialLight = center;
        m_Wobble = Math.Max(m_Wobble, Math.AbsFloat(center - m_InitialLight));
        m_Picture.GetScreenPos(x,y);
        m_Picture.GetScreenSize(w,h);
        m_CompassStage.GetScreenPos(px,py);
        m_CompassStage.GetScreenSize(pw,ph);
        center = x + w * 0.5 - px - pw * 0.5;
        if (m_Samples == 1)
            m_InitialImage = center;
        m_PictureDrift = Math.Max(m_PictureDrift, Math.AbsFloat(center - m_InitialImage));
        if (m_Samples > 1)
        {
            if (w == m_Previous)
                m_Held++;

            m_Widest = Math.Max(m_Widest, Math.AbsFloat(w - m_Previous));
        }
        m_Previous = w;
        if (m_Seconds >= 4)
        {
            PrintFormat("[DZWTEST] cadence ticks=%1 fps=%2 foreground=%3 worstMs=%4 over18ms=%5 lightDrift=%6 imageDrift=%7 held=%8 biggest=%9",m_Samples,m_Samples/m_Seconds,m_Foreground,m_Longest*1000,m_Slow,m_Wobble,m_PictureDrift,m_Held,m_Widest);
            m_Meter = null;
        }
    }

    override void OnKeyPress(int key)
    {
        super.OnKeyPress(key);
        if (key == KeyCode.KC_HOME || key == KeyCode.KC_ESCAPE)
            PrintFormat("[DZWTEST] Key press %1 menu=%2", key, GetUIManager().GetMenu());
    }

    override void OnKeyRelease(int key)
    {
        super.OnKeyRelease(key);
        if (key == KeyCode.KC_HOME || key == KeyCode.KC_ESCAPE)
            PrintFormat("[DZWTEST] Key release %1 menu=%2", key, GetUIManager().GetMenu());
    }

    override void OnUpdate(float timeslice)
    {
        super.OnUpdate(timeslice);
        UAInput key = GetUApi().GetInputByName("UADZWebViewRadio");
        UAInput back = GetUApi().GetInputByID(UAUIBack);
        if (key.LocalPress() || key.LocalRelease() || back.LocalPress() || back.LocalRelease())
            PrintFormat("[DZWTEST] Controls home=%1/%2 back=%3/%4 menu=%5", key.LocalPress(), key.LocalRelease(), back.LocalPress(), back.LocalRelease(), GetUIManager().GetMenu());
    }

    override void OnInit()
    {
        super.OnInit();
        g_Game.GetWorld().SetDate(2026, 7, 1, 11, 0);
        vector pos = "4492 0 10216";
        pos[1] = g_Game.SurfaceY(pos[0], pos[2]) + 0.06;
        PlayerBase p = PlayerBase.Cast(g_Game.CreatePlayer(null, "SurvivorM_Mirek", pos, 0, "NONE"));
        g_Game.SelectPlayer(null, p);
        p.SetAllowDamage(false);
        p.GetInventory().CreateAttachment("TShirt_Green");
        p.GetInventory().CreateAttachment("Jeans_Blue");
        p.GetInventory().CreateAttachment("HikingBoots_Black");
        Print("[DZWTEST] Mission initialized");
        g_Game.GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(Observe, 4000, false);
        g_Game.GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(Watch, 600, true);
        g_Game.GetUpdateQueue(CALL_CATEGORY_GUI).Insert(SampleCadence);
    }

    void Observe()
    {
        PrintFormat("[DZWTEST] physical Home key=%1 action=%2 back=%3", KeyCode.KC_HOME, InputUtils.GetButtonNameFromInput("UADZWebViewRadio",EUAINPUT_DEVICE_KEYBOARD), InputUtils.GetButtonNameFromInput("UAUIBack",EUAINPUT_DEVICE_KEYBOARD));
        DZWUnits units = new DZWUnits;
        PrintFormat("[DZWTEST] color=%1 red=%2 teal=%3 rgb=%4 math=%5", DZWUnits.Color("hsl(0 100% 50%)",0)==0xffff0000, DZWUnits.Color("rgb(255 0 0 / 50%)",0)==0x80ff0000, DZWUnits.Color("hsl(180deg 100% 50%)",0)==0xff00ffff, DZWUnits.Color("rgba(255, 255, 255, 1)",0)==0xffffffff, units.Pixels("clamp(10px, calc((100% - 18px) / 2), max(50px, 80px))",128,16));
        int w;
        int h;
        GetScreenSize(w,h);
        PrintFormat("[DZWTEST] viewport=%1x%2 menu=%3",w,h,GetUIManager().GetMenu());
        if (w != 1920 || h != 1080)
        {
            Print("[DZWTEST] Expected a 1920x1080 game viewport. Exiting without sampling.");
            g_Game.RequestExit(1);
            return;
        }

        if (!FileExist("$profile:manual.txt"))
            OpenPanel();
    }

    void OpenPanel()
    {
        if (IsPaused())
            Continue();
        if (!GetUIManager().GetMenu())
            GetUIManager().EnterScriptedMenu(DZWRadioMenu.MENU_ID, null);
        PrintFormat("[DZWTEST] opened=%1",GetUIManager().GetMenu());
    }

    void Inspect(Widget w)
    {
        if (!w.IsVisible())
            return;

        float x,y,sw,sh;
        w.GetScreenPos(x,y);
        w.GetScreenSize(sw,sh);
        TextWidget label = TextWidget.Cast(w);
        if (label && x > 0)
        {
            int tw,th;
            label.GetTextSize(tw,th);
            DZWNode owner;
            w.GetParent().GetUserData(owner);
            if (owner)
                PrintFormat("[DZWTEST] text=%1 at=%2,%3 size=%4x%5 measured=%6x%7",owner.Text,x,y,sw,sh,tw,th);
        }
        if (w.GetName() == "DZWebSurface" || w.GetName() == "DZWebButton" || w.GetName() == "DZWebEdit")
            PrintFormat("[DZWTEST] widget=%1 at=%2,%3 size=%4x%5",w.GetName(),x,y,sw,sh);
        Widget child = w.GetChildren();
        while (child)
        {
            Inspect(child);
            child = child.GetSibling();
        }
    }

    void Watch()
    {
        UIScriptedMenu top = GetUIManager().GetMenu();
        if (top && top.GetID() == DZWRadioMenu.MENU_ID)
        {
            Widget panel = top.GetLayoutRoot();
            DZWebView web = DZWRadioMenu.Cast(top).GetWebView();
            if (FileExist("$profile:cadence.txt"))
            {
                DeleteFile("$profile:cadence.txt");
                m_Meter = panel.FindAnyWidget("lab");
                if (m_Meter)
                {
                    m_CompassStage = panel.FindAnyWidget("compassStage");
                    m_LampStage = panel.FindAnyWidget("lampStage");
                    m_Picture = panel.FindAnyWidget("compass").FindAnyWidget("DZWebImage");
                    m_Light = panel.FindAnyWidget("lampCore").FindAnyWidget("DZWebImage");
                }

                m_Foreground = 0;
                m_Seconds = 0;
                m_Samples = 0;
                m_Longest = 0;
                m_Widest = 0;
                m_Wobble = 0;
                m_PictureDrift = 0;
                m_Slow = 0;
                m_Held = 0;
            }
            if (FileExist("$profile:click.txt"))
            {
                FileHandle file = OpenFile("$profile:click.txt", FileMode.READ);
                string clickId;
                FGets(file, clickId);
                CloseFile(file);
                DeleteFile("$profile:click.txt");
                Widget ownerWidget = panel.FindAnyWidget(clickId.Trim());
                if (ownerWidget)
                {
                    Widget control = ownerWidget.FindAnyWidget("DZWebButton");
                    DZWebView view = web;
                    PrintFormat("[DZWTEST] click=%1 widget=%2 view=%3",clickId,control,view);
                    if (view && control)
                        view.OnClick(control,0,0,MouseState.LEFT);
                }
                else
                    Print("[DZWTEST] not found " + clickId);
            }
            if (FileExist("$profile:compact.txt"))
            {
                DeleteFile("$profile:compact.txt");
                panel.FindAnyWidget("RadioHost").SetSize(0.78, 0.75);
                Print("[DZWTEST] compact");
            }
            if (FileExist("$profile:shallow.txt"))
            {
                DeleteFile("$profile:shallow.txt");
                panel.FindAnyWidget("RadioHost").SetSize(0.43, 0.55);
                Print("[DZWTEST] shallow");
            }
            if (FileExist("$profile:phone.txt"))
            {
                DeleteFile("$profile:phone.txt");
                panel.FindAnyWidget("RadioHost").SetSize(0.29, 0.92);
                Print("[DZWTEST] phone");
            }
            if (FileExist("$profile:inspect.txt"))
            {
                DeleteFile("$profile:inspect.txt");
                Inspect(panel);
            }
            if (FileExist("$profile:zh.txt"))
            {
                DeleteFile("$profile:zh.txt");
                EditBoxWidget field = EditBoxWidget.Cast(panel.FindAnyWidget("DZWebEdit"));
                DZWebView gui = web;
                if (gui)
                {
                    gui.Focus("query");
                    gui.Refresh();
                    field.SetText("林间");
                    gui.OnChange(field,0,0,true);
                    PrintFormat("[DZWTEST] matching=%1 query=%2",gui.QueryIDs(".station:not([hidden])").Count(),gui.GetValue("query"));
                }
                PrintFormat("[DZWTEST] query=%1 bytes=%2 chars=%3",field.GetText(), field.GetText().Length(), field.GetText().LengthUtf8());
            }
            if (FileExist("$profile:probe.txt"))
            {
                DeleteFile("$profile:probe.txt");
                DZWebView test = web;
                if (test)
                    ProbePage(test);
            }
            if (FileExist("$profile:angle.txt"))
            {
                DeleteFile("$profile:angle.txt");
                DZWebView angles = web;
                if (angles)
                {
                    string atags = "<main><div>135 度</div><div>向左下</div><div>293 度</div><div>45 度</div><div>斜纹</div><div>向右下</div></main>";
                    string astyle = "main{width:100%;height:100vh;display:grid;grid-template-columns:repeat(3,1fr);grid-template-rows:repeat(2,1fr);padding:30px; gap:20px;background:#14272b;} div{padding:36px;border-radius:40px;font:bold 22px/1.5 sans-serif;color:white;background:linear-gradient(135deg,#154968,#31e9aa);} div:nth-child(2){background:linear-gradient(to bottom left,#bd3f68,#ffcf61);border:2px solid white;}div:nth-child(3){background:linear-gradient(293deg,#dc6d2f33,#ffba6a66,#fc9a7c99);border-radius: 30px 0 30px 0;}div:nth-child(4){background:linear-gradient(45deg,#7541c8,#4169b0,#225f6e 70%);border:6px solid rgb(255 255 255 / 50%);}div:nth-child(5){background:linear-gradient(120deg,#ef6121 40%,teal 40% 60%,#ff9951 60%);}div:nth-child(6){background:linear-gradient(to bottom right,#4597a0,transparent);}";
                    astyle += "main{font:italic 21px/150% sans-serif;} div:first-child{border-radius:8px 55px 12px 44px;font:inherit;} div:nth-child(2){border-radius:55px 10px 39px 5px;} div:nth-child(5){border-radius:4px 28px 11px 49px;border:5px solid white;}";
                    bool loaded = angles.LoadHTML(atags, astyle);
                    PrintFormat("[DZWTEST] angle ok=%1 err=%2",loaded,angles.GetLastError());
                }
            }
            if (FileExist("$profile:pseudo.txt"))
            {
                DeleteFile("$profile:pseudo.txt");
                DZWebView badgeView = web;
                if (badgeView)
                    ProbeGenerated(badgeView);
            }
            if (FileExist("$profile:columns.txt"))
            {
                DeleteFile("$profile:columns.txt");
                DZWebView columns = web;
                if (columns)
                {
                    string tableHTML = "<table id='measure'><tr><th id='a'>甲</th><th id='b'>乙</th><th id='c'>丙列</th></tr><tr><td>野外电台</td><td>行前清单</td><td>路线图</td></tr></table>";
                    string tableCSS = "table{width:480px;margin:50px auto;background:#13202f;font:21px/150% sans-serif;border-collapse:collapse;}td,th{padding:6px;border:1px solid #587489;font:inherit;} #a,#b{width:300px;}";
                    if (columns.LoadHTML(tableHTML, tableCSS))
                    {
                        float sum = 0;
                        string columnsIds[3] = {"a", "b", "c"};
                        foreach (string colId : columnsIds)
                        {
                            DZWNode cell;
                            columns.GetWidgetById(colId).GetUserData(cell);
                            sum += cell.Box.W;
                            PrintFormat("[DZWTEST] col=%1 w=%2 font=%3 line=%4 bold=%5",colId,cell.Box.W,cell.Style.Font,cell.Style.Line,cell.Style.Bold);
                        }
                        PrintFormat("[DZWTEST] table columns=%1",sum);
                    }
                }
            }
            if (FileExist("$profile:grid.txt"))
            {
                DeleteFile("$profile:grid.txt");
                DZWebView gridView = web;
                if (gridView)
                    ProbeGrid(gridView);
            }
            if (FileExist("$profile:window.txt"))
            {
                DeleteFile("$profile:window.txt");
                DZWebView winView = web;
                if (winView)
                {
                    int entries = winView.QueryIDs(".station").Count();
                    PrintFormat("[DZWTEST] list items=%1 first=%2 last=%3",entries,winView.GetWidgetById("station0"),winView.GetWidgetById("station6"));
                    bool moved = winView.ScrollIntoView("station6","end");
                    PrintFormat("[DZWTEST] reveal=%1 top=%2 last=%3",moved,winView.GetScrollTop("stations"),winView.GetWidgetById("station6"));
                    bool focused = winView.Focus("station0");
                    PrintFormat("[DZWTEST] return=%1 top=%2 first=%3 last=%4",focused,winView.GetScrollTop("stations"),winView.GetWidgetById("station0"),winView.GetWidgetById("station6"));
                }
            }
            if (FileExist("$profile:animation.txt"))
            {
                DeleteFile("$profile:animation.txt");
                DZWebView animated = web;
                if (animated)
                    ProbeAnimation(animated);
            }
            if (FileExist("$profile:motion.txt"))
            {
                DeleteFile("$profile:motion.txt");
                DZWebView motion = web;
                if (motion)
                {
                    motion.Click("station4");
                    int start = g_Game.GetTime();
                    for (int j = 0; j < 12; j++)
                        g_Game.GetCallQueue(CALL_CATEGORY_GUI).CallLater(ProbeMotion, 10 + j * 55, false, motion, start, j);
                }
            }
            if (FileExist("$profile:form.txt"))
            {
                DeleteFile("$profile:form.txt");
                DZWebView formView = web;
                if (formView)
                    ProbeForm(formView);
            }
            if (FileExist("$profile:type.txt"))
            {
                DeleteFile("$profile:type.txt");
                DZWebView typeView = web;
                if (typeView)
                    ProbeText(typeView);
            }
            if (FileExist("$profile:narrow.txt"))
            {
                DeleteFile("$profile:narrow.txt");
                panel.FindAnyWidget("RadioHost").SetSize(0.43, 0.92);
                Print("[DZWTEST] narrow");
            }
            if (FileExist("$profile:wide.txt"))
            {
                DeleteFile("$profile:wide.txt");
                panel.FindAnyWidget("RadioHost").SetSize(0.94, 0.92);
                Print("[DZWTEST] wide");
            }
            if (FileExist("$profile:close.txt"))
            {
                DeleteFile("$profile:close.txt");
                top.Close();
                Print("[DZWTEST] close");
            }
        }
        if (FileExist("$profile:quit.txt"))
        {
            Print("[DZWTEST] end");
            g_Game.RequestExit(0);
        }
        if (FileExist("$profile:viahome.txt"))
        {
            DeleteFile("$profile:viahome.txt");
            OnKeyPress(KeyCode.KC_HOME);
            OnKeyRelease(KeyCode.KC_HOME);
        }
        if (FileExist("$profile:viaesc.txt") && top)
        {
            DeleteFile("$profile:viaesc.txt");
            top.OnKeyDown(GetFocus(), 0, 0, KeyCode.KC_ESCAPE);
        }
        if (FileExist("$profile:open.txt"))
        {
            DeleteFile("$profile:open.txt");
            OpenPanel();
        }
        if (FileExist("$profile:state.txt"))
        {
            DeleteFile("$profile:state.txt");
            PrintFormat("[DZWTEST] menu=%1 focus=%2 cursor=%3",GetUIManager().GetMenu(), GetFocus(),GetWidgetUnderCursor());
            if (top && top.GetID() == DZWRadioMenu.MENU_ID)
            {
                Widget stations = top.GetLayoutRoot().FindAnyWidget("stations");
                if (stations)
                {
                    DZWNode node;
                    stations.GetUserData(node);
                    PrintFormat("[DZWTEST] Scroll=%1 max=%2",node.Box.ScrollY,node.Box.ScrollMax);
                }
            }
        }
    }

    void ProbeGenerated(DZWebView test)
    {
        string html = "<main id='card'><button id='row' data-count='2' data-action='badge'>{{caption}}</button><strong id='mix'><span id='one'>第一</span><span id='two'>第二</span></strong><div id='literal'>原始内容</div></main>";
        string css = "main{--gold:#ffbc67;width:550px; background:#15272c; padding:30px;margin:60px auto;color:white;border-radius:18px;font:20px/1.5 sans-serif;}button, strong, #literal{display:flex; align-items:center;gap:12px;padding:12px;border-radius:12px;} button {width:100%;background:#304752;}button::before, strong::before{content:'';width:13px;height:13px;border-radius:50%;background:var(--gold);} button::after{content:'收藏 ' attr(data-count) ' 项';color:var(--gold);margin-left:auto;border:1px solid var(--gold);padding:2px 10px;border-radius:9px;} button:hover::before{background:red;} button.off::after{content:none;} strong::after{content:'结束';color:var(--gold)} strong span:nth-child(2){color:#70dfbd;}#literal::before{content:'前缀';} #literal:after{content:'后缀';} @media(max-width:600px){button::after{content:attr(data-count)}}";
        test.RegisterAction("badge",ScriptCaller.Create(HandleForm));
        test.SetData("caption","原始频道");
        if (!test.LoadHTML(html,css))
        {
            Print("[DZWTEST] pseudo error=" + test.GetLastError());
            return;
        }
        test.SetData("caption","野外电台");
        test.SetAttribute("row","data-count","5");
        test.SetClass("row","off",true);
        test.SetText("literal","已更新");
        test.Refresh();
        test.SetClass("row","off",false);
        test.AppendHTML("literal","<b id='added'>追加</b>");
        test.Refresh();
        int childMatches = test.QueryIDs("strong > span:nth-child(2)").Count();
        string text = test.GetText("row");
        string mixed = test.GetText("mix");
        bool clicked = test.Click("row");
        PrintFormat("[DZWTEST] generated query=%1 row=%2 mix=%3 clicked=%4",childMatches,text,mixed,clicked);
    }

    void ProbeGrid(DZWebView test)
    {
        string html = "<main id='card'><div id='hero'></div><section id='marker'>北山塔台</section><section id='sun'>日出 06:21</section><section id='time'>日落 18:52</section><div id='info'>来自 <strong>山谷补给点</strong> 的简报</div><section id='stats'>气象与补给</section><footer><b style='order:3'>01</b><b>02</b><b>03</b></footer></main>";
        string css = "main {width:min(100%,880px); margin:36px auto; padding:20px; background:#f2f3ec; color:#1b3530;display:grid; grid-template-columns:minmax(160px,2fr) repeat(2,1fr);grid-template-rows:160px 82px 82px;gap:12px;border-radius:25px; font-size:18px;} #hero{grid-column:1/-1; background:url('/DZWebViewDemo/gui/lookout_co.paa') center / cover; border-radius:16px 16px 0 0;} section, #info {padding:20px; background:white; border-radius:17px;} #marker{grid-row:span 2; color:white; background-image:url('/DZWebViewDemo/gui/lookout_co.paa');background-size:cover;background-position:75% 30%;border-radius:4px 30px 4px 30px;border:3px solid #a85d2f;} #info{border-left:6px solid #4dad97;border-radius:0 16px 0 16px;} #stats{background:linear-gradient(to right,#c5e4db,#f4dca8);border-width:3px 4px 6px 8px;border-style:solid;border-color:green red blue #40577e;border-radius:0 20px 4px 12px;} footer{grid-column:span 3;display:flex;flex-flow:row-reverse wrap;gap:15px; padding:16px; background:#224943;color:#f2c670;border-radius:0 0 14px 14px;} @media (max-width:600px){main{grid-template-columns:1fr 1fr;grid-template-rows:100px 80px 80px;} #marker{grid-row: auto; } footer {grid-column:1/-1;} }";
        bool ok = test.LoadHTML(html,css);
        PrintFormat("[DZWTEST] grid load=%1 error=%2",ok,test.GetLastError());
    }

    void ProbeAnimation(DZWebView view)
    {
        string html = "<main id='scene'><div id='card'><button id='child'>中文缩放</button><div id='lit'></div></div><div id='bounce'>弹性</div><div id='cubic'>贝塞尔</div><div id='axis'></div><div id='fade'></div></main>";
        string css = "main{height:100%;position:relative;background:#10191d;color:white;--peak:1.25} main>div{position:absolute;top:100px;width:200px;height:100px;border-radius:20px;text-align:center;background:#285474;font-size:22px}";
        css += "#card{left:100px;animation:breathe 1s linear infinite} #child{position:absolute;top:10px;left:20px;width:140px;height:52px;background:#175247;border-radius:12px;color:white;font-size:20px} #lit{position:absolute;left:20px;top:70px;width:80px;height:10px;background:#ff9d32;opacity:.8}";
        css += "@keyframes breathe{0%,100%{transform:scale(.75);opacity:.2} 50%{opacity:1} 50%{transform:scale(var(--peak))}} #scene.hold #card{animation-play-state:paused}";
        css += "#bounce{left:390px;transform-origin:left top;background:#185548;animation:pop 1s elastic(2.5, 5) both} @keyframes pop{from{scale:0} to{scale:100%}}";
        css += "#cubic{left:720px;background:#85592b;transform:scale(.5);transition:transform 1000ms cubic-bezier(.34, 1.56, .64, 1)} #scene.run #cubic{transform:scale(1)}";
        css += "#axis{left:100px;top:310px;transform:scaleX(1.5) scaleY(.5);transform-origin:0 0;background:#156557} #fade{left:610px;top:310px;animation-name:pop,tint;animation-duration:400ms;animation-direction:alternate;animation-iteration-count:2.5;animation-fill-mode:forwards;animation-timing-function:linear} @keyframes tint{from{background-color:#ffff00} to{background-color:#0044ff}}";
        if (!view.LoadHTML(html, css))
        {
            Print("[DZWTEST] animation error=" + view.GetLastError());
            return;
        }

        view.SetClass("scene","run",true);
        view.Refresh();
        int start = g_Game.GetTime();
        for (int i = 0; i <= 35; i++)
            g_Game.GetCallQueue(CALL_CATEGORY_GUI).CallLater(AnimationFrame, 5 + i * 100, false, view, start, i);
    }

    void AnimationFrame(DZWebView view, int start, int seq)
    {
        if (!view || !view.GetWidgetById("card"))
            return;

        Widget card = view.GetWidgetById("card");
        DZWNode owner;
        card.GetUserData(owner);
        float width, height, x, y, child, bounce, cubic, fade, axisW, axisH;
        card.GetScreenSize(width,height);
        card.GetPos(x,y);
        view.GetWidgetById("child").GetScreenSize(child,height);
        float alpha = view.GetWidgetById("lit").GetChildren().GetAlpha();
        view.GetWidgetById("bounce").GetScreenSize(bounce,height);
        view.GetWidgetById("cubic").GetScreenSize(cubic,height);
        view.GetWidgetById("fade").GetScreenSize(fade,height);
        PrintFormat("[DZWTEST] animation dt=%1 card=%2 x=%3 child=%4 alpha=%5 bounce=%6 cubic=%7 fade=%8 active=%9",g_Game.GetTime()-start,width,x,child,alpha,bounce,cubic,fade,view.IsAnimating());
        if (seq == 0 || seq == 5 || seq == 35)
        {
            view.GetWidgetById("axis").GetScreenSize(axisW,axisH);
            view.GetWidgetById("axis").GetPos(x,y);
            PrintFormat("[DZWTEST] layout=%1x%2 axis=%3x%4 at=%5,%6",owner.Box.W,owner.Box.H,axisW,axisH,x,y);
        }
        if (seq == 23 || seq == 28)
        {
            view.SetClass("scene","hold",seq == 23);
            view.Refresh();
        }
    }

    void ProbeMotion(DZWebView view, int start, int seq)
    {
        Widget bar = view.GetWidgetById("signal");
        Widget needle = view.GetWidgetById("needle");
        if (!bar || !needle)
            return;

        float width,height,x,y;
        bar.GetScreenSize(width,height);
        needle.GetPos(x,y);
        PrintFormat("[DZWTEST] motion dt=%1 fill=%2 mark=%3 active=%4",g_Game.GetTime()-start,width,x,view.IsAnimating());
        if (seq == 2)
            view.Click("station3");
    }

    void HandleForm(DZWebEvent e)
    {
        PrintFormat("[DZWTEST] form event=%1 id=%2 value=%3",e.Type,e.Id,e.Value);
    }

    void ProbeForm(DZWebView test)
    {
        test.RegisterAction("trace",ScriptCaller.Create(HandleForm));
        string html = "<form id='report' onsubmit='trace'><h2>营地登记</h2><label for='nick'>呼号</label><input name='call' id='nick' placeholder='填写呼号' oninput='trace' onchange='trace' onfocus='trace' onblur='trace' maxlength='3'><input name='token' type='hidden' value='data'><input id='off' disabled><div><label id='box'><input id='here' name='gear' type='checkbox' value='灯'>头灯</label></div><div><input id='two' name='gear' type='checkbox' value='水' checked><label for='two'>水壶</label></div><button id='send' type='submit'>发送</button><button id='renew' type='reset'>重置</button></form>";
        string css = "form{color:white;width:450px;margin:20px auto;padding:25px;background:#172431;border:2px solid #607786;border-radius:16px;}form:focus-within{border-color:orange;} h2{margin-bottom:22px;} input{margin:4px 8px; border:1px solid gray;}input:placeholder-shown{border-color:silver;}input:focus{border-color:orange;}input:disabled{display:none;}div{margin:12px 0;}button {margin:9px 12px 0 0;border-radius:6px;} :is(button, input):focus{background-color:teal;}";
        bool ok = test.LoadHTML(html,css);
        PrintFormat("[DZWTEST] form loaded=%1 reason=%2",ok,test.GetLastError());
        if (!ok)
            return;
        bool focus = test.Focus("nick");
        int empty = test.QueryIDs("input:placeholder-shown").Count();
        int within = test.QueryIDs("form:focus-within").Count();
        int merged = test.QueryIDs("#nick, button, :where(#nick, #off)").Count();
        int all = test.QueryIDs("form > :is(button, input):not([type=hidden],:disabled)").Count();
        int types = test.QueryIDs("input:nth-last-of-type(1), button:first-of-type").Count();
        PrintFormat("[DZWTEST] focused=%1 empty=%2 within=%3 merged=%4 choice=%5 types=%6",focus,empty,within,merged,all,types);
        EditBoxWidget f = EditBoxWidget.Cast(test.GetWidgetById("nick").FindAnyWidget("DZWebEdit"));
        f.SetText("林间诊所");
        test.OnChange(f,0,0,false);
        test.OnKeyDown(f,0,0,KeyCode.KC_TAB);
        string moved = test.GetFocusId();
        test.Click("box");
        auto gear = test.GetFormValues("report","gear");
        int after = test.QueryIDs("input:placeholder-shown").Count();
        bool submit = test.Click("send");
        PrintFormat("[DZWTEST] moved=%1 name=%2 emptyAfter=%3 count=%4 submit=%5",moved,test.GetValue("nick"),after,gear.Count(),submit);
        bool reset = test.Click("renew");
        auto initial = test.GetFormValues("report","gear");
        PrintFormat("[DZWTEST] reset=%1 empty=%2 count=%3 toggled=%4",reset,test.GetValue("nick")=="",initial.Count(),test.IsChecked("here"));
        test.Focus("nick");
    }

    void ProbeText(DZWebView test)
    {
        string css = "main{--tone:#f9bd64;width:var(--missing,calc(50% + var(--size, 48px))); margin:12px auto; background:var(--panel,rgb(17 37 43 / 95%)); padding:24px; border-radius:16px; border:1px solid var(--tone, var(--none)); color:white; font-size:20px;line-height:1.5;} p{margin:6px 0;} strong{color:var(--tone)} #sample{font-size:18px;width:310px; background:#2b4954;} #caps2{letter-spacing:4px;} #caps3{letter-spacing:10px;} #caps4{letter-spacing:-1px;} #huge{display:none;}";
        string markup = "<main id='wrap'><p id='ent' style='font-weight:700;color:red'>数字实体 &#20013;&#x6587; &amp;lt; &copy; &hellip; &mdash; &gt; &#39;</p><p id='caps1'>SAMPLE 中文 123</p><p id='caps2'>SAMPLE 中文 123</p><p id='caps3'>SAMPLE 中文 123</p><p id='caps4'>SAMPLE 中文 123</p><p id='sample'>从山谷出发抵达 <strong>林间诊所</strong>，在河岸沿这条公路继续往前走。Please keep the radio on <u>96.4 MHz</u> during this trip.</p><p id='huge'>";
        string huge = "0123456789";
        for (int i = 0; i < 10; i++)
            huge += huge;
        markup += huge + "&amp;中文</p></main>";
        string plainLong = huge + "&amp;中文";
        string htmlRange = markup.Substring(markup.IndexOf(huge.Substring(0,60)),plainLong.Length());
        string deLong = DZWSource.Decode(plainLong);
        string spaceLong = DZWSource.Spaces(plainLong);
        string utf8Long = plainLong.SubstringUtf8(0,9000);
        string lowerLong = plainLong;
        lowerLong.ToLower();
        PrintFormat("[DZWTEST] long input=%1 html=%2 substr=%3 decoded=%4 spaced=%5 utf8=%6 case=%7 idx=%8",plainLong.Length(),markup.Length(),htmlRange.Length(),deLong.Length(),spaceLong.Length(),utf8Long.Length(),lowerLong.Length(),plainLong.IndexOf("&"));
        bool ok = test.LoadHTML(markup,css);
        PrintFormat("[DZWTEST] type loaded=%1 error=%2",ok,test.GetLastError());
        if (!ok)
            return;
        string decoded = test.GetText("huge");
        string mixed = test.GetText("sample");
        string entity = test.GetText("ent");
        PrintFormat("[DZWTEST] entity=%1 long=%2 match=%3 mixed=%4",entity,decoded.Length(),decoded==huge + "&中文",mixed);
        test.SetStyleProperty("ent","color","var(--tone)");
        test.Refresh();
        for (int t = 1; t <= 4; t++)
        {
            Widget f = test.GetWidgetById("caps" + t.ToString());
            DZWNode n;
            f.GetUserData(n);
            PrintFormat("[DZWTEST] spacing=%1 measured=%2",n.Style.LetterSpacing,n.Box.Paragraph.Natural);
        }
        PrintFormat("[DZWTEST] computed style=%1",test.GetAttribute("ent","style"));
    }

    void ProbePage(DZWebView test)
    {
        string css = "#sample {width:620px; margin:12px auto; background:#0c1920; padding:24px; border-radius:20px; border:2px solid #88c2bb;} #head {font-size:28px;} #extra{display:flex;gap:12px; margin:14px 0;} #extra span {padding:10px 18px;border-radius:10px;background:#34565a;} #extra span:nth-child(2n + 1){background:#943421;} #extra span[data-sort='test'] {background:teal;} #extra span+span{color:#ffc476;} #long{width:185px;overflow:hidden;white-space:nowrap;text-overflow:ellipsis;} p {margin:7px 0;} #clamp {line-clamp:2;width:180px;} pre{color:#a5bdbc;} #link{color:#91e0c0;text-decoration:underline;}";
        string markup = "<section id='sample'><h2 id='head'>动态内容与中文排版</h2><div id='extra'></div><p id='long'>这是比较长的中文和English标题内容</p><p id='clamp'>右侧有常规的文本，超过两行应该保留省略号，文字内容继续追加。</p><p id='link'>下划线与行高</p><pre>First   line\n    第二行</pre><p id='mix'>定位 <strong>北岸</strong> 已完成</p></section>";
        bool loaded = test.LoadHTML(markup,css);
        PrintFormat("[DZWTEST] probe load=%1 error=%2",loaded,test.GetLastError());
        if (!loaded)
            return;
        test.SetData("message","动态 A");
        bool installed = test.SetInnerHTML("extra","<span id='s1'>{{message}}</span><span id='s2'>第二项</span><span id='s3'>第三项</span>");
        test.Refresh();
        int odd = test.QueryIDs("#extra > span:nth-child(2n + 1)").Count();
        int adjacent = test.QueryIDs("#s1 + span").Count();
        int later = test.QueryIDs("#s1 ~ span").Count();
        int last = test.QueryIDs("#extra span:last-child").Count();
        PrintFormat("[DZWTEST] initial set=%1 odd=%2 adjacent=%3 general=%4 last=%5",installed,odd,adjacent,later,last);
        bool duplicate = test.AppendHTML("extra","<span id='s1'>bad</span>");
        PrintFormat("[DZWTEST] duplicate=%1 error=%2 previous=%3",duplicate,test.GetLastError(),test.QueryIDs("#extra span").Count());
        bool append = test.AppendHTML("extra","<span id='s4'>第四项</span>");
        test.Refresh();
        bool removed = test.RemoveElement("s2");
        test.SetAttribute("s4","data-sort","test");
        test.SetData("message","动态 B");
        test.Refresh();
        PrintFormat("[DZWTEST] append=%1 remove=%2",append,removed);
        int attrCount = test.QueryIDs("[data-sort=test]").Count();
        int firstCount = test.QueryIDs("#extra > span:first-child").Count();
        int neighbor = test.QueryIDs("#s1 + #s3").Count();
        PrintFormat("[DZWTEST] s4=%1 first=%2 s3plus=%3",attrCount,firstCount,neighbor);
    }
}

Mission CreateCustomMission(string path)
{
    return new DZWDiagMission();
}
