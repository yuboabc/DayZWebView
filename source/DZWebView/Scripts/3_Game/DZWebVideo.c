// One handle per HTML element. It survives reflow and virtualized rows.
// Playback and seeking use native DayZ milliseconds.
class DZWebVideo : Managed
{
    protected ref DZWVideoAsset m_Asset;
    protected ref DZWVideoSurface m_Surface;
    protected ref ScriptInvoker m_Events = new ScriptInvoker;
    protected bool m_Loop;
    protected bool m_Preload;
    protected bool m_WantPlay;
    protected bool m_Opening;
    protected bool m_Loaded;
    protected bool m_Buffering;
    protected bool m_Present;
    protected bool m_Ended;
    protected bool m_Visible;
    protected bool m_Captions = true;
    protected int m_Seek = -1;
    protected string m_Error;
    protected ref DZWVideoSlot m_Front;
    protected ref DZWVideoSlot m_Back;
    protected int m_Target = -1;
    protected bool m_PreloadSeek = true;
    protected bool m_Seeking;
    protected bool m_Started;
    protected bool m_Stopped;

    static bool IsMP4(string path)
    {
        int q = path.IndexOf("?");
        if (q >= 0)
            path = path.Substring(0, q);
        path.ToLower();
        return path.Length() > 4 && path.LastIndexOf(".mp4") == path.Length() - 4;
    }

    string SelectSource(string folder, string src, DZWRemoteResources remote, bool autoplay)
    {
        DZWVideoAsset selected;
        if (remote)
        {
            selected = remote.Video(folder, src);
            if (!selected)
                return "Expected a declared same-origin MP4 with a video revision: " + src;
        }
        else
        {
            string path = DZWSource.Resolve(folder, src);
            if (!IsMP4(path) || path.Contains("?") || (path.Contains(":") && path.IndexOf("$profile:") != 0))
                return "Expected a local MP4 path: " + src;
            selected = new DZWVideoAsset(path);
        }

        if (m_Surface)
        {
            m_Surface.ResetMovies();
            ResetStream();
            g_Game.GetCallQueue(CALL_CATEGORY_GUI).Remove(Deliver);
        }
        m_Asset = selected;
        m_WantPlay = autoplay;
        m_Seek = -1;
        m_Loaded = false;
        m_Opening = false;
        m_Present = false;
        m_Buffering = false;
        m_Ended = false;
        m_Error = "";
        return "";
    }

    string Configure(DZWNode node, string folder, DZWRemoteResources remote)
    {
        if (node.Attr.Contains("poster"))
        {
            node.ImagePath = DZWSource.ResolveImage(folder, node.Attr.Get("poster"), remote);
            if (node.ImagePath == "")
                return "Invalid or undeclared video poster";
        }

        // VideoWidget does not expose decoded width and height.
        node.ImageWidth = 640;
        node.ImageHeight = 360;
        if (node.Attr.Contains("width"))
            node.ImageWidth = DZWebCanvas.Dimension(node.Attr.Get("width"));
        if (node.Attr.Contains("height"))
            node.ImageHeight = DZWebCanvas.Dimension(node.Attr.Get("height"));
        if (node.ImageWidth <= 0 || node.ImageHeight <= 0)
            return "Video width and height must be positive integers. Use CSS for display units.";
        if (!node.Attr.Contains("width"))
            node.ImageWidth = Math.Max(1, Math.Round(node.ImageHeight * 16.0 / 9));
        if (!node.Attr.Contains("height"))
            node.ImageHeight = Math.Max(1, Math.Round(node.ImageWidth * 9.0 / 16));

        m_Loop = node.Attr.Contains("loop");
        m_Preload = node.Attr.Get("preload") != "none";
        return SelectSource(folder, node.Attr.Get("src"), remote, node.Attr.Contains("autoplay"));
    }

    ScriptInvoker GetOnEvent()
    {
        return m_Events;
    }

    // Run host code outside native video callbacks and outside the layout pass.
    protected void Notify(string name)
    {
        g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(Deliver, name);
    }

    protected void Deliver(string name)
    {
        if (m_Asset)
            m_Events.Invoke(this, name);
    }

    protected void Loaded()
    {
        m_Opening = false;
        m_Loaded = true;
        m_Asset.Accept();
        Notify("loaded");
    }

    protected void Playing()
    {
        m_Ended = false;
        m_Present = true;
        Notify("play");
    }

