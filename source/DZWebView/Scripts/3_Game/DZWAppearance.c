// One unscaled pose shared by transitions and keyframes. The computed style
// and layout box are never overwritten while an animation is playing.
class DZWAppearance extends DZWTransform
{
    static const int INK = 1;
    static const int FILL = 2;
    static const int BORDER = 4;
    static const int ALPHA = 8;
    static const int TRANSFORM = 16;
    static const int SCALE = 32;
    static const int LEFT = 64;
    static const int TOP = 128;
    static const int WIDTH = 256;
    static const int HEIGHT = 512;
    static const int GEOMETRY = TRANSFORM | SCALE | LEFT | TOP | WIDTH | HEIGHT;

    int Foreground;
    int Background;
    int Stroke[4];
    float Opacity;
    float X;
    float Y;
    float W;
    float H;

    static int Property(string name)
    {
        switch (name)
        {
            case "color": return INK;
            case "background":
            case "background-color": return FILL;
            case "border":
            case "border-color": return BORDER;
            case "opacity": return ALPHA;
            case "transform": return TRANSFORM;
            case "scale": return SCALE;
            case "left": return LEFT;
            case "top": return TOP;
            case "width": return WIDTH;
            case "height": return HEIGHT;
            case "all": return 1023;
        }

        return 0;
    }

    void Capture(DZWNode node)
    {
        DZWStyle s = node.Style;
        Foreground = s.Foreground;
        Background = s.Background;
        for (int i = 0; i < 4; i++)
            Stroke[i] = s.Stroke[i];

        Opacity = s.Opacity;
        X = node.Box.X;
        Y = node.Box.Y;
        W = node.Box.W;
        H = node.Box.H;
        OffsetX = s.OffsetX;
        OffsetY = s.OffsetY;
        Angle = s.Angle;
        ScaleX = s.ScaleX;
        ScaleY = s.ScaleY;
        IndividualX = s.IndividualX;
        IndividualY = s.IndividualY;
    }

    void Copy(DZWAppearance source)
    {
        Foreground = source.Foreground;
        Background = source.Background;
        for (int i = 0; i < 4; i++)
            Stroke[i] = source.Stroke[i];

        Opacity = source.Opacity;
        X = source.X;
        Y = source.Y;
        W = source.W;
        H = source.H;
        OffsetX = source.OffsetX;
        OffsetY = source.OffsetY;
        Angle = source.Angle;
        ScaleX = source.ScaleX;
        ScaleY = source.ScaleY;
        IndividualX = source.IndividualX;
        IndividualY = source.IndividualY;
    }

    int Difference(DZWAppearance other, DZWNode node)
    {
        int mask = 0;
        if (Foreground != other.Foreground)
            mask |= INK;
        if (Background != other.Background && node.Style.Gradient == "")
            mask |= FILL;

        for (int i = 0; i < 4; i++)
        {
            if (node.Style.Edge[i] > 0 && Stroke[i] != other.Stroke[i])
                mask |= BORDER;
        }

        if (Opacity != other.Opacity)
            mask |= ALPHA;
        if (ScaleX != other.ScaleX || ScaleY != other.ScaleY || OffsetX != other.OffsetX || OffsetY != other.OffsetY || Angle != other.Angle)
            mask |= TRANSFORM;
        if (IndividualX != other.IndividualX || IndividualY != other.IndividualY)
            mask |= SCALE;
        if (X != other.X)
            mask |= LEFT;
        if (Y != other.Y)
            mask |= TOP;
        if (!node.IsText() && !node.Boxes.Count() && node.Tag != "input")
        {
            if (W != other.W)
                mask |= WIDTH;
            if (H != other.H)
                mask |= HEIGHT;
        }

        return mask;
    }

    void Interpolate(int mask, DZWAppearance a, DZWAppearance b, float t)
    {
        // Elastic and Bezier overshoot are meaningful for geometry. Clamp
        // bounded color channels and opacity before sending them to DayZ.
        if (mask & (INK | FILL | BORDER))
        {
            float mix = Math.Clamp(t, 0, 1);
            if (mask & INK)
                Foreground = DZWInk.Blend(a.Foreground, b.Foreground, 1 - mix, mix);
            if (mask & FILL)
                Background = DZWInk.Blend(a.Background, b.Background, 1 - mix, mix);
            if (mask & BORDER)
            {
                for (int i = 0; i < 4; i++)
                    Stroke[i] = DZWInk.Blend(a.Stroke[i], b.Stroke[i], 1 - mix, mix);
            }
        }

        if (mask & ALPHA)
            Opacity = Math.Clamp(Math.Lerp(a.Opacity, b.Opacity, t), 0, 1);
        if (mask & TRANSFORM)
        {
            OffsetX = Math.Lerp(a.OffsetX, b.OffsetX, t);
            OffsetY = Math.Lerp(a.OffsetY, b.OffsetY, t);
            Angle = Math.Lerp(a.Angle, b.Angle, t);
            ScaleX = Math.Max(0, Math.Lerp(a.ScaleX, b.ScaleX, t));
            ScaleY = Math.Max(0, Math.Lerp(a.ScaleY, b.ScaleY, t));
        }

        if (mask & SCALE)
        {
            IndividualX = Math.Max(0, Math.Lerp(a.IndividualX, b.IndividualX, t));
            IndividualY = Math.Max(0, Math.Lerp(a.IndividualY, b.IndividualY, t));
        }

        if (mask & LEFT)
            X = Math.Lerp(a.X, b.X, t);
        if (mask & TOP)
            Y = Math.Lerp(a.Y, b.Y, t);
        if (mask & WIDTH)
            W = Math.Max(0, Math.Lerp(a.W, b.W, t));
        if (mask & HEIGHT)
            H = Math.Max(0, Math.Lerp(a.H, b.H, t));
    }
}

// The resolved paint metrics of an entire subtree, in physical pixels.
class DZWPaint extends DZWAppearance
{
    float SX = 1;
    float SY = 1;
    float Zoom = 1;
    float Alpha = 1;
    // Retain the fraction discarded by the integral frame and clip bounds.
    // DayZ's filtered ImageWidget can sample at these subpixel coordinates.
    bool Smooth;
    float SubX;
    float SubY;
    float DrawW;
    float DrawH;
    bool Disc;
    int Edge[4];
    int Corner[4];
    int Radius;

    // Native media share the same pixel-snapped CSS content bounds.
    void PlaceContent(Widget target, DZWBox box, out int width, out int height)
    {
        int left = Math.Round(box.PL * SX);
        int top = Math.Round(box.PT * SY);
        width = Math.Max(0, box.PixelW - left - Math.Round(box.PR * SX));
        height = Math.Max(0, box.PixelH - top - Math.Round(box.PB * SY));
        target.SetPos(left, top, false);
        target.SetSize(width, height, false);
    }

    void PlacePreview(Widget target, DZWBox box)
    {
        int width, height;
        PlaceContent(target, box, width, height);
        target.SetAlpha(Alpha);
    }

    int Tint(int color)
    {
        if (Alpha == 1)
            return color;

        int originalAlpha = (color >> 24) & 255;
        int finalAlpha = Math.Round(originalAlpha * Alpha);
        return (finalAlpha << 24) | (color & 0x00ffffff);
    }
}
