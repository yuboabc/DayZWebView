// Every action has one typed argument. No code from markup is evaluated.
class DZWebEvent
{
    string Type;
    string Action;
    string Id;
    string Value;
    string Argument;
    bool Checked;
    bool HasMapPosition;
    vector MapPosition;
    bool HasCanvasPosition;
    vector CanvasPosition;
}

class DZWebView extends ScriptedWidgetEventHandler
{
    protected Widget m_Viewport;
    protected ref DZWLayout m_Layout;
    protected ref DZWDocument m_Page;
    protected ref map<string, string> m_HostData = new map<string, string>;
    protected ref map<string, string> m_Data;
    protected ref map<string, ref ScriptCaller> m_Actions = new map<string, ref ScriptCaller>;
    protected ref DZWPageRequest m_Request;
    protected ref ScriptInvoker m_OnURLLoaded = new ScriptInvoker;
    protected DZWNode m_Hover;
    protected DZWNode m_Pressed;
    protected DZWNode m_Focused;
    protected Widget m_LastFocus;
    protected DZWNode m_Drag;
    protected int m_StartMouseY;
    protected float m_StartScroll;
#ifndef SERVER
    protected float m_PlayerUpdate;
    protected int m_StartMouseX;
    protected float m_StartYaw;
#endif
    protected string m_Error;
    protected bool m_Queued;
    protected bool m_NewPage;
    protected bool m_Painting;

    void DZWebView(Widget parent)
    {
        m_Data = m_HostData;
        m_Viewport = g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/viewport.layout", parent);
        m_Viewport.SetHandler(this);
        m_Layout = new DZWLayout(m_Viewport);
        g_Game.GetUpdateQueue(CALL_CATEGORY_GUI).Insert(CheckViewport);
    }

    void ~DZWebView()
    {
        Destroy();
    }

    void Destroy()
    {
        DisposeVideos();
        if (g_Game && m_Viewport)
            g_Game.GetUpdateQueue(CALL_CATEGORY_GUI).Remove(CheckViewport);

        m_Focused = null;
        m_LastFocus = null;
        StopDrag();
        CancelLoad();
        m_OnURLLoaded.Clear();
        if (m_Queued && g_Game)
            g_Game.GetCallQueue(CALL_CATEGORY_GUI).Remove(Flush);

        m_Queued = false;
        m_Hover = null;
        m_Pressed = null;
        m_Actions.Clear();
        if (m_Viewport)
        {
            m_Viewport.SetHandler(null);
            m_Viewport.Unlink();
            m_Viewport = null;
        }

        m_Page = null;
        m_Layout = null;
    }

    string GetLastError()
    {
        return m_Error;
    }

    Widget GetRoot()
    {
        return m_Viewport;
    }

    void Show(bool visible = true)
    {
        if (!visible)
        {
            Blur();
            StopDrag();
            Hover(null);
            Press(null);
        }

        if (!visible && m_Page)
        {
            foreach (DZWNode movie : m_Page.Videos)
                movie.VideoView.Hide();
        }
        m_Viewport.Show(visible);
        if (visible)
            Refresh();
#ifndef SERVER
        if (m_Page)
            SyncPlayerPreviews(visible);
#endif
    }

#ifndef SERVER
    protected void SyncPlayerPreviews(bool visible)
    {
        m_PlayerUpdate = 0.2;
        foreach (DZWNode node : m_Page.PlayerPreviews)
        {
            if (!node.Visual)
                continue;
            if (visible)
                node.Visual.PlayerView.Sync(node);
            else
                node.Visual.PlayerView.Clear();
        }
    }
#endif

    bool LoadFile(string path)
    {
        CancelLoad();
        string html;
        if (!DZWSource.Read(path, html))
        {
            m_Error = "Cannot read " + path;
            return false;
        }

        return Install(html, "", true, DZWSource.Directory(path));
    }

    bool LoadHTML(string html, string css = "")
    {
        CancelLoad();
        return Install(html, css, false, "");
    }

    ScriptInvoker GetOnURLLoaded()
    {
        return m_OnURLLoaded;
    }

    bool IsLoading()
    {
        return m_Request != null;
    }

    bool IsAnimating()
    {
        return m_Request || (m_Page && m_Page.Animated.Count() > 0);
    }

    // Detach this view only. RestContext.reset() could cancel other mods' work.
    void CancelLoad()
    {
        if (m_Request)
        {
            m_Request.Cancel();
            m_Request = null;
        }
    }

    // True means the request was accepted. GetOnURLLoaded reports completion.
    bool LoadURL(string url)
    {
        CancelLoad();
        m_Error = "";
        if (url.IndexOf("https://") != 0 && url.IndexOf("http://") != 0)
        {
            m_Error = "Expected an absolute HTTP or HTTPS URL";
            return false;
        }

        int host = url.IndexOf("://") + 3;
        int fragment = url.IndexOfFrom(host, "#");
        if (fragment >= 0)
            url = url.Substring(0, fragment);

        int split = url.IndexOfFrom(host, "/");
        int query = url.IndexOfFrom(host, "?");
        if (query >= 0 && (split < 0 || query < split))
            split = query;
        if (split < 0)
            split = url.Length();

        if (split == host)
        {
            m_Error = "Missing URL host";
            return false;
        }

        string origin = url.Substring(0, split) + "/";
        if (split < url.Length() && url.Get(split) == "/")
            split++;

        string path = url.Substring(split, url.Length() - split);
        m_Request = new DZWPageRequest;
        bool samePage = m_Page && m_Page.Remote && m_Page.Remote.URL == origin + path;
        if (!m_Request.Start(this, origin, path, m_HostData, samePage))
        {
            CancelLoad();
            m_Error = "Cannot start REST request";
            return false;
        }

        m_Request.Loading = new DZWLoading(m_Viewport, m_Page != null);
        return true;
    }

    void FinishRequest(DZWPageRequest request, string error)
    {
        if (request != m_Request)
            return;

        DZWDocument page = request.Page;
        CancelLoad();
        m_Error = error;
        if (error == "")
        {
            m_Data = page.BindRemote(m_HostData);
            Display(page);
        }

        m_OnURLLoaded.Invoke(error == "", error);
    }

