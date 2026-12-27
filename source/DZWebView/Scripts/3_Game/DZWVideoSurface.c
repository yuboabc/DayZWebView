// The media plane and its controls move together when entering fullscreen.
// The original frame stays in the DOM and keeps participating in CSS layout.
class DZWVideoSurface : ScriptedWidgetEventHandler
{
    VideoWidget Movie;
    protected VideoWidget m_Spare;
    protected DZWebVideo m_Player;
    protected Widget m_Frame;
    protected Widget m_Stage;
    protected Widget m_Screen;
    protected Widget m_Matte;
    protected Widget m_PosterHost;
    protected ref DZWImage m_Poster;
    protected Widget m_Play;
    protected Widget m_Expand;
    protected Widget m_Bar;
    protected SliderWidget m_Slider;
    protected TextWidget m_Timer;
    protected CanvasWidget m_Ink;
    protected Widget m_Badge;
    protected TextWidget m_Message;
    protected Widget m_Activity;
    protected bool m_Writing;
    protected bool m_Dragging;
    protected int m_Left;
    protected int m_Top;
    protected int m_W;
    protected int m_H;
    protected int m_DrawW;
    protected int m_DrawH;
    protected int m_Track;
    protected int m_LastTime = -1;
    protected int m_LastTotal = -1;
    protected int m_LastProgress = -1;
    protected int m_LastBuffered = -1;
    protected int m_LastStart = -1;
    protected bool m_LastPlaying;
    protected float m_Phase;
    protected int m_NaturalW;
    protected int m_NaturalH;
    protected float m_SX;
    protected float m_SY;
    protected string m_Fit;
    protected string m_Position;

    protected Widget Box(Widget parent, int sort)
    {
        int flags = WidgetFlags.VISIBLE | WidgetFlags.HEXACTPOS | WidgetFlags.VEXACTPOS | WidgetFlags.HEXACTSIZE | WidgetFlags.VEXACTSIZE | WidgetFlags.CLIPCHILDREN;
        return g_Game.GetWorkspace().CreateWidget(FrameWidgetTypeID, 0, 0, 1, 1, flags, 0xffffffff, sort, parent);
    }

    protected Widget Part(string name, Widget parent, int sort)
    {
        Widget part = g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/" + name + ".layout", parent);
        part.SetSort(sort, false);
        return part;
    }

    void DZWVideoSurface(DZWebVideo player, Widget frame, DZWNode node)
    {
        m_Player = player;
        m_Frame = frame;
        m_NaturalW = node.ImageWidth;
        m_NaturalH = node.ImageHeight;
        m_Stage = Box(frame, 2);
        m_Matte = Part("fill", m_Stage, 0);
        m_Matte.SetColor(0xff05080b);
        // The native decoder needs a visible widget to advance its load.
        // Keep the poster above it until the first play or seek.
        Movie = VideoWidget.Cast(Part("video", m_Stage, 2));
        if (node.ImagePath != "")
        {
            m_PosterHost = Box(m_Stage, 3);
            m_PosterHost.SetFlags(WidgetFlags.IGNOREPOINTER, false);
            m_Poster = new DZWImage(m_PosterHost, 1);
        }
        m_Badge = Part("fill", m_Stage, 4);
        m_Badge.SetColor(0xd5081019);
        m_Message = TextWidget.Cast(Part("text", m_Stage, 5));
        m_Message.SetTextExactSize(16);
        m_Activity = Part("fill", m_Stage, 5);
        m_Activity.SetColor(0xff54d9c1);
        m_Badge.Show(false, false);
        m_Message.Show(false, false);
        m_Activity.Show(false, false);

        if (node.Attr.Contains("controls"))
        {
            m_Stage.SetHandler(this);
            m_Bar = Part("fill", m_Stage, 5);
            m_Bar.SetColor(0xdb080f19);
            m_Timer = TextWidget.Cast(Part("text", m_Stage, 6));
            m_Timer.SetTextExactSize(15);
            m_Ink = CanvasWidget.Cast(Part("canvas", m_Stage, 6));
            m_Play = Part("button", m_Stage, 7);
            m_Play.SetName("DZWVideoPlay");
            m_Expand = Part("button", m_Stage, 9);
            m_Expand.SetName("DZWVideoFullscreen");
            m_Slider = SliderWidget.Cast(Part("video-seek", m_Stage, 8));
            m_Slider.SetMinMax(0, 10000);
            // The native slider handles capture and drag. Draw the track ourselves.
            m_Slider.SetAlpha(0.01);
        }
        else
            m_Stage.SetFlags(WidgetFlags.IGNOREPOINTER, false);
    }