    protected void Paused() { Notify("pause"); }
    protected void Stopped() { Notify("stop"); }
    protected void Seeked() { Notify("seeked"); }

    protected void Ended()
    {
        // DayZ 1.30 reports ON_END on every frame while FINISHED.
        if (m_Ended)
            return;
        m_Ended = true;
        if (!m_Loop)
            m_WantPlay = false;
        Notify("ended");
    }

    protected void Buffering()
    {
        m_Buffering = true;
        Notify("waiting");
    }

    protected void Buffered()
    {
        m_Buffering = false;
        Notify("canplay");
    }

    protected void Failed()
    {
        if (m_Error != "")
            return;
        m_Error = m_Asset.Error;
        if (m_Target >= 0 && m_Asset.FailedPart == m_Target)
            m_Error = m_Asset.PartError;
        if (m_Error == "")
            m_Error = "DayZ could not open or decode this MP4";
        m_Buffering = false;
        m_Opening = false;
        m_Loaded = false;
        m_Present = false;
        m_WantPlay = false;
        Notify("error");
    }

    protected void Open()
    {
        VideoWidget movie = m_Surface.Movie;
        movie.SetCallback(VideoCallback.ON_LOAD, Loaded);
        movie.SetCallback(VideoCallback.ON_PLAY, Playing);
        movie.SetCallback(VideoCallback.ON_PAUSE, Paused);
        movie.SetCallback(VideoCallback.ON_STOP, Stopped);
        movie.SetCallback(VideoCallback.ON_END, Ended);
        movie.SetCallback(VideoCallback.ON_SEEK, Seeked);
        movie.SetCallback(VideoCallback.ON_BUFFERING_START, Buffering);
        movie.SetCallback(VideoCallback.ON_BUFFERING_END, Buffered);
        movie.SetCallback(VideoCallback.ON_ERROR, Failed);
        if (!m_Captions)
            movie.DisableSubtitles(true);
        m_Opening = true;
        // Load's startTime was ignored on the Windows client. Apply any
        // queued position through SetTime once ON_LOAD has fired.
        movie.Load(m_Asset.Path, m_Loop);
        if (m_WantPlay && m_Error == "")
            movie.Play();
    }

    protected void ResetStream()
    {
        m_Front = null;
        m_Back = null;
        m_Target = -1;
        m_Seeking = false;
        m_Started = false;
        m_Stopped = false;
    }

    protected int PartAt(int ms)
    {
        if (ms >= m_Asset.Duration)
            return m_Asset.Count - 1;
        return ms / m_Asset.SegmentMs;
    }

    protected int NextPart()
    {
        if (m_Front.Number + 1 < m_Asset.Count)
            return m_Front.Number + 1;
        if (m_Loop)
            return 0;
        return -1;
    }

    protected bool Prepare(DZWVideoSlot slot, int number, bool ahead)
    {
        if (slot.Number != number)
        {
            string path = m_Asset.Require(number, ahead, this);
            if (path == "")
            {
                if (!ahead && m_Asset.FailedPart == number)
                    Failed();
                return false;
            }
            slot.Open(number, path);
        }
        if (slot.Error)
        {
            if (!ahead)
                Failed();
            return false;
        }
        if (!slot.Ready)
            return false;
        if (!slot.Accepted)
        {
            m_Asset.Accept(number);
            slot.Accepted = true;
        }
        return true;
    }

    protected void ActivatePart()
    {
        DZWVideoSlot slot = m_Front;
        if (m_Loaded && m_Front.Number != m_Target)
        {
            if (!m_Back)
                m_Back = new DZWVideoSlot(m_Surface.Spare());
            slot = m_Back;
        }
        if (!Prepare(slot, m_Target, false))
        {
            if (m_Loaded && !m_Buffering && m_Error == "")
                Buffering();
            return;
        }

        bool changed = !m_Loaded || slot == m_Back;
        if (slot == m_Back)
        {
            m_Back = m_Front;
            m_Front = slot;
            m_Surface.Swap();
            m_Back.Clear();
        }
        m_Target = -1;
        if (!m_Loaded)
        {
            m_Loaded = true;
            m_Opening = false;
            Notify("loaded");
        }
        if (m_Seek >= 0)
        {
            int offset = m_Seek - m_Front.Number * m_Asset.SegmentMs;
            if (offset > 0 || !changed)
                m_Front.Seek(offset, m_PreloadSeek);
            m_Seek = -1;
            m_Seeking = true;
            m_Present = true;
        }
        if (m_Buffering)
            Buffered();
        if (m_WantPlay)
            m_Front.Movie.Play();
    }