    protected bool Install(string html, string css, bool allowLinks, string folder)
    {
        DZWDocument page = new DZWDocument;
        DZWHTMLParser parser = new DZWHTMLParser;
        if (!parser.Parse(page, html, css, m_HostData, allowLinks, folder))
        {
            m_Error = page.Error;
            return false;
        }

        m_Data = m_HostData;
        Display(page);
        return true;
    }

    protected void Display(DZWDocument page)
    {
        DisposeVideos();
        m_Error = "";
        StopDrag();
        m_Hover = null;
        m_Pressed = null;
        m_Focused = null;
        m_LastFocus = null;
        if (m_Page && m_Page.Root.Visual)
            m_Page.Root.Visual.Frame.Unlink();

        m_Page = page;
        m_NewPage = true;
        Refresh();
    }

    // Multiple bindings, class changes and pointer events share one GUI pass.
    protected void Invalidate()
    {
        if (m_Queued)
            return;

        m_Queued = true;
        g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(Flush);
    }

    void Refresh()
    {
        if (m_Queued)
            g_Game.GetCallQueue(CALL_CATEGORY_GUI).Remove(Flush);

        Flush();
    }

    protected void Flush()
    {
        m_Queued = false;
        if (!m_Page || !m_Viewport)
            return;

        float w;
        float h;
        m_Viewport.GetScreenSize(w, h);
        w = Math.Floor(w);
        h = Math.Floor(h);
        if (w <= 0 || h <= 0)
            return;

        // DayZ truncates clip rectangles but rounds canvas positions. Align
        // the viewport once, including when its host is centered by percentage.
        float x;
        float y;
        m_Viewport.GetParent().GetScreenPos(x, y);
        m_Viewport.SetPos(Math.Floor(x) - x, Math.Floor(y) - y, false);

        bool resized = m_NewPage || w != m_Layout.Units.Width || h != m_Layout.Units.Height;
        // Flush still commits the native viewport position on clean pages.
        // Bindings, DOM edits and CSS changes mark the path to the root.
        if (!resized && !m_Page.Root.Box.LayoutDirty && !m_Page.Root.Box.VisitChildren && !m_Page.Root.Box.PaintDirty)
        {
            m_Viewport.Update();
            return;
        }
        m_NewPage = false;
        m_Painting = true;
        m_Layout.Reflow(m_Page, w, h, resized);
        if (resized)
            m_Page.Animated.Clear();

        DZWVisual.Render(m_Page.Root, m_Viewport, m_Page, resized);
        if (m_Page.Layers)
            m_Page.Layers.Apply();
        m_Viewport.Update();
        m_Painting = false;
    }

    // Relative widgets can retain size 1x1 while the parent resizes. In that
    // case DayZ does not dispatch OnResize. Compare physical size on GUI ticks.
    protected void CheckViewport(float timeslice)
    {
#ifndef SERVER
        if (m_Page && m_Page.Videos.Count())
        {
            foreach (DZWNode movie : m_Page.Videos)
                movie.VideoView.Tick(timeslice);
        }
#endif
        if (!m_Viewport || !m_Viewport.IsVisibleHierarchy())
            return;
        if (m_Request && m_Request.Loading)
            m_Request.Loading.Tick(timeslice);
        if (!m_Page)
            return;

        float w, h;
        m_Viewport.GetScreenSize(w, h);
        if (!m_Queued && w > 0 && h > 0 && (m_NewPage || Math.Floor(w) != m_Layout.Units.Width || Math.Floor(h) != m_Layout.Units.Height))
            Invalidate();

        if (m_Page.HasInputs)
            CheckFocus();

#ifndef SERVER
        foreach (DZWNode mapNode : m_Page.Maps)
            mapNode.MapView.Tick();

        // Use the existing GUI tick and keep inventory work off the layout path.
        if (m_Page.PlayerPreviews.Count())
        {
            m_PlayerUpdate -= timeslice;
            if (m_PlayerUpdate <= 0)
                SyncPlayerPreviews(true);
        }
#endif

        if (m_Page.Animated.Count() > 0)
        {
            m_Painting = true;
            for (int i = m_Page.Animated.Count() - 1; i >= 0; i--)
            {
                DZWNode node = m_Page.Animated[i];
                if (!node || !node.Visual || !node.Visual.Tick(node, timeslice))
                    m_Page.Animated.Remove(i);
            }

            m_Viewport.Update();
            m_Painting = false;
        }
    }

    protected DZWNode Find(string id)
    {
        if (!m_Page)
            return null;

        return m_Page.IDs.Get(id);
    }

    Widget GetWidgetById(string id)
    {
        DZWNode node = Find(id);
        if (!node || !node.Visual)
            return null;

        return node.Visual.Frame;
    }

    protected DZWNode FindLayer(string id)
    {
        if (m_Queued)
            Refresh();
        DZWNode node = Find(id);
        if (!node || !node.Visual || !node.Visual.Layer || !node.Visual.Layer.Fixed || !node.Visual.Layer.Stack)
            return null;

        return node;
    }

    // Raise within one z-index without touching the DOM or the stylesheet.
    bool BringLayerToFront(string id)
    {
        DZWNode node = FindLayer(id);
        if (!node || node.Visual.Layer.Order < 0)
            return false;
        if (m_Page.Layers.Raise(node.Visual.Layer))
            m_Page.Root.Visual.Frame.Update();
        return true;
    }

    // Layout stays untouched while a tooltip follows the pointer. Coordinates
    // are in physical pixels relative to this view, not the game window.
    bool MoveLayer(string id, float x, float y, bool constrain = true)
    {
        DZWNode node = FindLayer(id);
        if (!node)
            return false;

        DZWLayer layer = node.Visual.Layer;
        if (layer.Placed && layer.X == x && layer.Y == y && layer.Constrain == constrain)
            return true;

        layer.X = x;
        layer.Y = y;
        layer.Constrain = constrain;
        layer.Placed = true;
        node.Visual.MoveSticky(node, true);
        return true;
    }

    // Place once when opening a menu. No anchor polling during GUI ticks.
    bool PlaceLayerAt(string id, string anchorId, float gap = 4)
    {
        if (m_Queued)
            Refresh();
        Widget anchor = GetWidgetById(anchorId);
        Widget panel = GetWidgetById(id);
        if (!anchor || !panel || !anchor.IsVisibleHierarchy() || !panel.IsVisibleHierarchy())
            return false;

        float x, y, w, h, left, top, width, height;
        anchor.GetScreenPos(x, y);
        anchor.GetScreenSize(w, h);
        m_Viewport.GetScreenPos(left, top);
        panel.GetScreenSize(width, height);
        float above = y - top - gap;
        float below = y - top + h + gap;
        float remaining = m_Layout.Units.Height - below;
        if (height > remaining && above > remaining)
            below = above - height;

        return MoveLayer(id, x - left, below);
    }