    bool Visible()
    {
        return m_Frame && m_Frame.IsVisibleHierarchy() && m_W > 0 && m_H > 0;
    }

    // Hidden VideoWidgets do not advance their load. Stage the next decoder
    // behind the visible one and swap only when its file is ready.
    VideoWidget Spare()
    {
        if (!m_Spare)
        {
            m_Spare = VideoWidget.Cast(Part("video", m_Stage, 1));
            Place();
            m_Stage.Update();
        }
        return m_Spare;
    }

    void Swap()
    {
        VideoWidget old = Movie;
        Movie = m_Spare;
        m_Spare = old;
        m_Spare.SetSort(1, false);
        Movie.SetSort(2, true);
    }

    void ResetMovies()
    {
        Movie.Unload();
        Movie.Unlink();
        if (m_Spare)
        {
            m_Spare.Unload();
            m_Spare.Unlink();
            m_Spare = null;
        }
        Movie = VideoWidget.Cast(Part("video", m_Stage, 2));
        m_Dragging = false;
        Place();
        m_Stage.Update();
    }

    bool Fullscreen()
    {
        return m_Screen != null;
    }

    void Expand(bool enabled)
    {
        if (enabled == Fullscreen())
            return;
        if (enabled)
        {
            m_Screen = g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/viewport.layout");
            m_Screen.SetSort(999);
            m_Screen.AddChild(m_Stage);
        }
        else
        {
            m_Frame.AddChild(m_Stage);
            m_Screen.Unlink();
            m_Screen = null;
        }
        Place();
        m_Stage.Update();
    }

    void Close()
    {
        if (Movie)
            Movie.Unload();
        if (m_Spare)
            m_Spare.Unload();
        if (m_Stage)
            m_Stage.SetHandler(null);
        if (m_Screen)
            m_Screen.Unlink();
    }

    void Paint(DZWNode node, DZWPaint pose)
    {
        m_Left = Math.Round(node.Box.PL * pose.SX);
        m_Top = Math.Round(node.Box.PT * pose.SY);
        if (m_Poster)
        {
            Rect(m_PosterHost, -m_Left, -m_Top, node.Box.PixelW, node.Box.PixelH);
            m_Poster.Paint(node, false, pose);
        }
        m_W = Math.Max(0, node.Box.PixelW - m_Left - Math.Round(node.Box.PR * pose.SX));
        m_H = Math.Max(0, node.Box.PixelH - m_Top - Math.Round(node.Box.PB * pose.SY));
        m_SX = pose.SX;
        m_SY = pose.SY;
        m_Fit = node.Style.Values.Get("object-fit");
        m_Position = node.Style.Values.Get("object-position");
        m_Stage.SetAlpha(pose.Alpha);
        if (m_Play)
        {
            m_Stage.Enable(!node.Disabled);
            if (node.Style.IgnorePointer)
                m_Stage.SetFlags(WidgetFlags.IGNOREPOINTER, false);
            else
                m_Stage.ClearFlags(WidgetFlags.IGNOREPOINTER, false);
        }
        Place();
    }

    protected void Rect(Widget part, int x, int y, int w, int h)
    {
        part.SetPos(x, y, false);
        part.SetSize(w, h, false);
    }

