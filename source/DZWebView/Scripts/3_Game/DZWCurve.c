// CSS timing functions map time (the x coordinate) to progress (y).
// The control points are parsed once. Y may overshoot the endpoints.
class DZWCurve
{
    protected bool m_Linear;
    protected float m_X1 = 0.25;
    protected float m_Y1 = 0.1;
    protected float m_X2 = 0.25;
    protected float m_Y2 = 1;
    protected float m_Cycles;
    protected float m_Decay = 7;
    protected int m_ElasticMode;

    static bool IsFunction(string term)
    {
        return term == "linear" || term == "ease" || term == "ease-in" || term == "ease-out" || term == "ease-in-out" || term.IndexOf("cubic-bezier(") == 0 || term == "elastic" || term == "elastic-in" || term == "elastic-out" || term == "elastic-in-out" || term.IndexOf("elastic(") == 0;
    }

    static bool IsTime(string term)
    {
        int n = term.Length();
        return n > 1 && term.Get(n - 1) == "s" && "0123456789.-+".Contains(term.Get(0));
    }

    static float Seconds(string term)
    {
        if (term.Contains("ms"))
            return term.ToFloat() * 0.001;

        return term.ToFloat();
    }

    void DZWCurve(string name)
    {
        if (name == "linear")
        {
            m_Linear = true;
            return;
        }

        if (name == "ease-in" || name == "ease-out" || name == "ease-in-out")
        {
            m_X1 = 0.42;
            m_Y1 = 0;
            m_X2 = 0.58;
            if (name == "ease-in")
                m_X2 = 1;
            if (name == "ease-out")
                m_X1 = 0;

            return;
        }

        array<string> args;
        int open = name.IndexOf("(");
        if (open > 0 && name.Length() > open + 2 && name.Get(name.Length() - 1) == ")")
        {
            args = new array<string>;
            DZWSource.SplitCSS(name.Substring(open + 1, name.Length() - open - 2), ",", args);
        }

        if (name.IndexOf("cubic-bezier(") == 0 && args && args.Count() == 4)
        {
            float x1 = args[0].ToFloat();
            float x2 = args[2].ToFloat();
            if (x1 < 0 || x1 > 1 || x2 < 0 || x2 > 1)
                return;

            m_X1 = x1;
            m_Y1 = args[1].ToFloat();
            m_X2 = x2;
            m_Y2 = args[3].ToFloat();
        }
        else if (name.IndexOf("elastic") == 0)
        {
            // DZWebView extension. Parameters are oscillations per duration
            // and the number of halvings of the displacement envelope.
            m_Cycles = 2.5;
            if (args && args.Count() > 0 && args[0].ToFloat() > 0)
                m_Cycles = args[0].ToFloat();

            if (args && args.Count() > 1 && args[1].ToFloat() > 0)
                m_Decay = args[1].ToFloat();

            if (name == "elastic-in")
                m_ElasticMode = 1;
            if (name == "elastic-in-out")
                m_ElasticMode = 2;
        }
    }

    protected float Elastic(float t)
    {
        return 1 - (1 - t) * Math.Pow(2, -m_Decay * t) * Math.Cos(Math.PI2 * m_Cycles * t);
    }

    float Evaluate(float t)
    {
        if (t <= 0)
            return 0;
        if (t >= 1)
            return 1;
        if (m_Linear)
            return t;

        if (m_Cycles > 0)
        {
            if (m_ElasticMode == 1)
                return 1 - Elastic(1 - t);
            if (m_ElasticMode == 2)
            {
                if (t < 0.5)
                    return 0.5 * (1 - Elastic(1 - t * 2));

                return 0.5 + 0.5 * Elastic(t * 2 - 1);
            }

            return Elastic(t);
        }

        // Solve x(u) = t. Keep the root bracketed for curves with flat
        // tangents, including cubic-bezier(1, ..., 0, ...).
        float lo = 0;
        float hi = 1;
        float u = t;
        float inv;
        for (int i = 0; i < 16; i++)
        {
            inv = 1 - u;
            float error = 3 * inv * u * (inv * m_X1 + u * m_X2) + u * u * u - t;
            if (Math.AbsFloat(error) < 0.0000001)
                break;

            if (error < 0)
                lo = u;
            else
                hi = u;

            float slope = 3 * (inv * inv * m_X1 + 2 * inv * u * (m_X2 - m_X1) + u * u * (1 - m_X2));
            if (slope > 0.00001)
                u -= error / slope;

            if (u <= lo || u >= hi)
                u = (lo + hi) * 0.5;
        }

        inv = 1 - u;
        return 3 * inv * u * (inv * m_Y1 + u * m_Y2) + u * u * u;
    }
}