    protected void TickStream()
    {
        if (m_Stopped)
            return;
        if (!m_Front)
        {
            m_Opening = true;
            m_Front = new DZWVideoSlot(m_Surface.Movie);
            m_Target = 0;
        }
        if (m_Seek >= 0)
        {
            if (m_Seek > m_Asset.Duration)
                m_Seek = m_Asset.Duration;
            m_Target = PartAt(m_Seek);
        }
        if (m_Target >= 0)
        {
            ActivatePart();
            return;
        }
        if (m_Front.Error)
        {
            Failed();
            return;
        }
        if (m_Seeking && !m_Front.Seeking)
        {
            m_Seeking = false;
            Seeked();
        }
        if (m_Front.Buffering != m_Buffering)
        {
            if (m_Front.Buffering)
                Buffering();
            else
                Buffered();
        }
        if (m_WantPlay && !m_Started && m_Front.Movie.IsPlaying())
        {
            m_Started = true;
            Playing();
        }
        if (!m_WantPlay || m_Seeking)
            return;
        int next = NextPart();
        if (m_Front.Movie.GetState() == VideoState.FINISHED)
        {
            if (next < 0)
            {
                m_Started = false;
                Ended();
                return;
            }
            m_Target = next;
            ActivatePart();
            return;
        }
        if (next >= 0)
        {
            if (!m_Back)
                m_Back = new DZWVideoSlot(m_Surface.Spare());
            if (m_Back.Number != next || !m_Back.Accepted)
                Prepare(m_Back, next, true);
        }
    }

    void Paint(Widget frame, DZWNode node, DZWPaint pose)
    {
        if (!m_Surface)
            m_Surface = new DZWVideoSurface(this, frame, node);
        m_Surface.Paint(node, pose);
    }

    void Tick(float dt)
    {
        if (!m_Surface || !m_Asset)
            return;
        if (!m_Surface.Visible())
        {
            if (m_Visible)
                Hide();
            return;
        }

        if (!m_Visible)
        {
            m_Visible = true;
            if (m_WantPlay && (m_Loaded || m_Opening) && m_Target < 0 && m_Seek < 0)
                m_Surface.Movie.Play();
        }
        bool requested = m_Preload || m_WantPlay || m_Seek >= 0;
        if (!m_Loaded && !m_Opening && m_Error == "" && requested)
        {
            if (!m_Asset.Started)
                m_Asset.Start();
            if (m_Asset.Error != "")
                Failed();
            else if (m_Asset.Ready && !IsStreaming())
                Open();
        }
        if (IsStreaming() && m_Error == "" && (requested || m_Opening || m_Loaded))
            TickStream();
        else if (m_Loaded && m_Seek >= 0)
            Seek(m_Seek);
        m_Surface.Sync(dt, m_Present, m_WantPlay);
    }

    void Hide()
    {
        if (!m_Surface)
            return;
        m_Visible = false;
        if (m_Surface.Fullscreen())
            m_Surface.Expand(false);
        if (m_Surface.Movie.IsPlaying() || (m_Opening && m_WantPlay))
            m_Surface.Movie.Pause();
    }

    void Release()
    {
        if (!m_Surface)
            return;
        if (m_Loaded && m_Present)
            m_Seek = GetTime();
        m_Surface.Close();
        ResetStream();
        m_Surface = null;
        m_Loaded = false;
        m_Opening = false;
        m_Buffering = false;
        m_Visible = false;
        if (g_Game)
            g_Game.GetCallQueue(CALL_CATEGORY_GUI).Remove(Deliver);
    }

    void Dispose()
    {
        Release();
        m_Events.Clear();
        m_Asset = null;
    }

    bool Play()
    {
        if (!m_Asset || m_Error != "")
            return false;
        m_WantPlay = true;
        if (IsStreaming())
        {
            if (m_Stopped || m_Ended)
                return Seek(0);
            if (m_Loaded && m_Visible && m_Target < 0 && m_Seek < 0)
                m_Surface.Movie.Play();
            return true;
        }
        if (m_Surface && m_Visible && (m_Loaded || m_Opening))
        {
            if (GetState() == VideoState.FINISHED)
                Seek(0);
            m_Surface.Movie.Play();
        }
        return true;
    }

    void Pause()
    {
        m_WantPlay = false;
        if (m_Started)
        {
            m_Started = false;
            Paused();
        }
        if (m_Surface && (m_Loaded || m_Opening))
            m_Surface.Movie.Pause();
    }

