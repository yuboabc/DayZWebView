class DZWMapMarker
{
    vector Position;
    string Label;
    int Color;
    string Icon;
#ifndef SERVER
    TextWidget Caption;
#endif
}

// The DOM owns the view and marks. A windowed list can discard the native
// widget without discarding the user's pan, zoom or script-supplied marks.
class DZWMap
{
    protected vector m_Center;
    protected bool m_HasCenter;
    protected float m_Scale = 0.33;
    protected ref array<ref DZWMapMarker> m_Markers = new array<ref DZWMapMarker>;
#ifndef SERVER
    MapWidget Control;
    protected bool m_PositionPending;
    protected ref array<DZWMapMarker> m_Captions = new array<DZWMapMarker>;
    protected vector m_LabelCenter;
    protected float m_LabelScale;
    protected int m_Width;
    protected int m_Height;
#endif

    // ToFloat accepts numeric prefixes and maps invalid input to zero.
    // Zero is a valid world coordinate, so check the complete token first.
    protected bool Decimal(string token)
    {
        bool dot;
        bool digit;
        for (int i = 0; i < token.Length(); i++)
        {
            string ch = token.Get(i);
            if (i == 0 && (ch == "-" || ch == "+"))
                continue;
            if (ch == "." && !dot)
                dot = true;
            else if ("0123456789".Contains(ch))
                digit = true;
            else
                return false;
        }
        return digit;
    }

    bool Configure(string name, string value)
    {
        if (name == "data-center")
        {
            array<string> parts = new array<string>;
            DZWSource.Spaces(value).Split(" ", parts);
            if (parts.Count() != 2 && parts.Count() != 3)
                return false;
            foreach (string part : parts)
            {
                if (!Decimal(part))
                    return false;
            }
            if (parts.Count() == 2)
                SetCenter(Vector(parts[0].ToFloat(), 0, parts[1].ToFloat()));
            else
                SetCenter(Vector(parts[0].ToFloat(), parts[1].ToFloat(), parts[2].ToFloat()));
        }
        else if (name == "data-scale")
        {
            value = value.Trim();
            float scale = value.ToFloat();
            if (!Decimal(value) || scale <= 0 || scale > 1)
                return false;
            SetScale(scale);
        }
        else if (name == "data-interactive")
            return value == "true" || value == "false";

        return true;
    }

    void SetCenter(vector center)
    {
        m_HasCenter = true;
        m_Center = center;
#ifndef SERVER
        if (Control)
            Control.SetMapPos(center);
#endif
    }

    void SetScale(float scale)
    {
        m_Scale = scale;
#ifndef SERVER
        if (Control)
            Control.SetScale(scale);
#endif
    }

    void AddMarker(vector position, string label, int color, string icon)
    {
        DZWMapMarker mark = new DZWMapMarker;
        mark.Position = position;
        mark.Label = label;
        mark.Color = color;
        if (icon == "")
            icon = "\\DZ\\gear\\navigation\\data\\map_camp_ca.paa";
        mark.Icon = icon;
        m_Markers.Insert(mark);
#ifndef SERVER
        if (Control)
            AttachMarker(mark);
#endif
    }

    void ClearMarkers()
    {
#ifndef SERVER
        foreach (DZWMapMarker mark : m_Captions)
            mark.Caption.Unlink();
        m_Captions.Clear();
        if (Control)
            Control.ClearUserMarks();
#endif
        m_Markers.Clear();
    }

#ifndef SERVER
    protected void AttachMarker(DZWMapMarker mark)
    {
        // The native italic map font is missing CJK glyphs. Let MapWidget
        // draw the icon and project a Noto label for non-ASCII captions.
        if (mark.Label.Length() == mark.Label.LengthUtf8())
        {
            Control.AddUserMark(mark.Position, mark.Label, mark.Color, mark.Icon);
            return;
        }

        Control.AddUserMark(mark.Position, "", mark.Color, mark.Icon);
        mark.Caption = TextWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/text.layout", Control));
        mark.Caption.SetSort(100, false);
        mark.Caption.SetColor(mark.Color);
        mark.Caption.SetBold(true);
        mark.Caption.SetOutline(1, 0xfff5f3e9);
        mark.Caption.SetText(mark.Label);
        int w, h;
        mark.Caption.GetTextSize(w, h);
        mark.Caption.SetSize(w + 8, h + 16, false);
        mark.Caption.Show(false);
        m_Captions.Insert(mark);
        m_LabelScale = -1;
    }

