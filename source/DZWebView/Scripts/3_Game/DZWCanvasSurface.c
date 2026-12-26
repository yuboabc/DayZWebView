// Store logical primitives, not a tessellated copy of every scanline.
class DZWCanvasOp
{
    static const int LINE = 1;
    static const int RECT = 2;
    static const int SOLID_RECT = 3;
    static const int ARC = 4;
    static const int DISC = 5;
    static const int BEZIER = 6;
    static const int POLYGON = 7;
    static const int TEXT = 8;
    static const int IMAGE = 9;

    int Kind;
    int Color;
    float Weight;
    float X;
    float Y;
    // Box extent, line endpoint or circle radius, according to Kind.
    float W;
    float H;
    float Start;
    float Sweep;
    string Content;
    ref array<vector> Points;

    void DZWCanvasOp(int kind, int color, float weight, float x = 0, float y = 0, float w = 0, float h = 0)
    {
        Kind = kind;
        Color = color;
        Weight = weight;
        X = x;
        Y = y;
        W = w;
        H = h;
    }
}

class DZWCanvasLayer
{
    Widget Root;
    string Layout;
    string Source;
}

// One CanvasWidget per consecutive series of shapes. Native text and images
// split the series so that later shapes can also draw over them.
class DZWCanvasSurface : Managed
{
    protected Widget m_Clip;
    protected CanvasWidget m_Pen;
    protected DZWPaint m_Pose;
    protected ref array<ref DZWCanvasLayer> m_Layers = new array<ref DZWCanvasLayer>;
    protected int m_Used;
    protected int m_Width;
    protected int m_Height;
    protected float m_SX;
    protected float m_SY;
    protected float m_Zoom;
    protected float m_TextScale;
    protected float m_Alpha;
    // Integrate horizontal coverage exactly at eight heights per pixel. Only
    // one scanline is stored, independent of the canvas height or path length.
    protected static const int SAMPLES = 8;
    protected ref array<float> m_Edges = new array<float>;
    protected int m_First;
    protected int m_Last;
    protected ref array<ref array<vector>> m_Intervals = new array<ref array<vector>>;

    void DZWCanvasSurface(Widget clip)
    {
        for (int i = 0; i < SAMPLES; i++)
            m_Intervals.Insert(new array<vector>);
        m_Clip = clip;
        m_Clip.SetFlags(WidgetFlags.CLIPCHILDREN | WidgetFlags.IGNOREPOINTER, false);
    }

    bool Resize(DZWNode node, DZWPaint pose)
    {
        int width, height;
        pose.PlaceContent(m_Clip, node.Box, width, height);
        m_Pose = pose;
        float textScale = node.Style.Units.TextScale;
        if (width == m_Width && height == m_Height && m_Alpha == pose.Alpha && m_TextScale == textScale)
            return false;

        m_Width = width;
        m_Height = height;
        // DayZ 1.30 can return stale floats (including NaN) after Resize.
        // Initialise new entries explicitly before accumulating coverage.
        int oldSize = m_Edges.Count();
        m_Edges.Resize(width + 2);
        for (int i = oldSize; i < width + 2; i++)
            m_Edges[i] = 0;
        m_First = width;
        m_Last = 0;
        m_SX = 1.0 * width / node.ImageWidth;
        m_SY = 1.0 * height / node.ImageHeight;
        m_Zoom = Math.Min(m_SX, m_SY);
        m_TextScale = textScale;
        m_Alpha = pose.Alpha;
        return true;
    }

    vector Convert(float x, float y, bool toCanvas)
    {
        if (m_Zoom <= 0 || !m_Clip.IsVisibleHierarchy())
            return "-1 -1 0";

        float left, top;
        m_Clip.GetScreenPos(left, top);
        if (toCanvas)
            return Vector((x - left) / m_SX, (y - top) / m_SY, 0);
        return Vector(left + x * m_SX, top + y * m_SY, 0);
    }

    void Reset()
    {
        for (int i = 0; i < m_Used; i++)
        {
            Widget root = m_Layers[i].Root;
            CanvasWidget lines = CanvasWidget.Cast(root);
            if (lines)
                lines.Clear();
            root.Show(false);
        }
        m_Pen = null;
        m_Used = 0;
    }

    protected DZWCanvasLayer Layer(string layout)
    {
        if (m_Used == m_Layers.Count())
            m_Layers.Insert(new DZWCanvasLayer);

        DZWCanvasLayer layer = m_Layers[m_Used];
        if (layer.Layout != layout)
        {
            if (layer.Root)
                layer.Root.Unlink();
            layer.Layout = layout;
            layer.Source = "";
            layer.Root = g_Game.GetWorkspace().CreateWidgets(layout, m_Clip);
            layer.Root.SetSort(m_Used, false);
        }
        layer.Root.Show(true, false);
        m_Used++;
        return layer;
    }