    bool ResetLayerPosition(string id)
    {
        DZWNode node = FindLayer(id);
        if (!node)
            return false;

        if (node.Visual.Layer.Placed)
        {
            node.Visual.Layer.Placed = false;
            node.Visual.MoveSticky(node, true);
        }
        return true;
    }

    DZWebCanvas GetCanvas(string id)
    {
        DZWNode node = Find(id);
        if (!node)
            return null;

        return node.CanvasView;
    }

    DZWebVideo GetVideo(string id)
    {
        DZWNode node = Find(id);
        if (!node)
            return null;
        return node.VideoView;
    }

    // Unload before the native parent is unlinked, including fullscreen videos.
    protected void DisposeVideos(DZWNode subtree = null)
    {
        if (!m_Page)
            return;
        foreach (DZWNode movie : m_Page.Videos)
        {
            if (!subtree || subtree.ContainsNode(movie))
                movie.VideoView.Dispose();
        }
    }

    protected void MatchIDs(DZWNode node, array<ref DZWRule> rules, array<string> result)
    {
        if (node.Id != "")
        {
            foreach (DZWRule rule : rules)
            {
                if (rule.Matches(node, rule.Parts.Count() - 1))
                {
                    result.Insert(node.Id);
                    break;
                }
            }
        }

        foreach (DZWNode child : node.Children)
            MatchIDs(child, rules, result);
    }

    // Return stable public IDs, without exposing mutable layout internals.
    array<string> QueryIDs(string selector)
    {
        array<string> result = new array<string>;
        if (!m_Page)
            return result;

        array<ref DZWRule> rules = new array<ref DZWRule>;
        array<string> selectors = new array<string>;
        DZWSource.SplitCSS(selector, ",", selectors);
        foreach (string part : selectors)
        {
            DZWRule rule = new DZWRule;
            if (!rule.Compile(part))
                return result;

            rules.Insert(rule);
        }

        MatchIDs(m_Page.Root, rules, result);

        return result;
    }

    string GetAttribute(string id, string name)
    {
        DZWNode node = Find(id);
        if (!node)
            return "";

        name.ToLower();
        return node.Attr.Get(name);
    }

    // Local <item-preview> elements accept a class name or "" to clear.
    bool SetItemPreview(string id, string kind, float yaw = 0)
    {
        DZWNode node = Find(id);
        if (!node || node.Tag != "item-preview" || m_Page.Remote)
            return false;

        string angle = yaw.ToString();
        if (node.Attr.Get("data-item") == kind && node.Attr.Get("data-yaw") == angle)
            return true;

        node.Attr.Set("data-item", kind);
        node.Attr.Set("data-yaw", angle);
        node.Changed(true);
        Invalidate();
        return true;
    }

    // A bare <player-preview> follows the local survivor. An explicit binding
    // is a weak reference, so a despawned target never falls back to self.
    bool SetPlayerPreview(string id, DayZPlayer player, float yaw = 0, float zoom = 1)
    {
        DZWNode node = Find(id);
        if (!node || node.Tag != "player-preview" || m_Page.Remote)
            return false;

        string source = "none";
        if (player)
            source = "bound";

        string angle = yaw.ToString();
        string scale = zoom.ToString();
        if (node.PreviewPlayer == player && node.Attr.Get("data-player") == source && node.Attr.Get("data-yaw") == angle && node.Attr.Get("data-zoom") == scale)
            return true;

        node.PreviewPlayer = player;
        node.Attr.Set("data-player", source);
        node.Attr.Set("data-yaw", angle);
        node.Attr.Set("data-zoom", scale);
        node.Changed(true);
        Invalidate();
        return true;
    }

    bool SetMapView(string id, vector center, float scale = 0.33)
    {
        DZWNode node = Find(id);
        if (!node || !node.MapView || scale <= 0 || scale > 1)
            return false;

        // Apply even when the attributes are unchanged. The user may have
        // moved the map since the last programmatic view change.
        node.MapView.SetScale(scale);
        node.MapView.SetCenter(center);
        node.Attr.Set("data-center", center.ToString(false));
        node.Attr.Set("data-scale", scale.ToString());
        node.Changed(true);
        Invalidate();
        return true;
    }

    bool AddMapMarker(string id, vector position, string label = "", int color = 0xffe34c39, string icon = "")
    {
        DZWNode node = Find(id);
        if (!node || !node.MapView)
            return false;

        node.MapView.AddMarker(position, label, color, icon);
        return true;
    }

    bool ClearMapMarkers(string id)
    {
        DZWNode node = Find(id);
        if (!node || !node.MapView)
            return false;

        node.MapView.ClearMarkers();
        return true;
    }

#ifndef SERVER
    MapWidget GetMapWidget(string id)
    {
        if (m_Queued)
            Refresh();
        DZWNode node = Find(id);
        if (!node || !node.MapView)
            return null;

        return node.MapView.Control;
    }

    bool RefreshPlayerPreview(string id)
    {
        if (m_Queued)
            Refresh();
        DZWNode node = Find(id);
        if (!node || !node.Visual || !node.Visual.PlayerView)
            return false;

        node.Visual.PlayerView.Sync(node, true);
        return node.Visual.PlayerView.Preview != null;
    }

    PlayerPreviewWidget GetPlayerPreviewWidget(string id)
    {
        if (m_Queued)
            Refresh();
        DZWNode node = Find(id);
        if (!node || !node.Visual || !node.Visual.PlayerView)
            return null;

        return node.Visual.PlayerView.Preview;
    }
#endif