    void Tick()
    {
        if (!Control || (!m_PositionPending && !m_Captions.Count()) || !Control.IsVisibleHierarchy())
            return;

        // On the first GUI tick MapToScreen can still use the full screen
        // or the previous rectangle. Wait for the native projection itself.
        float left, top;
        vector center = Control.GetMapPos();
        if (m_PositionPending)
        {
            Control.GetScreenPos(left, top);
            vector pixel = Control.MapToScreen(center);
            if (Math.AbsFloat(pixel[0] - left - m_Width * 0.5) > 1 || Math.AbsFloat(pixel[1] - top - m_Height * 0.5) > 1)
                return;
            Control.SetMapPos(m_Center);
            center = Control.GetMapPos();
            m_PositionPending = false;
        }
        if (!m_Captions.Count())
            return;

        float scale = Control.GetScale();
        if (center == m_LabelCenter && scale == m_LabelScale)
            return;

        m_LabelCenter = center;
        m_LabelScale = scale;
        Control.GetScreenPos(left, top);
        foreach (DZWMapMarker mark : m_Captions)
        {
            vector point = Control.MapToScreen(mark.Position);
            float x = point[0] - left;
            float y = point[1] - top;
            bool visible = x >= 0 && x < m_Width && y >= 0 && y < m_Height;
            if (visible)
            {
                float w, h;
                mark.Caption.GetSize(w, h);
                // Native panning does not schedule a DOM repaint. A label
                // that is already visible must commit its new position here.
                mark.Caption.SetPos(Math.Round(x + 11), Math.Round(y - h * 0.5));
            }
            mark.Caption.Show(visible);
        }
    }

    bool Interactive(DZWNode node)
    {
        return Control && !node.Disabled && !node.Style.IgnorePointer && node.Attr.Get("data-interactive") != "false";
    }

    void Paint(Widget frame, DZWNode node, DZWPaint pose)
    {
        bool initial = !Control;
        if (initial)
        {
            Control = MapWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/map.layout", frame));
            if (!Control)
                return;
            Control.SetUserData(node);
            Control.SetSort(2, false);
        }

        if (!initial && !m_PositionPending)
            m_Center = Control.GetMapPos();
        int width, height;
        pose.PlaceContent(Control, node.Box, width, height);
        Control.SetAlpha(pose.Alpha);
        if (Interactive(node))
            Control.ClearFlags(WidgetFlags.IGNOREPOINTER, false);
        else
            Control.SetFlags(WidgetFlags.IGNOREPOINTER, false);

        if (!initial && width == m_Width && height == m_Height)
            return;
        m_Width = width;
        m_Height = height;
        m_LabelScale = -1;
        m_PositionPending = true;
        if (!initial)
            return;
        if (!m_HasCenter)
            m_Center = g_Game.ConfigGetVector(string.Format("CfgWorlds %1 centerPosition", g_Game.GetWorldName()));
        Control.SetScale(m_Scale);
        Control.SetMapPos(m_Center);
        foreach (DZWMapMarker mark : m_Markers)
            AttachMarker(mark);
    }

    void Release()
    {
        if (!Control)
            return;
        if (!m_PositionPending)
            m_Center = Control.GetMapPos();
        m_HasCenter = true;
        m_Scale = Control.GetScale();
        m_Captions.Clear();
        Control = null;
    }
#endif
}