    protected void Label(DZWCanvasOp op, float x, float y, float size, int color)
    {
        DZWCanvasLayer layer = Layer("DZWebView/gui/text.layout");
        TextWidget label = TextWidget.Cast(layer.Root);
        label.SetTextExactSize(Math.Max(1, Math.Round(size * m_TextScale)));
        label.SetColor(color);
        label.SetText(op.Content);
        int w, h;
        label.GetTextSize(w, h);
        int bleed = Math.Ceil(size * 0.5);
        label.SetPos(Math.Round(x), Math.Round(y) - bleed, false);
        label.SetSize(w + bleed, h + 2 * bleed);
    }

    protected void Picture(DZWCanvasOp op, float x, float y, int color)
    {
        DZWCanvasLayer layer = Layer("DZWebView/gui/image.layout");
        ImageWidget image = ImageWidget.Cast(layer.Root);
        if (layer.Source != op.Content)
        {
            if (!image.LoadImageFile(0, op.Content))
            {
                layer.Source = "";
                image.Show(false);
                return;
            }
            layer.Source = op.Content;
            image.SetImage(0);
        }
        image.SetColor(color);
        image.SetPos(x, y, false);
        image.SetSize(op.W * m_SX, op.H * m_SY);
    }

    // Store changes in coverage at the two endpoints, so a long solid span
    // costs the same as a short one until the final row is emitted.
    protected void Span(float left, float right, float coverage)
    {
        if (right <= left)
            return;
        int start = Math.Floor(left);
        int end = Math.Floor(right);
        float l = (left - start) * coverage;
        float r = (right - end) * coverage;
        m_Edges[start] = m_Edges[start] + coverage - l;
        m_Edges[start + 1] = m_Edges[start + 1] + l;
        m_Edges[end] = m_Edges[end] - coverage + r;
        m_Edges[end + 1] = m_Edges[end + 1] - r;
        m_First = Math.Min(m_First, start);
        m_Last = Math.Max(m_Last, end + 1);
    }

    // Merge adjacent equal-alpha pixels and composite each pixel only once.
    protected void EmitRow(int row, int color)
    {
        float coverage = 0;
        int opacity = (color >> 24) & 255;
        int previous = 0;
        int start = m_First;
        float y = row + 0.5;
        for (int x = m_First; x <= m_Last; x++)
        {
            coverage += m_Edges[x];
            m_Edges[x] = 0;
            int alpha = Math.Round(Math.Clamp(coverage, 0, 1) * opacity);
            if (alpha == previous)
                continue;
            if (previous > 0)
                m_Pen.DrawLine(start, y, x, y, 1, (previous << 24) | (color & 0x00ffffff));
            start = x;
            previous = alpha;
        }
        m_First = m_Width;
        m_Last = 0;
    }

    protected void RingRow(float left, float right, float x, float hole, float coverage)
    {
        if (hole <= 0)
        {
            Span(left, right, coverage);
            return;
        }
        Span(left, Math.Min(right, x - hole), coverage);
        Span(Math.Max(left, x + hole), right, coverage);
    }

    // Intersect the row with the clockwise side of a radial line.
    protected void Cut(float x, float dy, float cosine, float sine, inout float left, inout float right)
    {
        if (sine > 0.000001)
            right = Math.Min(right, x + dy * cosine / sine);
        else if (sine < -0.000001)
            left = Math.Max(left, x + dy * cosine / sine);
        else if (cosine * dy < 0)
            right = left;
    }

