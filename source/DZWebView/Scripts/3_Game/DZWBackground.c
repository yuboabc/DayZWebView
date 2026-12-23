// A flat fill needs one panel. Otherwise draw horizontal spans on a canvas.
// For a horizontal gradient the same scan converter runs with transposed axes.
class DZWBackground
{
    protected Widget m_Fill;
    protected ImageWidget m_Disc;
    protected bool m_UsingDisc;
    protected CanvasWidget m_Canvas;
    protected int m_Width;
    protected int m_Height;
    protected int m_Radius[4];
    protected int m_Border[4];
    protected int m_Stroke[4];
    protected int m_Color;
    protected string m_GradientText;
    protected float m_Opacity;
    protected int m_CurrentColor;
    protected ref DZWGradient m_Gradient;
    protected bool m_Transpose;

    protected void Span(float x1, float x2, float y, float height, int color)
    {
        if (x2 <= x1 || (color & 0xff000000) == 0)
            return;

        if (m_Transpose)
            m_Canvas.DrawLine(y, x1, y, x2, height, color);
        else
            m_Canvas.DrawLine(x1, y, x2, y, height, color);
    }

    // Distance from a box edge to the circular arc on a given scanline.
    static float Inset(float y, float radius)
    {
        if (y >= radius)
            return 0;

        float dy = radius - y;
        return radius - Math.Sqrt(radius * radius - dy * dy);
    }

    // Blend the inner and outer arc in one pass. With different border
    // widths the inner arc has a different horizontal and vertical radius.
    protected int EndCap(int xSide, int ySide, int corner, int row, float y, int fill)
    {
        int r = m_Radius[corner];
        int bx = m_Border[xSide];
        int by = m_Border[ySide];
        bool right = xSide == 1;
        int sideColor = m_Stroke[xSide];
        bool diagonal = m_Gradient && m_Gradient.Diagonal;
        if (row >= r && (!diagonal || row < by || r <= bx))
        {
            int span = bx;
            if (row < by)
                span = Math.Round((row + 0.5) * bx / by);

            if (right)
                Span(m_Width - span, m_Width, y, 1, sideColor);
            else
                Span(0, span, y, 1, sideColor);

            return span;
        }

        int start = Math.Floor(Inset(row + 1, r));
        int end = Math.Max(Math.Ceil(Inset(row, r)), bx);
        if (diagonal && row >= by)
            end = Math.Max(bx, r);

        float rx = r - bx;
        float ry = r - by;
        if (row >= by && rx > 0 && ry > 0)
            end = Math.Max(end, bx + Math.Ceil(Inset(row - by, ry) * rx / ry));

        // The smaller of two adjacent corners may need to fill a rectangular
        // strip until its neighbor ends. Below the arc the edge is straight.
        float dy = Math.Max(0, r - row - 0.5);
        for (int x = start; x < end; x++)
        {
            float dx = Math.Max(0, r - x - 0.5);
            float radius = Math.Sqrt(dx * dx + dy * dy);
            float outer = Math.Clamp(r + 0.5 - radius, 0, 1);
            float inner = 0;
            if (row >= by && x >= bx)
            {
                if (bx == by)
                    inner = Math.Clamp(r - bx + 0.5 - radius, 0, outer);
                else if (rx <= 0 || ry <= 0)
                    inner = outer;
                else
                {
                    float normalized = Math.Sqrt(dx * dx / (rx * rx) + dy * dy / (ry * ry));
                    inner = Math.Clamp((1 - normalized) * Math.Min(rx, ry) + 0.5, 0, outer);
                }
            }

            int stroke = sideColor;
            if ((x + 0.5) * by > (row + 0.5) * bx)
                stroke = m_Stroke[ySide];

            if (diagonal && inner > 0)
            {
                float sampleX = x + 0.5;
                if (right)
                    sampleX = m_Width - sampleX;

                fill = m_Gradient.Sample(sampleX, y);
            }

            int color = DZWInk.Blend(stroke, fill, outer - inner, inner);
            if (right)
                Span(m_Width - x - 1, m_Width - x, y, 1, color);
            else
                Span(x, x + 1, y, 1, color);
        }

        return end;
    }

    protected void ArcRow(int row, bool lower)
    {
        int side = 0;
        int left = 0;
        int right = 1;
        float y = row + 0.5;
        if (lower)
        {
            side = 2;
            left = 3;
            right = 2;
            y = m_Height - y;
        }

        int fill = m_Color;
        if (m_Gradient && m_Gradient.Diagonal)
            fill = 0;
        else if (m_Gradient)
            fill = m_Gradient.At(y / m_Height);

        int x1 = EndCap(3, side, left, row, y, fill);
        int x2 = m_Width - EndCap(1, side, right, row, y, fill);
        if (row < m_Border[side])
            fill = m_Stroke[side];

        Span(x1, x2, y, 1, fill);
    }

    // The shader compares distance from the center with the desired radius.
    // Its transition spans both sides of the boundary in normalized UVs.
    static ImageWidget CreateDisc(Widget parent)
    {
        ImageWidget image = ImageWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/image.layout", parent));
        image.LoadImageFile(0, "DZWebView/gui/white_co.paa");
        image.SetImage(0);
        image.LoadMaskTexture("DZWebView/gui/distance_gs.paa");
        return image;
    }