    void Stop()
    {
        m_WantPlay = false;
        m_Present = false;
        m_Seek = -1;
        if (IsStreaming())
        {
            m_Target = -1;
            m_Started = false;
            m_Seeking = false;
            m_Ended = false;
            m_Stopped = true;
            m_Buffering = false;
            m_Opening = false;
            Stopped();
        }
        if (m_Surface && (m_Loaded || m_Opening))
            m_Surface.Movie.Stop();
    }

    bool Seek(int milliseconds, bool preload = true)
    {
        if (!m_Asset || milliseconds < 0 || m_Error != "")
            return false;
        if (IsStreaming())
        {
            m_Stopped = false;
            m_Ended = false;
            m_Seek = milliseconds;
            m_PreloadSeek = preload;
            if (m_Loaded && PartAt(milliseconds) != m_Front.Number && m_Front.Movie.IsPlaying())
                m_Front.Movie.Pause();
            return true;
        }
        if (!m_Loaded)
        {
            m_Seek = milliseconds;
            return true;
        }

        m_Seek = -1;
        m_Present = true;
        m_Surface.Movie.SetTime(Math.Min(GetDuration(), milliseconds), preload);
        return true;
    }

    void SetLooping(bool looping)
    {
        m_Loop = looping;
        if (!IsStreaming() && m_Surface && (m_Opening || m_Loaded))
            m_Surface.Movie.SetLooping(looping);
    }

    bool IsLooping() { return m_Loop; }

    void SetSubtitles(bool enabled)
    {
        m_Captions = enabled;
        if (m_Surface)
            m_Surface.Movie.DisableSubtitles(!enabled);
    }

    bool SetFullscreen(bool enabled)
    {
        if (!m_Surface || (enabled && !m_Surface.Visible()))
            return false;
        m_Surface.Expand(enabled);
        return true;
    }

    bool IsFullscreen() { return m_Surface && m_Surface.Fullscreen(); }
    bool IsPlaying() { return m_Visible && m_Surface && m_Surface.Movie && m_Surface.Movie.IsPlaying(); }
    bool IsBuffering() { return m_Buffering; }
    bool IsLoaded() { return m_Loaded; }
    bool IsStreaming() { return m_Asset && m_Asset.Count > 0; }
    string GetLastError() { return m_Error; }

    bool IsLoading()
    {
        return m_Asset && m_Asset.Started && (m_Preload || m_WantPlay || m_Opening || m_Seek >= 0) && !m_Loaded && !m_Stopped && m_Error == "";
    }

    float GetDownloadProgress()
    {
        if (!m_Asset)
            return 0;
        return m_Asset.Progress();
    }

    int GetBufferedUntil()
    {
        if (IsStreaming())
        {
            int now = GetTime();
            return Math.Max(now, m_Asset.BufferedUntil(PartAt(now)));
        }
        return GetDuration();
    }

    int GetTime()
    {
        if (IsStreaming())
        {
            if (m_Stopped)
                return 0;
            if (m_Seek >= 0)
                return Math.Min(m_Seek, m_Asset.Duration);
            if (!m_Loaded)
                return 0;
            if (m_Ended)
                return m_Asset.Duration;
            int base = m_Front.Number * m_Asset.SegmentMs;
            int elapsed = Math.Min(m_Asset.SegmentMs, m_Front.Movie.GetTime());
            return base + Math.Min(elapsed, m_Asset.Duration - base);
        }
        if (!m_Loaded)
            return Math.Max(0, m_Seek);
        return m_Surface.Movie.GetTime();
    }

    int GetDuration()
    {
        if (IsStreaming())
            return m_Asset.Duration;
        if (!m_Loaded)
            return 0;
        return m_Surface.Movie.GetTotalTime();
    }

    VideoState GetState()
    {
        if (!m_Surface || !m_Loaded)
            return VideoState.NONE;
        if (IsStreaming())
        {
            if (m_Ended)
                return VideoState.FINISHED;
            if (m_Stopped)
                return VideoState.STOPPED;
            if (!m_Visible || !m_WantPlay)
                return VideoState.PAUSED;
            return VideoState.PLAYING;
        }
        VideoState state = m_Surface.Movie.GetState();
        // Hidden widgets freeze before native pause events are dispatched.
        if (!m_Visible && state == VideoState.PLAYING)
            return VideoState.PAUSED;
        return state;
    }
}