    // Scan conversion avoids the triangular gaps between thick line segments.
    // For a sweep over 180 degrees subtract the smaller complementary sector.
    protected void Ellipse(DZWCanvasOp op, float x, float y, float width, int color)
    {
        float rx = op.W * m_SX + width * 0.5;
        float ry = op.W * m_SY + width * 0.5;
        float innerX = rx - width;
        float innerY = ry - width;
        float sweep = Math.AbsFloat(op.Sweep);
        bool partial = op.Kind == DZWCanvasOp.ARC && sweep < Math.PI2 - 0.00001;
        bool invert = sweep > Math.PI;
        float cosA, sinA, cosB, sinB;
        if (partial)
        {
            float a = op.Start;
            float b = op.Start + op.Sweep;
            if ((op.Sweep < 0) != invert)
            {
                a = b;
                b = op.Start;
            }
            cosA = Math.Cos(a);
            sinA = Math.Sin(a);
            cosB = -Math.Cos(b);
            sinB = -Math.Sin(b);
        }
        int first = Math.Max(0, Math.Floor(y - ry));
        int limit = Math.Min(m_Height, Math.Ceil(y + ry));
        for (int row = first; row < limit; row++)
        {
            for (int sample = 0; sample < SAMPLES; sample++)
            {
                float top = Math.Max(row + 1.0 * sample / SAMPLES, y - ry);
                float bottom = Math.Min(row + (sample + 1.0) / SAMPLES, y + ry);
                if (top >= bottom)
                    continue;
                float coverage = bottom - top;
                float offset = (top + bottom) * 0.5 - y;
                float dy = offset / ry;
                float span = rx * Math.Sqrt(Math.Max(0, 1 - dy * dy));
                float left = Math.Max(0, x - span);
                float right = Math.Min(m_Width, x + span);
                if (right <= left)
                    continue;
                float hole = 0;
                if (width > 0 && innerX > 0 && Math.AbsFloat(offset) < innerY)
                    hole = innerX * Math.Sqrt(1 - offset * offset / (innerY * innerY));
                if (!partial)
                {
                    RingRow(left, right, x, hole, coverage);
                    continue;
                }

                float low = left;
                float high = right;
                float scaled = offset * m_SX / m_SY;
                Cut(x, scaled, cosA, sinA, low, high);
                Cut(x, scaled, cosB, sinB, low, high);
                if (!invert)
                    RingRow(low, high, x, hole, coverage);
                else if (low >= high)
                    RingRow(left, right, x, hole, coverage);
                else
                {
                    RingRow(left, low, x, hole, coverage);
                    RingRow(high, right, x, hole, coverage);
                }
            }
            EmitRow(row, color);
        }
    }

    // Non-overlapping spans keep translucent corners the same shade as edges.
    protected void Outline(float x, float y, float w, float h, float weight, int color)
    {
        float half = weight * 0.5;
        float left = x - half;
        float right = x + w + half;
        if (w <= weight || h <= weight)
        {
            m_Pen.DrawLine(left, y + h * 0.5, right, y + h * 0.5, h + weight, color);
            return;
        }
        m_Pen.DrawLine(left, y, right, y, weight, color);
        m_Pen.DrawLine(left, y + h, right, y + h, weight, color);
        m_Pen.DrawLine(x, y + half, x, y + h - half, weight, color);
        m_Pen.DrawLine(x + w, y + half, x + w, y + h - half, weight, color);
    }

    protected vector Pixel(vector point)
    {
        return Vector(point[0] * m_SX, point[1] * m_SY, 0);
    }

    // A stroke is the union of segments with round joins. Merge intersections
    // before accumulating alpha so that a bend cannot darken a translucent line.
    protected void StrokeInterval(array<vector> slices, float left, float right)
    {
        left = Math.Max(left, 0);
        right = Math.Min(right, m_Width);
        if (right <= left)
            return;
        for (int i = slices.Count() - 1; i >= 0; i--)
        {
            vector interval = slices[i];
            if (interval[1] < left || interval[0] > right)
                continue;
            left = Math.Min(left, interval[0]);
            right = Math.Max(right, interval[1]);
            slices.Remove(i);
        }
        slices.Insert(Vector(left, right, 0));
    }