    void Paint(Widget parent, DZWNode node, DZWPaint pose)
    {
        DZWBox box = node.Box;
        DZWStyle style = node.Style;
        int actualW = box.PixelW;
        int actualH = box.PixelH;
        bool dirty = m_GradientText != style.Gradient;
        if (pose.Disc && style.Gradient == "" && style.Border == 0)
        {
            if (!m_Disc)
            {
                m_Disc = CreateDisc(parent);
            }

            if (!m_UsingDisc)
            {
                if (m_Canvas)
                    m_Canvas.Show(false, false);
                if (m_Fill)
                    m_Fill.Show(false, false);

                m_UsingDisc = true;
                m_Disc.Show(true, false);
            }

            // About 1.4 physical pixels of antialiasing, independent of
            // diameter. Fractional motion goes to the filtered image itself.
            float diameter = Math.Min(pose.DrawW, pose.DrawH);
            float ramp = Math.Min(0.48, 2.1 / Math.Max(1, diameter));
            m_Disc.SetMaskProgress((0.75 + ramp * 0.5) / (1 + ramp));
            m_Disc.SetMaskTransitionWidth(ramp);
            m_Disc.SetPos(pose.SubX - pose.DrawW / 6, pose.SubY - pose.DrawH / 6, false);
            m_Disc.SetSize(pose.DrawW * 4 / 3, pose.DrawH * 4 / 3, false);
            m_Disc.SetColor(pose.Tint(pose.Background));
            return;
        }

        if (m_UsingDisc)
        {
            m_Disc.Show(false, false);
            m_UsingDisc = false;
            dirty = true;
        }

        if (style.Gradient != "" && m_CurrentColor != pose.Foreground)
            dirty = true;

        if (dirty)
        {
            m_GradientText = style.Gradient;
            m_CurrentColor = pose.Foreground;
            m_Gradient = null;
            if (m_GradientText != "")
            {
                m_Gradient = new DZWGradient;
                if (!m_Gradient.Parse(m_GradientText, pose))
                    m_Gradient = null;
            }

            m_Transpose = m_Gradient && m_Gradient.Horizontal;
        }
        else if (m_Gradient && m_Opacity != pose.Alpha)
            dirty = m_Gradient.UpdateOpacity(pose);

        m_Opacity = pose.Alpha;
        int w = actualW;
        int h = actualH;
        if (m_Transpose)
        {
            w = actualH;
            h = actualW;
        }

        for (int i = 0; i < 4; i++)
        {
            int side = i;
            int corner = i;
            if (m_Transpose)
            {
                side = 3 - i;
                if (i == 1 || i == 3)
                    corner = 4 - i;
            }

            int stroke = pose.Tint(pose.Stroke[side]);
            if (m_Stroke[i] != stroke || m_Border[i] != pose.Edge[side] || m_Radius[i] != pose.Corner[corner])
                dirty = true;

            m_Stroke[i] = stroke;
            m_Border[i] = pose.Edge[side];
            m_Radius[i] = pose.Corner[corner];
        }

        int color = pose.Tint(pose.Background);
        if (!dirty && m_Width == w && m_Height == h && m_Color == color)
            return;

        m_Width = w;
        m_Height = h;
        m_Color = color;
        if (m_Canvas)
            m_Canvas.Show(false, false);
        if (m_Fill)
            m_Fill.Show(false, false);

        if (w <= 0 || h <= 0 || (!m_Gradient && style.Border == 0 && (color & 0xff000000) == 0))
            return;

        if (!m_Gradient && pose.Radius == 0 && style.Border == 0)
        {
            if (!m_Fill)
                m_Fill = g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/fill.layout", parent);

            m_Fill.SetSize(w, h, false);
            m_Fill.SetColor(color);
            m_Fill.Show(true, false);
            return;
        }

        if (!m_Canvas)
            m_Canvas = CanvasWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/canvas.layout", parent));

        // Only enlarge the private drawing surface. The CSS box and clickable
        // area retain their size and the bottom/right half-pixels survive.
        m_Canvas.SetSize(actualW + 1, actualH + 1, false);
        m_Canvas.Show(true, false);
        m_Canvas.Clear();

        int top = Math.Max(m_Border[0], Math.Max(m_Radius[0], m_Radius[1]));
        int bottom = Math.Max(m_Border[2], Math.Max(m_Radius[2], m_Radius[3]));
        top = Math.Min(top, h - m_Border[2]);
        bottom = Math.Min(bottom, h - top);
        if (m_Gradient && m_Gradient.Diagonal)
            m_Gradient.PaintDiagonal(m_Canvas, pose, w, h, top, bottom);

        for (int first = 0; first < top; first++)
            ArcRow(first, false);

        for (int last = 0; last < bottom; last++)
            ArcRow(last, true);

        int limit = h - bottom;
        int body = limit - top;
        if (body <= 0)
            return;

        int x1 = m_Border[3];
        int x2 = w - m_Border[1];
        float y = top + body * 0.5;
        Span(0, x1, y, body, m_Stroke[3]);
        Span(x2, w, y, body, m_Stroke[1]);
        if (m_Gradient && m_Gradient.Diagonal)
            return;

        if (!m_Gradient)
        {
            Span(x1, x2, y, body, color);
            return;
        }

        // Coalesce neighboring rows with equal colors.
        int start = top;
        int previous = m_Gradient.At((start + 0.5) / h);
        for (int row = start + 1; row < limit; row++)
        {
            int next = m_Gradient.At((row + 0.5) / h);
            if (next != previous)
            {
                Span(x1, x2, (start + row) * 0.5, row - start, previous);
                start = row;
                previous = next;
            }
        }

        Span(x1, x2, (start + limit) * 0.5, limit - start, previous);
    }
}
