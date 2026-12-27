// Cropping and rounded image corners use UV rectangles from one cached PAA.
// DayZ applies a mask and CUSTOMUV to the same texture coordinates, so a
// separate alpha mask cannot follow arbitrary cover/position settings.
class DZWImage
{
    protected Widget m_Parent;
    protected int m_Sort;
    protected ref array<ImageWidget> m_Parts = new array<ImageWidget>;
    protected string m_Path;
    protected int m_Used;
    protected int m_Width;
    protected int m_Height;
    protected int m_X;
    protected int m_Y;
    protected float m_Left;
    protected float m_Top;
    protected float m_U;
    protected float m_V;
    protected int m_Color;
    protected bool m_UV;
    protected bool m_Loaded;
    protected int m_Alpha;

    void DZWImage(Widget parent, int sort)
    {
        m_Parent = parent;
        m_Sort = sort;
    }

    protected ImageWidget Part(int index)
    {
        if (index < m_Parts.Count())
            return m_Parts[index];

        ImageWidget part = ImageWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/image.layout", m_Parent));
        part.SetSort(m_Sort, false);
        if (part.LoadImageFile(0, m_Path))
        {
            part.SetImage(0);
            m_Loaded = true;
        }
        else if (!index)
            Print("[DZWebView] Cannot load image " + m_Path);

        m_Parts.Insert(part);
        return part;
    }

    protected void Strip(int x, int y, int w, int h, float coverage = 1)
    {
        if (w <= 0 || h <= 0 || coverage <= 0)
            return;

        ImageWidget pic = Part(m_Used);
        m_Used++;
        pic.Show(true, false);
        pic.SetPos(m_X + x, m_Y + y, false);
        pic.SetSize(w, h, false);
        int color = m_Color;
        if (coverage < 1)
        {
            int alpha = Math.Round(m_Alpha * coverage);
            color = (alpha << 24) | (m_Color & 0xffffff);
        }

        pic.SetColor(color);
        if (m_UV)
        {
            float uv[8];
            uv[0] = m_Left + x * m_U;
            uv[1] = m_Top + y * m_V;
            uv[2] = m_Left + (x + w) * m_U;
            uv[3] = uv[1];
            uv[4] = uv[2];
            uv[5] = m_Top + (y + h) * m_V;
            uv[6] = uv[0];
            uv[7] = uv[5];
            pic.SetFlags(WidgetFlags.CUSTOMUV, false);
            pic.SetUV(uv);
        }
        else
            pic.ClearFlags(WidgetFlags.CUSTOMUV, false);
    }

    protected void RoundedRow(int row, int y, float leftRadius, float rightRadius)
    {
        float left = DZWBackground.Inset(row + 0.5, leftRadius);
        float right = DZWBackground.Inset(row + 0.5, rightRadius);
        int x1 = Math.Ceil(left);
        int x2 = m_Width - Math.Ceil(right);
        Strip(x1 - 1, y, 1, 1, x1 - left);
        Strip(x1, y, x2 - x1, 1);
        Strip(x2, y, 1, 1, m_Width - x2 - right);
    }

    protected static float Position(string term, float free)
    {
        if (term == "left" || term == "top")
            return 0;
        if (term == "right" || term == "bottom")
            return free;
        if (term.Contains("%"))
            return free * term.ToFloat() * 0.01;
        if (term.Contains("px"))
            return term.ToFloat();

        return free * 0.5;
    }

    static void Align(string position, float freeX, float freeY, out float x, out float y)
    {
        string horizontal = "center";
        string vertical = "center";
        if (position != "")
        {
            array<string> terms = new array<string>;
            DZWStyle.Words(position, terms);
            horizontal = terms[0];
            if (terms.Count() > 1)
                vertical = terms[1];

            if (horizontal == "top" || horizontal == "bottom" || vertical == "left" || vertical == "right")
            {
                string swap = vertical;
                vertical = horizontal;
                horizontal = swap;
            }
        }
        x = Position(horizontal, freeX);
        y = Position(vertical, freeY);
    }

