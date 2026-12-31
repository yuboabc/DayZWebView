// Cached rectangles for a single pulse layer. CanvasWidget.SetAlpha does not
// affect DrawLine on DayZ 1.30, so interpolate the ink, not widget alpha.
class DZWLoadingBar
{
    int X;
    int Y;
    int Width;
    int Height;
    int Ink;
    int Radius;
    float Phase;
}

class DZWLoading
{
    protected Widget m_Layer;
    protected CanvasWidget m_Base;
    protected CanvasWidget m_Pulse;
    protected ref array<ref DZWLoadingBar> m_Bars = new array<ref DZWLoadingBar>;
    protected Widget m_Glint;
    protected ref DZWLayout m_Layout;
    protected DZWDocument m_Preview;
    protected float m_Elapsed;
    protected int m_Width;
    protected int m_Height;
    protected bool m_Refresh;
    protected float m_NextPaint;

    void DZWLoading(Widget viewport, bool refresh)
    {
        m_Refresh = refresh;
        m_Layer = g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/viewport.layout", viewport);
        m_Layer.SetFlags(WidgetFlags.IGNOREPOINTER, false);
        m_Layer.SetSort(100, false);
        m_Base = CanvasWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/canvas.layout", m_Layer));
        if (!refresh)
        {
            m_Pulse = CanvasWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/canvas.layout", m_Layer));
            m_Pulse.SetSort(1, false);
        }

        m_Glint = g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/fill.layout", m_Layer);
        m_Glint.SetSort(5, false);
        m_Glint.SetColor(0xff82cdbd);
        Tick(0);
    }

    void ~DZWLoading()
    {
        if (m_Layer)
            m_Layer.Unlink();
    }

    void Preview(DZWDocument page)
    {
        if (m_Refresh)
            return;

        m_Preview = page;
        m_Layout = new DZWLayout(m_Layer);
        m_Layout.Preview = true;
        m_Width = 0;
        Tick(0);
    }

    void Tick(float dt)
    {
        float w, h;
        m_Layer.GetScreenSize(w, h);
        if (w < 1 || h < 1)
            return;
        if (m_Width != Math.Floor(w) || m_Height != Math.Floor(h))
        {
            m_Width = Math.Floor(w);
            m_Height = Math.Floor(h);
            Draw();
        }

        m_Elapsed += dt;
        if (!m_Refresh && m_Elapsed >= m_NextPaint)
        {
            m_NextPaint = m_Elapsed + 0.03;
            m_Pulse.Clear();
            foreach (DZWLoadingBar bar : m_Bars)
            {
                float level = 0.5 + 0.5 * Math.Sin(m_Elapsed * 4.0 - bar.Phase);
                int glow = Math.Round(31 * level);
                int color = bar.Ink + glow * 0x010101;
                Rect(m_Pulse, bar.X, bar.Y, bar.Width, bar.Height, color, bar.Radius);
            }
        }

        float slide = 0.5 - Math.Cos(m_Elapsed * 3.1) * 0.5;
        m_Glint.SetPos(Math.Round(m_Width * 0.78 * slide), 0, false);
        m_Layer.Update();
    }

    protected void Rect(CanvasWidget canvas, float x, float y, float width, float height, int color, int radius)
    {
        if (height < 1 || width < 1 || y >= m_Height || y + height <= 0 || x >= m_Width || x + width <= 0)
            return;
        int r = Math.Min(radius, Math.Floor(Math.Min(width, height) * 0.5));
        if (height > 2 * r)
            canvas.DrawLine(x, y + height * 0.5, x + width, y + height * 0.5, height - 2 * r, color);
        for (int row = 0; row < r; row++)
        {
            float inset = DZWBackground.Inset(row + 0.5, r);
            float top = y + row + 0.5;
            float bottom = y + height - row - 0.5;
            canvas.DrawLine(x + inset, top, x + width - inset, top, 1, color);
            canvas.DrawLine(x + inset, bottom, x + width - inset, bottom, 1, color);
        }
    }

