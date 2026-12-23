// Both antialiasing and CSS gradients interpolate premultiplied color.
// CanvasWidget expects straight ARGB, so convert back once at the end.
class DZWInk
{
    static int Blend(int first, int second, float firstWeight, float secondWeight)
    {
        int firstAlpha = (first >> 24) & 255;
        int secondAlpha = (second >> 24) & 255;
        float a = firstWeight * firstAlpha;
        float b = secondWeight * secondAlpha;
        float alpha = a + b;
        if (alpha < 0.5)
            return 0;

        int opacity = Math.Round(alpha);
        if (a == 0)
            return (opacity << 24) | (second & 0xffffff);
        if (b == 0)
            return (opacity << 24) | (first & 0xffffff);

        float t = b / alpha;
        int r1 = (first >> 16) & 255;
        int g1 = (first >> 8) & 255;
        int b1 = first & 255;
        int r2 = (second >> 16) & 255;
        int g2 = (second >> 8) & 255;
        int b2 = second & 255;
        return ARGB(opacity, Math.Round(Math.Lerp(r1, r2, t)), Math.Round(Math.Lerp(g1, g2, t)), Math.Round(Math.Lerp(b1, b2, t)));
    }
}

class DZWGradient
{
    bool Horizontal;
    bool Diagonal;
    protected float m_AxisX;
    protected float m_AxisY;
    protected bool m_Corner;
    protected bool m_Flip;
    protected ref array<float> m_Positions = new array<float>;
    protected ref array<int> m_Stops = new array<int>;
    protected ref array<int> m_Colors = new array<int>;

    bool Parse(string raw, DZWPaint style)
    {
        array<string> stops = new array<string>;
        DZWSource.SplitCSS(raw.Substring(16, raw.Length() - 17), ",", stops);
        if (stops.Count() < 2)
            return false;

        string dir = stops[0];
        if (dir.IndexOf("to ") == 0)
        {
            Horizontal = dir == "to right" || dir == "to left";
            m_Flip = dir == "to top" || dir == "to left";
            if (!Horizontal && !m_Flip && dir != "to bottom")
            {
                Diagonal = true;
                m_Corner = true;
                m_AxisX = 1;
                m_AxisY = 1;
                if (dir.Contains("left"))
                    m_AxisX = -1;
                if (dir.Contains("top"))
                    m_AxisY = -1;
            }

            stops.RemoveOrdered(0);
        }
        else if (!dir.Contains("(") && (dir.Contains("deg") || dir.Contains("rad") || dir.Contains("turn")))
        {
            float angle = dir.ToFloat();
            if (dir.Contains("turn"))
                angle *= Math.PI2;
            else if (dir.Contains("deg"))
                angle *= Math.DEG2RAD;

            m_AxisX = Math.Sin(angle);
            m_AxisY = -Math.Cos(angle);
            Horizontal = Math.AbsFloat(m_AxisY) < 0.0001;
            Diagonal = !Horizontal && Math.AbsFloat(m_AxisX) > 0.0001;
            if (Horizontal)
                m_Flip = m_AxisX < 0;
            else if (!Diagonal)
                m_Flip = m_AxisY < 0;

            stops.RemoveOrdered(0);
        }

        if (stops.Count() < 2)
            return false;

        int previous = 0;
        foreach (int index, string stop : stops)
        {
            array<string> fields = new array<string>;
            DZWStyle.Words(stop, fields);
            if (fields.Count() == 0 || fields.Count() > 3)
                return false;

            int color = DZWUnits.Color(fields[0], style.Foreground);
            int stopCount = Math.Max(1, fields.Count() - 1);
            for (int part = 0; part < stopCount; part++)
            {
                int target = m_Colors.Count();
                m_Stops.Insert(color);
                m_Colors.Insert(style.Tint(color));
                m_Positions.Insert(0);
                float position = 0;
                if (fields.Count() >= 2)
                {
                    string place = fields[part + 1];
                    if (!place.Contains("%") && place != "0")
                        return false;

                    position = place.ToFloat() * 0.01;
                }
                else if (index == stops.Count() - 1)
                    position = 1;
                else if (index != 0)
                    continue;

                float start = m_Positions[previous];
                if (target > 0)
                    position = Math.Max(start, position);
                m_Positions[target] = position;
                for (int j = previous + 1; j < target; j++)
                    m_Positions[j] = start + (position - start) * (j - previous) / (target - previous);

                previous = target;
            }
        }

        return true;
    }

