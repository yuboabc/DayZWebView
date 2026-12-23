// Only changed properties run. If a hover is interrupted, the next transition
// starts from the value on screen, even when the previous curve overshot.
class DZWTransition
{
    ref DZWAppearance From = new DZWAppearance;
    ref DZWAppearance To = new DZWAppearance;
    ref DZWAppearance Current = new DZWAppearance;
    int Mask;
    protected ref array<ref DZWTiming> m_Tracks = new array<ref DZWTiming>;
    protected float m_End;
    protected float m_Elapsed;

    void DZWTransition(DZWNode node, DZWAppearance origin)
    {
        From.Copy(origin);
        To.Capture(node);
        int changed = From.Difference(To, node);
        if (!changed)
            return;

        array<ref DZWTiming> rules = node.Style.Transitions;
        for (int i = rules.Count() - 1; i >= 0; i--)
        {
            DZWTiming rule = rules[i];
            int properties = changed & DZWAppearance.Property(rule.Name);
            if (!properties)
                continue;

            // Later matching rules override 'all', including explicit 0s.
            changed &= ~properties;
            if (rule.Duration + rule.Delay <= 0)
                continue;

            rule.Mask = properties;
            Mask |= properties;
            m_Tracks.Insert(rule);
            m_End = Math.Max(m_End, rule.Delay + rule.Duration);
        }
    }

    bool Sample(float dt)
    {
        m_Elapsed += dt;
        Current.Copy(To);
        if (m_Elapsed >= m_End)
            return false;

        foreach (DZWTiming track : m_Tracks)
        {
            float t = 0;
            if (m_Elapsed >= track.Delay)
            {
                t = 1;
                if (track.Duration > 0)
                    t = track.Curve.Evaluate((m_Elapsed - track.Delay) / track.Duration);
            }

            Current.Interpolate(track.Mask, From, To, t);
        }

        return true;
    }
}