    protected void Stroke(array<vector> points, float width, int color)
    {
        float radius = width * 0.5;
        float squared = radius * radius;
        float firstY = m_Height;
        float lastY = 0;
        foreach (vector point : points)
        {
            firstY = Math.Min(firstY, point[1] - radius);
            lastY = Math.Max(lastY, point[1] + radius);
        }

        int first = Math.Max(0, Math.Floor(firstY));
        int limit = Math.Min(m_Height, Math.Ceil(lastY));
        for (int row = first; row < limit; row++)
        {
            // Reject a segment once per row before sampling its endpoints.
            for (int i = 1; i < points.Count(); i++)
            {
                vector a = points[i - 1];
                vector b = points[i];
                if (a[1] > b[1])
                {
                    a = points[i];
                    b = points[i - 1];
                }
                if (row + 1 <= a[1] - radius || row >= b[1] + radius)
                    continue;
                float dx = b[0] - a[0];
                float dy = b[1] - a[1];
                float shift = 0;
                if (dy != 0)
                    shift = radius * dx / Math.Sqrt(dx * dx + dy * dy);
                for (int sample = 0; sample < SAMPLES; sample++)
                {
                    float y = row + (sample + 0.5) / SAMPLES;
                    if (y < a[1] - radius || y > b[1] + radius)
                        continue;

                    float offset = y - a[1];
                    if (dy == 0)
                    {
                        float cap = Math.Sqrt(Math.Max(0, squared - offset * offset));
                        StrokeInterval(m_Intervals[sample], Math.Min(a[0], b[0]) - cap, Math.Max(a[0], b[0]) + cap);
                        continue;
                    }
                    // Offset each side along the normal, clamping its contact
                    // point to the endpoint circles at the ends of the stroke.
                    float t0 = Math.Clamp((offset - shift) / dy, 0, 1);
                    float t1 = Math.Clamp((offset + shift) / dy, 0, 1);
                    float d0 = offset - t0 * dy;
                    float d1 = offset - t1 * dy;
                    float left = a[0] + dx * t0 - Math.Sqrt(Math.Max(0, squared - d0 * d0));
                    float right = a[0] + dx * t1 + Math.Sqrt(Math.Max(0, squared - d1 * d1));
                    StrokeInterval(m_Intervals[sample], left, right);
                }
            }
            foreach (array<vector> slices : m_Intervals)
            {
                foreach (vector interval : slices)
                    Span(interval[0], interval[1], 1.0 / SAMPLES);
                slices.Clear();
            }
            EmitRow(row, color);
        }
    }

    protected void Path(DZWCanvasOp op, float width, int color)
    {
        array<vector> points = new array<vector>;
        if (op.Kind == DZWCanvasOp.LINE)
        {
            points.Insert(Vector(op.X * m_SX, op.Y * m_SY, 0));
            points.Insert(Vector(op.W * m_SX, op.H * m_SY, 0));
            Stroke(points, width, color);
            return;
        }
        vector a = Pixel(op.Points[0]);
        points.Insert(a);
        vector b, c, d;
        int steps = op.Points.Count() - 1;
        if (op.Kind == DZWCanvasOp.BEZIER)
        {
            b = Pixel(op.Points[1]);
            c = Pixel(op.Points[2]);
            d = Pixel(op.Points[3]);
            float length = vector.Distance(a, b) + vector.Distance(b, c) + vector.Distance(c, d);
            steps = Math.Clamp(Math.Ceil(Math.Sqrt(length) * 2), 4, 512);
        }
        for (int i = 1; i <= steps; i++)
        {
            vector point;
            if (op.Kind == DZWCanvasOp.BEZIER)
            {
                float t = 1.0 * i / steps;
                float u = 1 - t;
                point = a * (u * u * u) + b * (3 * u * u * t) + c * (3 * u * t * t) + d * (t * t * t);
            }
            else
                point = Pixel(op.Points[i]);
            points.Insert(point);
        }
        Stroke(points, width, color);
    }

    void Draw(DZWCanvasOp op)
    {
        if (m_Zoom <= 0 || m_Alpha <= 0)
            return;

        float x = op.X * m_SX;
        float y = op.Y * m_SY;
        float w = op.W * m_SX;
        float h = op.H * m_SY;
        float weight = op.Weight * m_Zoom;
        // DrawLine does not inherit CanvasWidget alpha. Tint the ink once.
        int color = m_Pose.Tint(op.Color);
        if (op.Kind == DZWCanvasOp.TEXT || op.Kind == DZWCanvasOp.IMAGE)
        {
            m_Pen = null;
            if (op.Kind == DZWCanvasOp.TEXT)
                Label(op, x, y, weight, color);
            else
                Picture(op, x, y, color);
            return;
        }

        if (!m_Pen)
        {
            DZWCanvasLayer layer = Layer("DZWebView/gui/canvas.layout");
            m_Pen = CanvasWidget.Cast(layer.Root);
            m_Pen.SetSize(m_Width + 1, m_Height + 1);
        }

        switch (op.Kind)
        {
            case DZWCanvasOp.RECT:
                Outline(x, y, w, h, weight, color);
                break;
            case DZWCanvasOp.SOLID_RECT:
                m_Pen.DrawLine(x, y + h * 0.5, x + w, y + h * 0.5, h, color);
                break;
            case DZWCanvasOp.ARC:
                Ellipse(op, x, y, weight, color);
                break;
            case DZWCanvasOp.DISC:
                Ellipse(op, x, y, 0, color);
                break;
            case DZWCanvasOp.LINE:
            case DZWCanvasOp.BEZIER:
            case DZWCanvasOp.POLYGON:
                Path(op, weight, color);
                break;
        }
    }
}