    // Keep action names, control types and document IDs fixed. Data and
    // accessibility attributes can drive selectors and action arguments.
    bool SetAttribute(string id, string name, string value)
    {
        DZWNode node = Find(id);
        if (!node)
            return false;

        name.ToLower();
        if (name == "style")
            return SetStyle(id, value);
        if (node.Tag == "img" && (name == "src" || name == "data-dayz-src"))
        {
            if (!node.SetImagePath(m_Page.Folder, value, m_Page.Remote))
                return false;

            if (name == "src")
                node.Attr.Remove("data-dayz-src");
        }
        else if (node.VideoView && name == "src")
        {
            if (node.VideoView.SelectSource(m_Page.Folder, value, m_Page.Remote, node.Attr.Contains("autoplay")) != "")
                return false;
        }
        else if (name == "class")
        {
            value = DZWSource.Spaces(value);
            node.Classes = value;
        }
        else if (name == "data-value")
            node.Argument = value;
        else if (name == "data-player" && node.Tag == "player-preview" && value != "bound")
            node.PreviewPlayer = null;
        else if (name == "data-action" || (name.IndexOf("data-") != 0 && name.IndexOf("aria-") != 0 && name != "title"))
            return false;

        if (node.MapView && !node.MapView.Configure(name, value))
            return false;

        node.Attr.Set(name, value);
        node.Changed(true);
        Invalidate();
        return true;
    }

    protected void StructureChanged(DZWNode parent)
    {
        parent.IndexChildren();
        m_Page.IndexTree(m_Page.Root);

        parent.Box.PaintDirty = true;
        parent.Changed(true);
        Invalidate();
        m_Error = "";
    }

    protected void Detach(DZWNode node)
    {
        DisposeVideos(node);
        if (node.ContainsNode(m_Drag))
            StopDrag();
        if (node.ContainsNode(m_Pressed))
            Press(null);
        if (node.ContainsNode(m_Hover))
            Hover(null);
        if (node.ContainsNode(m_Focused))
        {
            SetFocusChain(m_Focused, false);
            m_Focused = null;
            m_LastFocus = null;
        }

        if (node.Visual)
            node.Visual.Frame.Unlink();
    }

    bool RemoveElement(string id)
    {
        DZWNode node = Find(id);
        if (!node)
            return false;

        DZWNode parent = node.Parent;
        Detach(node);
        parent.Children.RemoveOrdered(parent.Children.Find(node));
        StructureChanged(parent);
        return true;
    }

    // Parse and verify the entire fragment before touching the old widgets.
    protected bool InsertFragment(string id, string html, bool append)
    {
        DZWNode parent = Find(id);
        if (!parent || parent.Tag == "input" || parent.IsMedia() || parent.Tag == "br" || parent.Tag == "hr")
        {
            m_Error = "Expected a container: " + id;
            return false;
        }

        DZWDocument part = new DZWDocument;
        part.Remote = m_Page.Remote;
        DZWHTMLParser parser = new DZWHTMLParser;
        if (!parser.Parse(part, html, "", m_Data, false, m_Page.Folder, true))
        {
            m_Error = part.Error;
            return false;
        }

        foreach (string key, DZWNode added : part.IDs)
        {
            DZWNode existing = Find(key);
            if (m_Page.Templates.Contains(key) || (existing && (append || existing == parent || !parent.ContainsNode(existing))))
            {
                m_Error = "Duplicate id: " + key;
                return false;
            }
        }

        if (!append)
        {
            foreach (DZWNode removed : parent.Children)
                Detach(removed);

            parent.Children.Clear();
            parent.Box.ScrollY = 0;
        }
        else if (parent.Text != "" || parent.Binding)
        {
            DZWNode leaf = new DZWNode("#text", parent);
            leaf.Text = parent.Text;
            leaf.Binding = parent.Binding;
        }

        parent.Binding = null;
        parent.Text = "";
        parent.Box.Paragraph = null;
        foreach (DZWNode child : part.Root.Children)
        {
            child.Parent = parent;
            parent.Children.Insert(child);
        }

        StructureChanged(parent);
        return true;
    }

    bool SetInnerHTML(string id, string html)
    {
        return InsertFragment(id, html, false);
    }

    bool AppendHTML(string id, string html)
    {
        return InsertFragment(id, html, true);
    }

    // Only the numeric index becomes part of the markup. All user-provided
    // text goes through SetData, even when it contains tags or quotes.
    bool Repeat(string id, string templateId, int count)
    {
        if (!m_Page || !m_Page.Templates.Contains(templateId) || count < 0)
        {
            m_Error = "Invalid repeat count or template: " + templateId;
            return false;
        }

        string source = m_Page.Templates.Get(templateId);
        array<string> pieces = new array<string>;
        int start = 0;
        int pos = source.IndexOf("$index");
        while (pos >= 0)
        {
            pieces.Insert(DZWSource.Slice(source, start, pos - start));
            start = pos + 6;
            pos = source.IndexOfFrom(start, "$index");
        }

        pieces.Insert(DZWSource.Slice(source, start, source.Length() - start));
        string rows;
        for (int i = 0; i < count; i++)
            rows += string.Join(i.ToString(), pieces);

        return SetInnerHTML(id, rows);
    }

    void SetData(string key, string value)
    {
        if (m_Data.Contains(key) && m_Data.Get(key) == value)
            return;

        m_Data.Set(key, value);
        if (m_Data != m_HostData && key.IndexOf("ui.") != 0)
            m_HostData.Set(key, value);

        if (!m_Page)
            return;

        array<DZWNode> targets = m_Page.Bound.Get(key);
        if (!targets)
            return;

        foreach (DZWNode node : targets)
        {
            bool empty = node.Text == "";
            node.Text = node.Binding.Format(m_Data);
            node.Changed(empty != (node.Text == ""));
        }

        Invalidate();
    }

    string GetText(string id)
    {
        DZWNode node = Find(id);
        if (!node)
            return "";

        return node.TextContent();
    }

    bool SetText(string id, string text)
    {
        DZWNode node = Find(id);
        if (!node || node.Binding || node.Children.Count() > 0 || node.Tag == "input" || node.IsMedia())
            return false;

        if (node.Text == text)
            return true;

        bool empty = node.Text == "";
        node.Text = text;
        node.Changed(empty != (text == ""));
        Invalidate();
        return true;
    }

    string GetValue(string id)
    {
        DZWNode node = Find(id);
        if (!node)
            return "";

        return node.Value;
    }

    bool SetValue(string id, string value)
    {
        DZWNode node = Find(id);
        if (!node || node.Tag != "input")
            return false;

        bool placeholder = (value == "") != (node.Value == "");
        node.Value = value;
        node.Edited = false;
        node.Changed(placeholder);
        Invalidate();
        return true;
    }

    bool IsChecked(string id)
    {
        DZWNode node = Find(id);
        return node && node.Checked;
    }

