// A canvas belongs to its HTML node. The current surface belongs to the
// visual, so scrolling a row out of the window releases its native widgets.
class DZWebCanvas : Managed
{
    protected int m_Width;
    protected int m_Height;
    protected string m_Folder;
    protected DZWRemoteResources m_Remote;
    protected DZWCanvasSurface m_Surface;
    protected ref array<ref DZWCanvasOp> m_Commands = new array<ref DZWCanvasOp>;

    void DZWebCanvas(int width, int height, string folder, DZWRemoteResources remote)
    {
        m_Width = width;
        m_Height = height;
        m_Folder = folder;
        m_Remote = remote;
    }

    static int Dimension(string value)
    {
        value.TrimInPlace();
        for (int i = 0; i < value.Length(); i++)
        {
            if (!"0123456789".Contains(value.Get(i)))
                return 0;
        }
        return value.ToInt();
    }

    void Paint(DZWCanvasSurface surface, DZWNode node, DZWPaint pose)
    {
        m_Surface = surface;
        if (!surface.Resize(node, pose))
            return;

        surface.Reset();
        foreach (DZWCanvasOp op : m_Commands)
            surface.Draw(op);
    }

    protected void Submit(DZWCanvasOp op)
    {
        if (op.Weight <= 0 || (op.Color & 0xff000000) == 0)
            return;

        m_Commands.Insert(op);
        if (m_Surface)
            m_Surface.Draw(op);
    }

    int GetWidth()
    {
        return m_Width;
    }

    int GetHeight()
    {
        return m_Height;
    }

    vector ScreenToCanvas(float x, float y)
    {
        if (!m_Surface)
            return "-1 -1 0";
        return m_Surface.Convert(x, y, true);
    }

    vector CanvasToScreen(float x, float y)
    {
        if (!m_Surface)
            return "-1 -1 0";
        return m_Surface.Convert(x, y, false);
    }

    void Clear()
    {
        m_Commands.Clear();
        if (m_Surface)
            m_Surface.Reset();
    }

    void DrawLine(float x1, float y1, float x2, float y2, float width, int color)
    {
        Submit(new DZWCanvasOp(DZWCanvasOp.LINE, color, width, x1, y1, x2, y2));
    }

    void DrawRect(float x, float y, float width, float height, float lineWidth, int color)
    {
        if (width > 0 && height > 0)
            Submit(new DZWCanvasOp(DZWCanvasOp.RECT, color, lineWidth, x, y, width, height));
    }

    void FillRect(float x, float y, float width, float height, int color)
    {
        if (width > 0 && height > 0)
            Submit(new DZWCanvasOp(DZWCanvasOp.SOLID_RECT, color, 1, x, y, width, height));
    }

    void DrawCircle(float x, float y, float radius, float width, int color)
    {
        DrawArc(x, y, radius, 0, 360, width, color);
    }

    void FillCircle(float x, float y, float radius, int color)
    {
        if (radius > 0)
            Submit(new DZWCanvasOp(DZWCanvasOp.DISC, color, 1, x, y, radius));
    }

    // Positive angles turn clockwise because the Y axis points down.
    void DrawArc(float x, float y, float radius, float startAngle, float endAngle, float width, int color)
    {
        if (radius <= 0 || startAngle == endAngle)
            return;

        DZWCanvasOp op = new DZWCanvasOp(DZWCanvasOp.ARC, color, width, x, y, radius);
        op.Start = startAngle * Math.DEG2RAD;
        op.Sweep = Math.Clamp(endAngle - startAngle, -360, 360) * Math.DEG2RAD;
        Submit(op);
    }

    void DrawBezier(vector start, vector controlA, vector controlB, vector finish, float width, int color)
    {
        DZWCanvasOp op = new DZWCanvasOp(DZWCanvasOp.BEZIER, color, width);
        op.Points = new array<vector>;
        op.Points.Insert(start);
        op.Points.Insert(controlA);
        op.Points.Insert(controlB);
        op.Points.Insert(finish);
        Submit(op);
    }

    void DrawPolygon(array<vector> points, float width, int color, bool closed = true)
    {
        if (!points || points.Count() < 2)
            return;

        DZWCanvasOp op = new DZWCanvasOp(DZWCanvasOp.POLYGON, color, width);
        op.Points = new array<vector>;
        op.Points.Copy(points);
        if (closed && points.Count() > 2 && points[0] != points[points.Count() - 1])
            op.Points.Insert(points[0]);
        Submit(op);
    }

    void DrawText(string text, float x, float y, float size, int color)
    {
        if (text == "")
            return;

        DZWCanvasOp op = new DZWCanvasOp(DZWCanvasOp.TEXT, color, size, x, y);
        op.Content = text;
        Submit(op);
    }

    bool DrawImage(string source, float x, float y, float width, float height, int color = 0xffffffff)
    {
        if (width <= 0 || height <= 0)
            return false;

        string path = DZWSource.ResolveImage(m_Folder, source, m_Remote);
        if (path == "")
            return false;

        DZWCanvasOp op = new DZWCanvasOp(DZWCanvasOp.IMAGE, color, 1, x, y, width, height);
        op.Content = path;
        Submit(op);
        return true;
    }
}