    protected void Bar(float x, float y, float w, float h, int color = 0xff4d676b, int radius = 6)
    {
        if (w < 1 || h < 1 || y >= m_Height || y + h <= 0 || x >= m_Width || x + w <= 0)
            return;

        DZWLoadingBar bar = new DZWLoadingBar;
        bar.X = Math.Round(x);
        bar.Y = Math.Round(y);
        bar.Width = Math.Round(w);
        bar.Height = Math.Round(h);
        bar.Radius = radius;
        bar.Ink = color - 0x101010;
        bar.Phase = 3.7 * (x + w * 0.5) / m_Width + 1.3 * y / m_Height;
        m_Bars.Insert(bar);
    }

    protected void Draw()
    {
        m_Base.Clear();
        m_Base.SetSize(m_Width, m_Height, false);
        m_Glint.SetSize(Math.Max(1, Math.Round(m_Width * 0.22)), 3, false);
        Rect(m_Base, 0, 0, m_Width, 3, 0xff284544, 0);
        if (m_Refresh)
            return;

        m_Bars.Clear();
        m_NextPaint = 0;
        m_Pulse.SetSize(m_Width, m_Height, false);

        if (m_Preview)
        {
            m_Layout.Reflow(m_Preview, m_Width, m_Height, true);
            DrawNode(m_Preview.Root, 0, 0);
            if (m_Bars.Count() > 0)
                return;
        }

        float width = Math.Min(m_Width * 0.94, 1080);
        float height = Math.Min(m_Height * 0.86, 630);
        float x = (m_Width - width) * 0.5;
        float y = (m_Height - height) * 0.5;
        Rect(m_Base, x, y, width, height, 0xff122528, 14);
        Bar(x + width * 0.045, y + height * 0.08, width * 0.91, height * 0.32, 0xff304b4f, 12);
        Bar(x + width * 0.045, y + height * 0.47, width * 0.32, height * 0.045);
        Bar(x + width * 0.045, y + height * 0.58, width * 0.91, height * 0.028);
        Bar(x + width * 0.045, y + height * 0.66, width * 0.67, height * 0.028);
        Bar(x + width * 0.045, y + height * 0.81, width * 0.22, height * 0.1, 0xff426b69, 9);
    }

    protected void DrawNode(DZWNode node, float ox, float oy)
    {
        DZWStyle style = node.Style;
        if (!style || style.Display == "none" || style.Invisible)
            return;

        DZWBox box = node.Box;
        float x = ox + box.X;
        float y = oy + box.Y;
        if (style.Fixed)
        {
            x = box.X;
            y = box.Y;
        }
        float w = box.W;
        float h = box.H;
        if (node.IsMedia())
        {
            Bar(x, y, w, h, 0xff456668, 12);
            return;
        }
        if (node.Tag == "button" || node.Tag == "input")
        {
            Bar(x, y, w, h, 0xff487274, 8);
            return;
        }

        if (style.ImagePath != "")
            Bar(x, y, w, h, 0xff2e484e, 12);
        else if ((style.Background & 0xff000000) != 0 || style.Gradient != "")
            Rect(m_Base, x, y, w, h, 0xff14272a, Math.Min(16, box.Radius));

        if (node.IsText() && box.Paragraph)
        {
            float lh = style.Line;
            foreach (int index, DZWTextLine line : box.Paragraph.Lines)
            {
                float left = x + box.PL;
                float top = y + box.PT + lh * index;
                if (box.Paragraph.Fragmented)
                {
                    left = ox + line.X;
                    top = oy + line.Y;
                }
                else if (style.TextAlign == "center")
                    left += (box.InnerW() - line.Width) * 0.5;
                else if (style.TextAlign == "right" || style.TextAlign == "end")
                    left += box.InnerW() - line.Width;

                Bar(left, top + lh * 0.25, line.Width, lh * 0.5, 0xff769091);
            }
        }
        foreach (DZWNode child : node.Boxes)
            DrawNode(child, x + box.PL, y + box.PT - box.ScrollY);
    }
}