    bool IsOpen(string id)
    {
        DZWNode node = Find(id);
        return node && node.Tag == "details" && node.Attr.Contains("open");
    }

    protected void ToggleDetails(DZWNode node, bool expanded)
    {
        if (expanded)
        {
            string group = node.Attr.Get("name");
            if (group != "")
            {
                foreach (DZWNode other : m_Page.Details)
                {
                    if (other != node && other.Attr.Get("name") == group && other.Attr.Contains("open"))
                    {
                        other.Attr.Remove("open");
                        other.Changed(true);
                    }
                }
            }

            node.Attr.Set("open", "");
        }
        else
            node.Attr.Remove("open");

        node.Changed(true);
        Invalidate();
    }

    bool SetOpen(string id, bool expanded)
    {
        DZWNode node = Find(id);
        if (!node || node.Tag != "details")
            return false;

        if (node.Attr.Contains("open") != expanded)
            ToggleDetails(node, expanded);

        return true;
    }

    protected void ToggleValue(DZWNode node, bool checked)
    {
        if (checked && node.Radio && node.Attr.Get("name") != "")
        {
            foreach (DZWNode other : m_Page.Toggles)
            {
                if (other != node && other.Radio && other.Checked && other.Form == node.Form && other.Attr.Get("name") == node.Attr.Get("name"))
                {
                    other.Checked = false;
                    other.Changed(true);
                }
            }
        }

        node.Checked = checked;
        node.Changed(true);
        Invalidate();
    }

    bool SetChecked(string id, bool checked)
    {
        DZWNode node = Find(id);
        if (!node || !node.Toggle)
            return false;

        if (checked != node.Checked)
            ToggleValue(node, checked);

        return true;
    }

    protected bool FocusNode(DZWNode node)
    {
        if (!node || node.Disabled || node.Attr.Contains("readonly") || !CanReveal(node))
            return false;

        Reveal(node);
        if (!node.Visual)
            return false;

        Widget control = node.Visual.Control();
        if (!control)
            return false;

        SetFocus(control);
        CheckFocus();
        return GetFocus() == control;
    }

    bool Focus(string id)
    {
        if (m_Queued)
            Refresh();

        return FocusNode(Find(id));
    }

    string GetFocusId()
    {
        if (!m_Focused)
            return "";

        return m_Focused.Id;
    }

    void Blur()
    {
        if (m_Focused)
        {
            SetFocus(null);
            CheckFocus();
        }
    }

    bool FocusNext(bool reverse = false)
    {
        if (!m_Page)
            return false;

        if (m_Queued)
            Refresh();

        array<DZWNode> fields = m_Page.TabOrder;
        int count = fields.Count();
        int index = fields.Find(m_Focused);
        if (reverse && index < 0)
            index = 0;

        for (int i = 0; i < count; i++)
        {
            if (reverse)
                index = (index + count - 1) % count;
            else
                index = (index + 1) % count;

            if (FocusNode(fields[index]))
                return true;
        }

        return false;
    }

    // Repeated names (checkboxes) deliberately produce several values.
    array<string> GetFormValues(string formId, string name)
    {
        array<string> values = new array<string>;
        DZWNode form = Find(formId);
        if (!form || form.Tag != "form")
            return values;

        foreach (DZWNode input : m_Page.Controls)
        {
            if (input.Form != form || input.Disabled || input.Attr.Get("name") != name)
                continue;

            if (!input.Toggle || input.Checked)
                values.Insert(input.Value);
        }

        return values;
    }

    bool ResetForm(string id)
    {
        DZWNode form = Find(id);
        if (!form || form.Tag != "form")
            return false;

        foreach (DZWNode input : m_Page.Controls)
        {
            if (input.Form != form)
                continue;

            if (input.Toggle)
                ToggleValue(input, input.Attr.Contains("checked"));
            else
            {
                input.Value = input.Attr.Get("value");
                input.Edited = false;
                input.Changed(true);
            }
        }

        Invalidate();
        return true;
    }

    bool SetClass(string id, string token, bool enabled)
    {
        DZWNode node = Find(id);
        if (!node || token == "" || token.Contains(" "))
            return false;

        if (node.HasClass(token) == enabled)
            return true;

        string names = " " + node.Classes + " ";
        if (enabled)
            names += token;
        else
            names.Replace(" " + token + " ", " ");

        node.Classes = names.Trim();
        node.Attr.Set("class", node.Classes);
        node.Changed(true);
        Invalidate();
        return true;
    }

    bool SetVisible(string id, bool visible)
    {
        DZWNode node = Find(id);
        if (!node)
            return false;

        if (node.Attr.Contains("hidden") != visible)
            return true;

        if (visible)
            node.Attr.Remove("hidden");
        else
        {
            if (node.ContainsNode(m_Focused))
                Blur();

            node.Attr.Set("hidden", "");
        }

        node.Changed(true);
        Invalidate();
        return true;
    }

    bool SetDisabled(string id, bool disabled)
    {
        DZWNode node = Find(id);
        if (!node)
            return false;

        if (node.Disabled == disabled)
            return true;

        if (disabled && m_Focused == node)
            Blur();

        node.Disabled = disabled;
        if (disabled)
            node.Attr.Set("disabled", "");
        else
            node.Attr.Remove("disabled");

        node.Changed(true);
        Invalidate();
        return true;
    }

    bool SetStyle(string id, string declarations)
    {
        DZWNode node = Find(id);
        if (!node)
            return false;

        array<ref DZWDeclaration> properties = new array<ref DZWDeclaration>;
        if (!m_Page.Sheet.Declarations(declarations, properties))
        {
            m_Error = m_Page.Sheet.Error;
            return false;
        }

        node.InlineStyle = properties;
        node.Attr.Set("style", declarations);
        node.Changed(true);
        m_Error = "";
        Invalidate();
        return true;
    }

    // A blank value removes one inline override and exposes the stylesheet.
    bool SetStyleProperty(string id, string name, string value, bool important = false)
    {
        DZWNode node = Find(id);
        if (!node)
            return false;

        name.TrimInPlace();
        if (name.IndexOf("--") != 0)
            name.ToLower();

        array<string> terms = new array<string>;
        DZWSource.SplitCSS(value, ";", terms);
        if (name == "" || name.Contains(":") || name.Contains(";") || name.Contains(" ") || terms.Count() > 1)
        {
            m_Error = "Expected one CSS property";
            return false;
        }

        string declarations;
        if (node.InlineStyle)
        {
            foreach (DZWDeclaration item : node.InlineStyle)
            {
                if (item.Name == name)
                    continue;

                declarations += item.Name + ": " + item.Raw;
                if (item.Important)
                    declarations += " !important";

                declarations += "; ";
            }
        }

        if (terms.Count())
        {
            declarations += name + ": " + terms[0];
            if (important)
                declarations += " !important";
        }

        return SetStyle(id, declarations);
    }