    protected void Place()
    {
        int x = m_Left;
        int y = m_Top;
        m_DrawW = m_W;
        m_DrawH = m_H;
        string fit = m_Fit;
        string position = m_Position;
        float sx = Math.Max(0.001, m_SX);
        float sy = Math.Max(0.001, m_SY);
        if (m_Screen)
        {
            GetScreenSize(m_DrawW, m_DrawH);
            x = 0;
            y = 0;
            fit = "contain";
            position = "center";
            sx = 1;
            sy = 1;
        }
        Rect(m_Stage, x, y, m_DrawW, m_DrawH);
        Rect(m_Matte, 0, 0, m_DrawW, m_DrawH);
        float w = m_DrawW;
        float h = m_DrawH;
        if (fit != "fill")
        {
            float scale = Math.Min(w / (m_NaturalW * sx), h / (m_NaturalH * sy));
            if (fit == "cover")
                scale = Math.Max(w / (m_NaturalW * sx), h / (m_NaturalH * sy));
            if (fit == "none")
                scale = 1;
            if (fit == "scale-down")
                scale = Math.Min(1, scale);
            w = m_NaturalW * scale * sx;
            h = m_NaturalH * scale * sy;
        }
        float dx, dy;
        DZWImage.Align(position, (m_DrawW - w) / sx, (m_DrawH - h) / sy, dx, dy);
        Rect(Movie, Math.Round(dx * sx), Math.Round(dy * sy), Math.Round(w), Math.Round(h));
        if (m_Spare)
            Rect(m_Spare, Math.Round(dx * sx), Math.Round(dy * sy), Math.Round(w), Math.Round(h));
        Rect(m_Badge, (m_DrawW - 146) / 2, (m_DrawH - 40) / 2, 146, 40);
        Rect(m_Message, (m_DrawW - 118) / 2, (m_DrawH - 40) / 2, 125, 38);
        if (!m_Play)
            return;

        int top = Math.Max(0, m_DrawH - 42);
        int left = 49;
        int timerWidth = 118;
        if (m_Player.GetDuration() >= 3600000)
            timerWidth = 180;
        bool wide = m_DrawW >= 154 + timerWidth;
        if (wide)
            left = 48 + timerWidth;
        m_Track = Math.Max(1, m_DrawW - left - 51);
        Rect(m_Bar, 0, top, m_DrawW, 42);
        Rect(m_Ink, 0, top, m_DrawW, 42);
        Rect(m_Timer, 46, top, timerWidth, 42);
        m_Timer.Show(wide, false);
        Rect(m_Play, 0, 0, m_DrawW, m_DrawH);
        Rect(m_Slider, left, top + 3, m_Track, 36);
        m_Slider.Show(m_DrawW >= 140, false);
        Rect(m_Expand, m_DrawW - 42, top, 42, 42);
        m_Expand.Show(m_DrawW >= 90, false);
        m_LastProgress = -1;
    }

    protected string Clock(int ms)
    {
        int seconds = ms / 1000;
        int minutes = seconds / 60;
        int rest = seconds % 60;
        if (minutes >= 60)
            return (minutes / 60).ToStringLen(2) + ":" + (minutes % 60).ToStringLen(2) + ":" + rest.ToStringLen(2);
        return minutes.ToStringLen(2) + ":" + rest.ToStringLen(2);
    }

    protected void DrawBar(bool playing, int progress, int start, int buffered)
    {
        int white = 0xfff0f6ff;
        m_Ink.Clear();
        if (playing)
        {
            m_Ink.DrawLine(17, 14, 17, 28, 4, white);
            m_Ink.DrawLine(25, 14, 25, 28, 4, white);
        }
        else
        {
            for (int i = 0; i < 14; i++)
            {
                float half = (14 - i) * 0.54;
                m_Ink.DrawLine(16.5 + i, 21 - half, 16.5 + i, 21 + half, 1, white);
            }
        }
        if (m_DrawW >= 140)
        {
            int left = m_DrawW - m_Track - 51;
            m_Ink.DrawLine(left, 21, left + m_Track, 21, 4, 0xff526172);
            if (buffered > start)
                m_Ink.DrawLine(left + start, 21, left + buffered, 21, 4, 0xffa1b6c6);
            if (progress > 0)
                m_Ink.DrawLine(left, 21, left + progress, 21, 4, 0xff54dbc4);
            m_Ink.DrawLine(left + progress, 16, left + progress, 26, 5, white);
        }
        if (m_DrawW < 90)
            return;
        int size = 8;
        int len = 5;
        if (m_Screen)
        {
            size = 3;
            len = -5;
        }
        for (int j = 0; j < 4; j++)
        {
            int ax = (j % 2) * 2 - 1;
            int ay = (j / 2) * 2 - 1;
            int px = m_DrawW - 22 + ax * size;
            int py = 21 + ay * size;
            m_Ink.DrawLine(px, py, px - ax * len, py, 2, white);
            m_Ink.DrawLine(px, py, px, py - ay * len, 2, white);
        }
    }