    // A parent opacity animation changes the colors, never the CSS stops.
    // Reuse the parsed angles and positions and only update affected pixels.
    bool UpdateOpacity(DZWPaint pose)
    {
        bool changed = false;
        foreach (int i, int original : m_Stops)
        {
            int tinted = pose.Tint(original);
            if (m_Colors[i] != tinted)
            {
                m_Colors[i] = tinted;
                changed = true;
            }
        }

        return changed;
    }

    int At(float t)
    {
        if (m_Flip)
            t = 1 - t;

        if (t < m_Positions[0])
            return m_Colors[0];

        for (int i = 1; i < m_Positions.Count(); i++)
        {
            if (t >= m_Positions[i])
                continue;

            float start = m_Positions[i - 1];
            float amount = (t - start) / (m_Positions[i] - start);
            return DZWInk.Blend(m_Colors[i - 1], m_Colors[i], 1 - amount, amount);
        }

        return m_Colors[m_Colors.Count() - 1];
    }

    protected float m_U;
    protected float m_V;
    protected float m_Start;
    protected float m_Span;
    protected float m_Step;

    int Sample(float x, float y)
    {
        return At((x * m_U + y * m_V - m_Start) / m_Span);
    }

    // Adjacent bands never cross into the corner patches. The latter use
    // exactly the same pixel coverage as solid backgrounds.
    protected void Band(CanvasWidget canvas, float x, float y, int color, float x1, float y1, float x2, float y2)
    {
        if (x2 <= x1 || y2 <= y1)
            return;

        float left = (x1 - x) / m_V;
        float right = (x2 - x) / m_V;
        float top = (y - y1) / m_U;
        float bottom = (y - y2) / m_U;
        float a = Math.Max(Math.Min(left, right), Math.Min(top, bottom));
        float b = Math.Min(Math.Max(left, right), Math.Max(top, bottom));
        if (b > a)
            canvas.DrawLine(x + a * m_V, y - a * m_U, x + b * m_V, y - b * m_U, m_Step, color);
    }

    void PaintDiagonal(CanvasWidget canvas, DZWPaint style, float w, float h, int head, int foot)
    {
        float u = m_AxisX;
        float v = m_AxisY;
        if (m_Corner)
        {
            float len = Math.Sqrt(w * w + h * h);
            u *= h / len;
            v *= w / len;
        }

        // Pixel centers have half-integer coordinates. Approximate the axis
        // with a short integer vector and put strip boundaries halfway between
        // the projected centers. Neighbors then share no pixel, even at 45°.
        int ix = 1;
        int iy = 1;
        float best = 1;
        for (int length = 1; length <= 56; length++)
        {
            int ax = Math.Round(u * length);
            int ay = Math.Round(v * length);
            if (ax == 0 || ay == 0)
                continue;

            float error = Math.AbsFloat(ax * v - ay * u) / length;
            if (error < best)
            {
                ix = ax;
                iy = ay;
                best = error;
            }
        }

        if (best == 1)
        {
            ix = Math.Round(u * 55);
            iy = Math.Round(v * 55);
            if (ix == 0)
            {
                ix = 1;
                if (u < 0)
                    ix = -1;
            }
            if (iy == 0)
            {
                iy = 1;
                if (v < 0)
                    iy = -1;
            }
        }

        float norm = Math.Sqrt(ix * ix + iy * iy);
        u = ix / norm;
        v = iy / norm;
        m_U = u;
        m_V = v;
        m_Span = Math.AbsFloat(w * u) + Math.AbsFloat(h * v);
        m_Step = Math.Floor(norm) / norm;
        m_Start = Math.Min(0, w * u) + Math.Min(0, h * v);
        float shift = 0;
        if ((ix + iy) % 2 == 0)
            shift = 0.5 / norm;

        int x1 = style.Edge[3];
        int x2 = w - style.Edge[1];
        int topX = Math.Max(x1, style.Corner[0]);
        int topEnd = Math.Min(x2, w - style.Corner[1]);
        int bottomX = Math.Max(x1, style.Corner[3]);
        int bottomEnd = Math.Min(x2, w - style.Corner[2]);
        int count = Math.Ceil((m_Span + shift) / m_Step);
        for (int i = 0; i < count; i++)
        {
            float distance = m_Start + (i + 0.5) * m_Step - shift;
            float x = distance * u;
            float y = distance * v;
            int color = At((distance - m_Start) / m_Span);
            Band(canvas, x, y, color, x1, head, x2, h - foot);
            if (head > style.Edge[0])
                Band(canvas, x, y, color, topX, style.Edge[0], topEnd, head);
            if (foot > style.Edge[2])
                Band(canvas, x, y, color, bottomX, h - foot, bottomEnd, h - style.Edge[2]);
        }
    }
}