    protected bool MoveScroll(DZWNode node, float position)
    {
        float next = Math.Clamp(position, 0, node.Box.ScrollMax);
        if (next == node.Box.ScrollY)
            return false;

        node.Box.ScrollY = next;
        if (node.Visual)
        {
            node.Visual.ScrollTo(node);
            if (node.Box.Windowed)
            {
                node.Visual.RenderChildren(node, m_Page, false, true);
                if (m_Page.Layers)
                    m_Page.Layers.Apply(true);
            }

            node.Visual.Frame.Update();
        }

        return true;
    }

    protected void StopDrag()
    {
        if (m_Drag && g_Game)
            g_Game.GetDragQueue().RemoveCalls(this);

        m_Drag = null;
    }

#ifndef SERVER
    // Rotate the native model directly while dragging. Resolve CSS selectors
    // for the resulting data-yaw once, when the mouse button is released.
    void DragPlayerPreview(int mouseX, int mouseY, bool dragging)
    {
        if (!DZWPlayerPreview.Interactive(m_Drag))
        {
            StopDrag();
            return;
        }

        float yaw = m_StartYaw + mouseX - m_StartMouseX;
        m_Drag.Attr.Set("data-yaw", yaw.ToString());
        m_Drag.Visual.PlayerView.Preview.SetModelOrientation(Vector(0, yaw, 0));
        if (!dragging)
        {
            m_Drag.Changed(true);
            m_Drag = null;
            Invalidate();
        }
    }
#endif

    // DragQueue supplies screen coordinates, including outside the thumb.
    void DragScrollbar(int mouseX, int mouseY, bool dragging)
    {
        float travel = m_Drag.Visual.ScrollTravel;
        if (travel > 0)
        {
            DZWBox box = m_Drag.Box;
            float target = m_StartScroll + (mouseY - m_StartMouseY) * box.ScrollMax / travel;
            if (!dragging)
                target = box.Snap(target);

            MoveScroll(m_Drag, target);
        }

        if (!dragging)
            m_Drag = null;
    }

    bool ScrollTo(string id, float position)
    {
        if (!m_Page)
            return false;

        if (m_Queued)
            Refresh();

        DZWNode node = m_Page.Root;
        if (id != "")
            node = Find(id);

        if (!node || !node.Visual || !node.Style.Scroll)
            return false;

        MoveScroll(node, node.Box.Snap(position));
        return true;
    }

    float GetScrollTop(string id = "")
    {
        if (!m_Page)
            return 0;

        if (id == "")
            return m_Page.Root.Box.ScrollY;

        DZWNode node = Find(id);
        if (!node)
            return 0;

        return node.Box.ScrollY;
    }

    protected bool CanReveal(DZWNode node)
    {
        while (node)
        {
            if (!node.Style || node.Style.Display == "none" || node.Style.Invisible)
                return false;

            node = node.Parent;
        }

        return m_Viewport.IsVisibleHierarchy();
    }

    bool ScrollIntoView(string id, string align = "nearest")
    {
        if (m_Queued)
            Refresh();

        DZWNode node = Find(id);
        if (!node || !CanReveal(node))
            return false;

        Reveal(node, align);
        return true;
    }

    protected void Reveal(DZWNode node, string align = "nearest")
    {
        if (node.Style.Fixed)
            return;

        float top = node.Box.Y - node.Box.ScrollMargin;
        float bottom = node.Box.Y + node.Box.H;
        DZWNode parent = node.Parent;
        while (parent)
        {
            DZWBox b = parent.Box;
            if (b.ScrollMax > 0)
            {
                float start = top - b.ScrollPadding;
                float end = bottom - b.InnerH();
                if (align == "center")
                    MoveScroll(parent, b.Snap((start + end) * 0.5));
                else if (align == "end")
                    MoveScroll(parent, b.Snap(end));
                else if (align == "start" || start < b.ScrollY)
                    MoveScroll(parent, b.Snap(start));
                else if (end > b.ScrollY)
                    MoveScroll(parent, b.Snap(end));
            }

            if (parent.Style.Fixed)
                break;

            float shift = b.Y + b.PT - b.ScrollY;
            top += shift;
            bottom += shift;
            parent = parent.Parent;
        }

    }

    void RegisterAction(string name, ScriptCaller callback)
    {
        m_Actions.Set(name, callback);
    }

    void UnregisterAction(string name)
    {
        m_Actions.Remove(name);
    }

    protected bool Dispatch(DZWNode node, string kind, string action, bool hasPosition = false, vector position = "0 0 0")
    {
        ScriptCaller callback = m_Actions.Get(action);
        DZWRemoteAction remote;
        if (!callback && m_Page.Remote && m_Page.Remote.Rules)
            remote = m_Page.Remote.Rules.Handlers.Get(action);
        if (!remote && (!callback || !callback.IsValid()))
            return false;

        DZWebEvent e = new DZWebEvent;
        e.Type = kind;
        e.Action = action;
        e.Id = node.Id;
        e.Value = node.Value;
        e.Argument = node.Argument;
        e.Checked = node.Checked;
        if (hasPosition && node.MapView)
        {
            e.HasMapPosition = true;
            e.MapPosition = position;
        }
        if (hasPosition && node.CanvasView)
        {
            e.HasCanvasPosition = true;
            e.CanvasPosition = position;
        }
        if (node.Tag == "details")
            e.Checked = node.Attr.Contains("open");

        if (remote)
        {
            foreach (DZWRemoteStep step : remote.steps)
            {
                if ((step.when == "checked" && !e.Checked) || (step.when == "unchecked" && e.Checked))
                    continue;
                if (step.op == "emit")
                {
                    callback = m_Actions.Get(step.key);
                    if (!callback || !callback.IsValid())
                        return false;
                    e.Action = step.key;
                    callback.Invoke(e);
                    return true;
                }
                if (!step.Execute(this, m_Page, e))
                    return false;
            }
            return true;
        }

        callback.Invoke(e);
        return true;
    }

