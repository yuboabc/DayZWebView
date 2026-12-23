// A single outer CSS shadow. The blur is a smooth distance falloff around
// the rounded box. Flat sides share strips instead of repainting the full area.
class DZWShadow
{
    protected CanvasWidget m_Canvas;
    protected ImageWidget m_Glow;
    protected int m_W;
    protected int m_H;
    protected int m_Radius;
    protected int m_Blur;
    protected int m_Color;
    protected int m_Alpha;

    protected int Ink(float distance)
    {
        if (m_Blur == 0)
            return m_Color;

        float t = Math.Clamp(0.5 - distance / (2 * m_Blur), 0, 1);
        int alpha = Math.Round(m_Alpha * t * t * (3 - 2 * t));
        return (alpha << 24) | (m_Color & 0xffffff);
    }

    protected void Sides(int start, int end, float y, float height, int color)
    {
        if (end <= start || (color & 0xff000000) == 0)
            return;

        m_Canvas.DrawLine(start, y, end, y, height, color);
        m_Canvas.DrawLine(m_W - end, y, m_W - start, y, height, color);
        if (y < m_H * 0.5)
        {
            m_Canvas.DrawLine(start, m_H - y, end, m_H - y, height, color);
            m_Canvas.DrawLine(m_W - end, m_H - y, m_W - start, m_H - y, height, color);
        }
    }

    void Paint(Widget parent, DZWNode node, DZWPaint pose)
    {
        DZWStyle s = node.Style;
        if (s.Shadow && pose.Disc && pose.SX == pose.SY)
        {
            if (!m_Glow)
                m_Glow = DZWBackground.CreateDisc(parent);

            if (m_Canvas)
                m_Canvas.Show(false, false);

            m_Color = 0;
            float diameter = Math.Max(0, pose.DrawW + 2 * s.ShadowSpread * pose.Zoom);
            float feather = Math.Max(1.4, 2 * s.ShadowBlur * pose.Zoom);
            float extent = Math.Max(diameter + feather + 4, 2 * feather);
            float pad = (extent - pose.DrawW) * 0.5;
            m_Glow.SetPos(pose.SubX + s.ShadowX * pose.SX - pad, pose.SubY + s.ShadowY * pose.SY - pad, false);
            m_Glow.SetSize(extent, extent, false);
            // The engine expands the progress domain by the transition
            // width. Center the ramp on the requested diameter, leaving
            // a fully transparent margin even when the radius is small.
            m_Glow.SetMaskProgress((diameter + feather) / (extent + 2 * feather));
            m_Glow.SetMaskTransitionWidth(2 * feather / extent);
            m_Glow.SetColor(pose.Tint(s.ShadowColor));
            m_Glow.Show(diameter > 0, false);
            return;
        }

        if (m_Glow)
            m_Glow.Show(false, false);

        if (!s.Shadow)
        {
            if (m_Canvas)
                m_Canvas.Show(false, false);

            m_Color = 0;
            return;
        }

        int blur = Math.Round(s.ShadowBlur * pose.Zoom);
        int spread = Math.Round(s.ShadowSpread * pose.Zoom);
        int space = blur + spread;
        int w = node.Box.PixelW + 2 * space;
        int h = node.Box.PixelH + 2 * space;
        int r = Math.Clamp(pose.Radius + spread, 0, Math.Floor(Math.Min(w, h) * 0.5) - blur);
        if (!m_Canvas)
            m_Canvas = CanvasWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/canvas.layout", parent));

        m_Canvas.SetPos(Math.Round(s.ShadowX * pose.SX) - space, Math.Round(s.ShadowY * pose.SY) - space, false);
        int color = pose.Tint(s.ShadowColor);
        if (m_W == w && m_H == h && m_Blur == blur && m_Radius == r && m_Color == color)
            return;

        m_W = w;
        m_H = h;
        m_Blur = blur;
        m_Radius = r;
        m_Color = color;
        m_Alpha = (color >> 24) & 255;
        m_Canvas.Clear();
        if (m_Alpha == 0 || w <= 2 * m_Blur || h <= 2 * m_Blur)
        {
            m_Canvas.Show(false, false);
            return;
        }

        m_Canvas.SetSize(w + 1, h + 1, false);
        m_Canvas.Show(true, false);
        int cap = r + m_Blur;
        // At most sixteen opacity bands across a soft edge.
        int stride = Math.Max(1, Math.Ceil(m_Blur / 8.0));
        for (int row = 0; row < cap; row += stride)
        {
            int height = Math.Min(stride, cap - row);
            float y = row + height * 0.5;
            float dy = cap - y;
            int start = Math.Floor(cap - Math.Sqrt(cap * cap - dy * dy));
            for (int x = start; x < cap; x += stride)
            {
                int end = Math.Min(x + stride, cap);
                float dx = cap - (x + end) * 0.5;
                Sides(x, end, y, height, Ink(Math.Sqrt(dx * dx + dy * dy) - r));
            }

            int shade = Ink(dy - r);
            if (w > cap * 2 && (shade & 0xff000000) != 0)
            {
                m_Canvas.DrawLine(cap, y, w - cap, y, height, shade);
                m_Canvas.DrawLine(cap, h - y, w - cap, h - y, height, shade);
            }
        }

        int body = h - 2 * cap;
        if (body <= 0)
            return;

        int edge = Math.Min(m_Blur * 2, Math.Floor(w * 0.5));
        for (int i = 0; i < edge; i += stride)
        {
            int stop = Math.Min(i + stride, edge);
            Sides(i, stop, h * 0.5, body, Ink(m_Blur - (i + stop) * 0.5));
        }

        if (w > edge * 2)
            m_Canvas.DrawLine(edge, h * 0.5, w - edge, h * 0.5, body, color);
    }
}