    void Sync(float dt, bool present, bool playing)
    {
        bool busy = m_Player.IsLoading() || m_Player.IsBuffering();
        bool error = m_Player.GetLastError() != "";
        bool picture = present && m_Player.IsLoaded() && !error;
        if (m_PosterHost && m_PosterHost.IsVisible() != (!picture && !m_Screen))
            m_PosterHost.Show(!picture && !m_Screen);
        if (m_Badge.IsVisible() != (busy || error))
        {
            m_Badge.Show(busy || error);
            m_Message.Show(busy || error);
        }
        if (m_Activity.IsVisible() != busy)
            m_Activity.Show(busy);
        if (error)
            m_Message.SetText("Video unavailable");
        else if (busy)
        {
            float fraction = m_Player.GetDownloadProgress();
            int length = 36;
            int x = 0;
            if (!m_Player.IsStreaming() && fraction > 0 && fraction < 1)
            {
                length = Math.Round(146 * fraction);
                m_Message.SetText("Loading   " + Math.Round(fraction * 100).ToString() + "%");
            }
            else
            {
                m_Phase += dt * 5;
                x = Math.Round(55 + 55 * Math.Sin(m_Phase));
                m_Message.SetText("Buffering ...");
            }
            Rect(m_Activity, (m_DrawW - 146) / 2 + x, (m_DrawH - 40) / 2 + 37, length, 3);
            m_Activity.Update();
        }

        if (!m_Play)
            return;
        int time = m_Player.GetTime();
        int total = m_Player.GetDuration();
        if (m_LastTotal != total && (total >= 3600000 || m_LastTotal >= 3600000))
        {
            Place();
            m_Stage.Update();
        }
        int start;
        int buffered;
        if (total > 0 && m_Player.IsStreaming())
        {
            start = Math.Round(m_Track * (1.0 * time / total));
            buffered = Math.Round(m_Track * (1.0 * m_Player.GetBufferedUntil() / total));
        }
        if (m_Dragging)
            time = Math.Round(total * (m_Slider.GetCurrent() / 10000.0));
        int progress = 0;
        if (total > 0)
            progress = Math.Round(m_Track * (1.0 * time / total));
        if (m_LastTime != time || m_LastTotal != total || m_LastProgress < 0)
        {
            if (m_LastTime < 0 || time / 1000 != m_LastTime / 1000 || m_LastTotal != total || m_LastProgress < 0)
                m_Timer.SetText(Clock(time) + " / " + Clock(total));
            if (!m_Dragging && total > 0)
            {
                m_Writing = true;
                m_Slider.SetCurrent(10000.0 * time / total);
                m_Writing = false;
            }
            m_LastTime = time;
            m_LastTotal = total;
        }
        if (progress != m_LastProgress || playing != m_LastPlaying || m_LastBuffered != buffered || m_LastStart != start)
        {
            DrawBar(playing, progress, start, buffered);
            m_LastBuffered = buffered;
            m_LastStart = start;
            m_LastProgress = progress;
            m_LastPlaying = playing;
        }
    }

    override bool OnClick(Widget w, int x, int y, int button)
    {
        if (button != MouseState.LEFT)
            return false;
        if (w == m_Expand)
            return m_Player.SetFullscreen(!Fullscreen());
        if (w != m_Play)
            return false;
        if (m_LastPlaying)
            m_Player.Pause();
        else
            m_Player.Play();
        return true;
    }

    override bool OnChange(Widget w, int x, int y, bool finished)
    {
        if (w != m_Slider || m_Writing || !m_Player.IsLoaded())
            return false;
        m_Dragging = !finished;
        if (m_Dragging && m_Player.IsStreaming())
            return true;
        return m_Player.Seek(Math.Round(m_Player.GetDuration() * (m_Slider.GetCurrent() / 10000.0)), finished);
    }

    override bool OnKeyDown(Widget w, int x, int y, int key)
    {
        if (key == KeyCode.KC_ESCAPE && m_Screen)
            return m_Player.SetFullscreen(false);
        return false;
    }
}