    protected DZWNode Target(Widget w)
    {
        while (w && w != m_Viewport)
        {
            DZWNode node;
            w.GetUserData(node);
            if (node && (node.Tag == "#before" || node.Tag == "#after"))
                return node.Parent;

            if (node)
                return node;

            w = w.GetParent();
        }

        return null;
    }

    protected void StateChanged(DZWNode node)
    {
        if (!node.StyleDirty && m_Page.Sheet.Tracks(node))
        {
            node.Changed(true);
            Invalidate();
        }
    }

    protected void Hover(DZWNode next)
    {
        if (next == m_Hover)
            return;

        DZWNode old = m_Hover;
        m_Hover = next;
        while (old)
        {
            old.Hover = false;
            StateChanged(old);
            old = old.Parent;
        }

        while (next)
        {
            next.Hover = true;
            StateChanged(next);
            next = next.Parent;
        }
    }

    protected void Press(DZWNode next)
    {
        DZWNode old = m_Pressed;
        m_Pressed = next;
        while (old)
        {
            old.Active = false;
            StateChanged(old);
            old = old.Parent;
        }

        while (next)
        {
            next.Active = true;
            StateChanged(next);
            next = next.Parent;
        }
    }

    override bool OnMouseEnter(Widget w, int x, int y)
    {
        Hover(Target(w));
        return false;
    }

    override bool OnMouseLeave(Widget w, Widget enterW, int x, int y)
    {
        if (Target(w) == m_Hover)
        {
            Hover(null);
            if (m_Pressed)
                Press(null);
        }

        return false;
    }

    override bool OnMouseButtonDown(Widget w, int x, int y, int button)
    {
        DZWNode node = Target(w);
        if (button == MouseState.LEFT && node && !node.Disabled)
        {
            if (w == node.Visual.ScrollTrack)
            {
                float thumbX, thumbY;
                node.Visual.ScrollHandle.GetScreenPos(thumbX, thumbY);
                float step = node.Box.InnerH();
                if (y < thumbY)
                    step = -step;

                MoveScroll(node, node.Box.Snap(node.Box.ScrollY + step));
                return true;
            }

            if (w == node.Visual.ScrollHandle)
            {
                m_Drag = node;
                m_StartScroll = node.Box.ScrollY;
                int mouseX;
                GetMousePos(mouseX, m_StartMouseY);
                g_Game.GetDragQueue().Call(this, "DragScrollbar");
                return true;
            }

#ifndef SERVER
            if (node.MapView)
            {
                if (w == node.MapView.Control && node.MapView.Interactive(node))
                {
                    m_StartMouseX = x;
                    m_StartMouseY = y;
                    Press(node);
                }
                // Keep native MapWidget panning in charge of the gesture.
                return false;
            }

            if (DZWPlayerPreview.Interactive(node))
            {
                m_Drag = node;
                m_StartYaw = node.Attr.Get("data-yaw").ToFloat();
                GetMousePos(m_StartMouseX, m_StartMouseY);
                g_Game.GetDragQueue().Call(this, "DragPlayerPreview");
                return true;
            }
#endif

            Press(node);
        }

        return false;
    }

    override bool OnMouseButtonUp(Widget w, int x, int y, int button)
    {
        if (button == MouseState.LEFT)
        {
            if (m_Drag)
            {
                int mouseX, mouseY;
                GetMousePos(mouseX, mouseY);
                g_Game.GetDragQueue().RemoveCalls(this);
#ifndef SERVER
                if (m_Drag.Tag == "player-preview")
                {
                    DragPlayerPreview(mouseX, mouseY, false);
                    return true;
                }
#endif
                DragScrollbar(mouseX, mouseY, false);
                return true;
            }

#ifndef SERVER
            // A MapWidget receives button events without a ButtonWidget.
            // Pick only on release inside the same map, never after a pan.
            if (m_Pressed && m_Pressed.MapView)
            {
                DZWNode pressed = m_Pressed;
                Press(null);
                if (w == pressed.MapView.Control && pressed.MapView.Interactive(pressed) && pressed.Click != "")
                {
                    int dx = x - m_StartMouseX;
                    int dy = y - m_StartMouseY;
                    if (dx * dx + dy * dy <= 16)
                    {
                        vector position = pressed.MapView.Control.ScreenToMap(Vector(x, y, 0));
                        Dispatch(pressed, "click", pressed.Click, true, position);
                    }
                }
                return false;
            }
#endif
            Press(null);
        }

        return false;
    }

    override bool OnClick(Widget w, int x, int y, int button)
    {
        if (button != MouseState.LEFT)
            return false;

        DZWNode node = Target(w);
        if (node && node.MapView)
            return true;

        if (node && node.CanvasView && node.Click != "" && !node.Disabled)
        {
            if (node.Style.IgnorePointer)
                return false;

            vector point = node.CanvasView.ScreenToCanvas(x, y);
            if (point[0] < 0 || point[1] < 0 || point[0] >= node.CanvasView.GetWidth() || point[1] >= node.CanvasView.GetHeight())
                return false;
            return Dispatch(node, "click", node.Click, true, point);
        }

        return Activate(node);
    }

    bool Click(string id)
    {
        if (m_Queued)
            Refresh();

        DZWNode node = Find(id);
        if (!node || !node.Visual || !node.Visual.Frame.IsVisibleHierarchy())
            return false;

        return Activate(node);
    }