    void Paint(DZWNode node, bool background, DZWPaint pose)
    {
        DZWBox b = node.Box;
        DZWStyle s = node.Style;
        string path = node.ImagePath;
        string fit = s.Values.Get("object-fit");
        string position = s.Values.Get("object-position");
        m_X = Math.Round(b.PL * pose.SX);
        m_Y = Math.Round(b.PT * pose.SY);
        m_Width = b.PixelW - m_X - Math.Round(b.PR * pose.SX);
        m_Height = b.PixelH - m_Y - Math.Round(b.PB * pose.SY);
        m_Color = pose.Tint(pose.Foreground);
        if (background)
        {
            path = s.ImagePath;
            fit = s.Values.Get("background-size");
            position = s.Values.Get("background-position");
            m_X = pose.Edge[3];
            m_Y = pose.Edge[0];
            m_Width = b.PixelW - m_X - pose.Edge[1];
            m_Height = b.PixelH - m_Y - pose.Edge[2];
            m_Color = pose.Tint(0xffffffff);
        }

        m_Alpha = (m_Color >> 24) & 255;
        if (path != m_Path)
        {
            foreach (ImageWidget previous : m_Parts)
                previous.Unlink();

            m_Parts.Clear();
            m_Path = path;
            m_Loaded = false;
        }

        m_Used = 0;
        if (path != "" && m_Width > 0 && m_Height > 0 && m_Alpha > 0)
        {
            ImageWidget image = Part(0);
            if (m_Loaded)
            {
                int sx, sy;
                image.GetImageSize(0, sx, sy);
                if (s.Remote && s.Remote.Sizes.Contains(path))
                {
                    DZWImageSize natural = s.Remote.Sizes.Get(path);
                    sx = natural.Width;
                    sy = natural.Height;
                }
                // A filtered image can move a fraction of a pixel. Resolve
                // the fit against the continuous box before sizing it, so a
                // centered image does not change width in two-pixel jumps.
                bool smooth = pose.Smooth && !background && b.Radius == 0 && fit != "cover" && fit != "none";
                float availableW = m_Width;
                float availableH = m_Height;
                if (smooth)
                {
                    availableW = pose.DrawW - (b.PL + b.PR) * pose.SX;
                    availableH = pose.DrawH - (b.PT + b.PB) * pose.SY;
                }

                float w = availableW;
                float h = availableH;
                if (sx > 0 && sy > 0 && (fit == "contain" || fit == "cover" || fit == "none" || fit == "scale-down"))
                {
                    float scale = Math.Min(w / (sx * pose.SX), h / (sy * pose.SY));
                    if (fit == "cover")
                        scale = Math.Max(w / (sx * pose.SX), h / (sy * pose.SY));
                    if (fit == "none")
                        scale = 1;
                    if (fit == "scale-down")
                        scale = Math.Min(1, scale);

                    w = Math.Max(1, sx * scale * pose.SX);
                    h = Math.Max(1, sy * scale * pose.SY);
                }

                float x, y;
                Align(position, (availableW - w) / pose.SX, (availableH - h) / pose.SY, x, y);
                x *= pose.SX;
                y *= pose.SY;
                if (smooth)
                {
                    m_Used = 1;
                    image.ClearFlags(WidgetFlags.CUSTOMUV, false);
                    image.SetPos(pose.SubX + b.PL * pose.SX + x, pose.SubY + b.PT * pose.SY + y, false);
                    image.SetSize(w, h, false);
                    image.SetColor(m_Color);
                    image.Show(true, false);
                }
                else
                    Draw(node, pose, x, y, w, h);
            }
        }

        for (int i = m_Used; i < m_Parts.Count(); i++)
            m_Parts[i].Show(false, false);
    }

    protected void Draw(DZWNode node, DZWPaint pose, float x, float y, float w, float h)
    {
        // An image set already uses a sub-rectangle of a shared atlas.
        m_UV = m_Path.IndexOf("set:") != 0;
        if (!m_UV)
        {
            Strip(Math.Round(x), Math.Round(y), Math.Round(w), Math.Round(h));
            return;
        }

        int left = Math.Max(0, Math.Round(x));
        int top = Math.Max(0, Math.Round(y));
        int right = Math.Min(m_Width, Math.Round(x + w));
        int bottom = Math.Min(m_Height, Math.Round(y + h));
        m_Width = right - left;
        m_Height = bottom - top;
        if (m_Width <= 0 || m_Height <= 0)
            return;

        m_U = 1 / w;
        m_V = 1 / h;
        m_Left = Math.Max(0, -x * m_U);
        m_Top = Math.Max(0, -y * m_V);
        m_X += left;
        m_Y += top;
        DZWBox box = node.Box;
        int r[4];
        int limit = Math.Floor(Math.Min(m_Width, m_Height) * 0.5);
        int dx = Math.Max(0, box.PixelW - m_Width - m_X);
        int dy = Math.Max(0, box.PixelH - m_Height - m_Y);
        r[0] = Math.Clamp(pose.Corner[0] - Math.Max(m_X, m_Y), 0, limit);
        r[1] = Math.Clamp(pose.Corner[1] - Math.Max(dx, m_Y), 0, limit);
        r[2] = Math.Clamp(pose.Corner[2] - Math.Max(dx, dy), 0, limit);
        r[3] = Math.Clamp(pose.Corner[3] - Math.Max(m_X, dy), 0, limit);
        int head = Math.Max(r[0], r[1]);
        int foot = Math.Max(r[2], r[3]);
        for (int i = 0; i < head; i++)
            RoundedRow(i, i, r[0], r[1]);

        Strip(0, head, m_Width, m_Height - head - foot);
        for (int j = 0; j < foot; j++)
            RoundedRow(j, m_Height - j - 1, r[3], r[2]);
    }
}
