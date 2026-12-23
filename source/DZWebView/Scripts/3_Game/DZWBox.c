// All coordinates are local physical pixels. Width and height include the
// border. PL/PR/PT/PB are the distances from the border box to the content box.
class DZWBox
{
    float X;
    float Y;
    float W;
    float H;
    int PixelW;
    int PixelH;
    float ML;
    float MR;
    float MT;
    float MB;
    float PL;
    float PR;
    float PT;
    float PB;
    float Width;
    float Height;
    float MinW;
    float MaxW;
    float MinH;
    float MaxH;
    float Radius;
    int Corner[4];
    float ContentH;
    float ScrollY;
    float ScrollMax;
    bool Windowed;
    float ScrollPadding;
    float ScrollMargin;
    ref array<DZWNode> StickyItems;
    float StickyStart;
    float StickyTravel;
    float StickyShift;
    ref array<float> SnapPoints;
    ref DZWParagraph Paragraph;
    ref DZWTable Table;
    bool MetricsDirty = true;
    bool IntrinsicDirty = true;
    bool LayoutDirty = true;
    bool PaintDirty = true;
    bool VisitChildren = true;
    float RequestedW;
    float RequestedH;
    float NaturalLimit;
    float NaturalContent;
    protected float m_ParentW;
    protected float m_ParentH;

    float InnerW()
    {
        return Math.Max(0, W - PL - PR);
    }

    float InnerH()
    {
        return Math.Max(0, H - PT - PB);
    }

    // Snap targets are computed after flex/grid placement and exclude hidden
    // children. Keep the two ends reachable even if no item aligns there.
    float Snap(float target, int direction = 0)
    {
        target = Math.Clamp(target, 0, ScrollMax);
        if (!SnapPoints || !SnapPoints.Count())
            return target;

        float nearest = 0;
        if (direction > 0 || (direction == 0 && target > ScrollMax * 0.5))
            nearest = ScrollMax;

        foreach (float point : SnapPoints)
        {
            if (direction > 0 && point <= ScrollY + 0.5)
                continue;
            if (direction < 0 && point >= ScrollY - 0.5)
                continue;
            if (Math.AbsFloat(point - target) < Math.AbsFloat(nearest - target))
                nearest = point;
        }

        return nearest;
    }

    void Resolve(DZWNode node, DZWUnits units, float parentW, float parentH)
    {
        if (!MetricsDirty && m_ParentW == parentW && m_ParentH == parentH)
            return;

        m_ParentW = parentW;
        m_ParentH = parentH;
        MetricsDirty = false;
        LayoutDirty = true;
        PaintDirty = true;
        DZWStyle style = node.Style;
        map<string, string> v = style.Values;
        int font = style.Font;
        ML = units.Pixels(v.Get("margin-left"), parentW, font);
        MR = units.Pixels(v.Get("margin-right"), parentW, font);
        MT = units.Pixels(v.Get("margin-top"), parentW, font);
        MB = units.Pixels(v.Get("margin-bottom"), parentW, font);
        ScrollPadding = units.Pixels(v.Get("scroll-padding-top"), parentH, font);
        ScrollMargin = units.Pixels(v.Get("scroll-margin-top"), parentH, font);
        PL = style.Edge[3] + Math.Max(0, units.Pixels(v.Get("padding-left"), parentW, font));
        PR = style.Edge[1] + Math.Max(0, units.Pixels(v.Get("padding-right"), parentW, font));
        PT = style.Edge[0] + Math.Max(0, units.Pixels(v.Get("padding-top"), parentW, font));
        PB = style.Edge[2] + Math.Max(0, units.Pixels(v.Get("padding-bottom"), parentW, font));
        float extraW = 0;
        float extraH = 0;
        if (style.ContentBox)
        {
            extraW = PL + PR;
            extraH = PT + PB;
        }

        MinW = Math.Max(PL + PR, units.Pixels(v.Get("min-width"), parentW, font) + extraW);
        MaxW = Math.Max(MinW, units.Pixels(v.Get("max-width"), parentW, font, 1000000) + extraW);
        MinH = Math.Max(PT + PB, units.Pixels(v.Get("min-height"), parentH, font) + extraH);
        MaxH = Math.Max(MinH, units.Pixels(v.Get("max-height"), parentH, font, 1000000) + extraH);
        Width = units.Pixels(v.Get("width"), parentW, font, -1);
        Height = units.Pixels(v.Get("height"), parentH, font, -1);
        if (Width >= 0)
            Width = Math.Clamp(Width + extraW, MinW, MaxW);
        if (Height >= 0)
            Height = Math.Clamp(Height + extraH, MinH, MaxH);
    }
}