    protected bool Activate(DZWNode node)
    {
        while (node)
        {
            if (node.Disabled)
                return true;

            if (node.Tag == "label" && (node.LabelField || node.Attr.Contains("for")))
            {
                DZWNode field = node.LabelField;
                if (node.Attr.Contains("for"))
                    field = Find(node.Attr.Get("for"));

                if (!field || field.Tag != "input" || field.Disabled)
                    return false;

                if (!field.Toggle)
                    return FocusNode(field);

                node = field;
            }

            if (node.Toggle)
            {
                if (!node.Radio || !node.Checked)
                {
                    ToggleValue(node, !node.Checked);
                    if (node.Attr.Contains("oninput"))
                        Dispatch(node, "input", node.Attr.Get("oninput"));
                    if (node && node.Attr.Contains("onchange"))
                        Dispatch(node, "change", node.Attr.Get("onchange"));
                }

                if (node && node.Click != "")
                    Dispatch(node, "click", node.Click);

                return true;
            }

            if (node.Click != "")
                return Dispatch(node, "click", node.Click);

            if (node.Tag == "summary" && node.Parent.Tag == "details")
            {
                DZWNode disclosure = node.Parent;
                ToggleDetails(disclosure, !disclosure.Attr.Contains("open"));
                if (disclosure.Attr.Contains("ontoggle"))
                    Dispatch(disclosure, "toggle", disclosure.Attr.Get("ontoggle"));

                return true;
            }

            if (node.Tag == "button" && node.Form)
            {
                string kind = node.Attr.Get("type");
                if (kind == "reset")
                    return ResetForm(node.Form.Id);
                if (kind == "" || kind == "submit")
                    return Submit(node.Form);
            }

            if (node.Tag == "a" && node.Attr.Get("href").IndexOf("#") == 0)
            {
                string href = node.Attr.Get("href");
                if (href == "#")
                    return ScrollTo("", 0);

                return ScrollIntoView(href.Substring(1, href.Length() - 1), "start");
            }

            if (node.Style.Fixed)
                break;
            node = node.Parent;
        }

        return false;
    }

    protected bool Submit(DZWNode form)
    {
        if (!form || !form.Attr.Contains("onsubmit"))
            return false;

        return Dispatch(form, "submit", form.Attr.Get("onsubmit"));
    }

    bool SubmitForm(string id)
    {
        DZWNode form = Find(id);
        return form && form.Tag == "form" && Submit(form);
    }

    override bool OnKeyDown(Widget w, int x, int y, int key)
    {
        if (key == KeyCode.KC_TAB)
            return FocusNext(KeyState(KeyCode.KC_LSHIFT) || KeyState(KeyCode.KC_RSHIFT));

        DZWNode node = Target(w);
        if (!node || node.Disabled)
            return false;

        if (key == KeyCode.KC_RETURN || key == KeyCode.KC_NUMPADENTER)
        {
            if (node.Tag == "input" && !node.Toggle)
            {
                Commit(node);
                if (node)
                    return Submit(node.Form);

                return true;
            }

            if (node.IsButton())
                return Activate(node);
        }

        if (key == KeyCode.KC_SPACE && (node.Toggle || node.Tag == "summary"))
            return Activate(node);

        return false;
    }

    override bool OnMouseWheel(Widget w, int x, int y, int wheel)
    {
        DZWNode node = Target(w);
#ifndef SERVER
        // An interactive MapWidget handles zoom itself. Do not scroll its
        // enclosing document for the same wheel event.
        if (node && node.MapView && w == node.MapView.Control && node.MapView.Interactive(node))
            return false;

        if (DZWPlayerPreview.Interactive(node))
        {
            float zoom = DZWPlayerPreview.Zoom(node);
            float next = Math.Clamp(zoom + wheel * 0.1, DZWPlayerPreview.MIN_ZOOM, DZWPlayerPreview.MAX_ZOOM);
            if (next != zoom)
            {
                node.Attr.Set("data-zoom", next.ToString());
                node.Changed(true);
                Invalidate();
                return true;
            }
        }
#endif
        while (node)
        {
            DZWBox box = node.Box;
            if (box.ScrollMax > 0)
            {
                float target = box.ScrollY - wheel * node.Style.Line * 3;
                if (MoveScroll(node, box.Snap(target, -wheel)))
                    return true;
            }

            if (node.Style.Fixed)
                return true;
            node = node.Parent;
        }

        return false;
    }

    // Native edit boxes can consume focus messages. Compare the actual
    // focused control once per GUI tick, only for pages with form fields.
    protected void CheckFocus()
    {
        Widget focused = GetFocus();
        if (focused == m_LastFocus)
            return;

        m_LastFocus = focused;
        Widget ancestor = focused;
        while (ancestor && ancestor != m_Viewport)
            ancestor = ancestor.GetParent();

        if (ancestor)
            ChangeFocus(Target(focused));
        else
            ChangeFocus(null);
    }

    protected void SetFocusChain(DZWNode node, bool focused)
    {
        while (node)
        {
            node.FocusWithin = focused;
            StateChanged(node);
            node = node.Parent;
        }
    }

    protected void ChangeFocus(DZWNode node)
    {
        if (node == m_Focused)
            return;

        DZWNode old = m_Focused;
        m_Focused = node;
        if (old)
        {
            old.Focus = false;
            old.Visual.InputHint(old);
            SetFocusChain(old, false);
        }

        if (node)
        {
            node.Focus = true;
            node.Visual.InputHint(node);
            SetFocusChain(node, true);
        }

        if (old)
        {
            Commit(old);
            if (old && old.Attr.Contains("onblur"))
                Dispatch(old, "blur", old.Attr.Get("onblur"));
        }

        if (node && node == m_Focused && node.Attr.Contains("onfocus"))
            Dispatch(node, "focus", node.Attr.Get("onfocus"));
    }

    override bool OnFocus(Widget w, int x, int y)
    {
        ChangeFocus(Target(w));
        return false;
    }

    protected void Commit(DZWNode node)
    {
        if (!node.Edited)
            return;

        node.Edited = false;
        if (node.Attr.Contains("onchange"))
            Dispatch(node, "change", node.Attr.Get("onchange"));
    }

    override bool OnFocusLost(Widget w, int x, int y)
    {
        if (Target(w) == m_Focused)
            ChangeFocus(null);

        return false;
    }

    override bool OnChange(Widget w, int x, int y, bool finished)
    {
        if (m_Painting)
            return false;

        DZWNode node = Target(w);
        if (!node || node.Tag != "input" || node.Disabled)
            return false;

        string value = node.Visual.Edit.GetText();
        if (node.Attr.Contains("maxlength"))
        {
            int limit = node.Attr.Get("maxlength").ToInt();
            if (limit >= 0 && value.LengthUtf8() > limit)
            {
                value = value.SubstringUtf8(0, limit);
                m_Painting = true;
                node.Visual.Edit.SetText(value);
                m_Painting = false;
            }
        }

        if (value != node.Value)
        {
            if ((value == "") != (node.Value == ""))
            {
                node.Changed(true);
                Invalidate();
            }

            node.Value = value;
            node.Visual.InputHint(node);
            node.Edited = true;
            if (node.Attr.Contains("oninput"))
                Dispatch(node, "input", node.Attr.Get("oninput"));
        }

        if (finished && node)
            Commit(node);

        return true;
    }
}
