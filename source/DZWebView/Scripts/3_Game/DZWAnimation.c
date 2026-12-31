// A stop only participates in the properties it declares. An opacity key
// at 50% must not introduce a new transform segment at that offset.
class DZWStop extends DZWAppearance
{
    float Offset;
    int Mask;
    ref DZWCurve Curve;

    void Resolve(DZWKey key, DZWNode node)
    {
        Offset = key.Offset;
        Capture(node);
        DZWStyle s = node.Style;
        DZWBox b = node.Box;
        foreach (DZWDeclaration item : key.Properties)
        {
            string value = item.Raw;
            if (value.Contains("var("))
                value = s.Variables(value);

            if (value == "")
                continue;

            string name = item.Name;
            if (name == "animation-timing-function")
            {
                Curve = new DZWCurve(value);
                continue;
            }

            int property = DZWAppearance.Property(name);
            float basis;
            if (property == LEFT || property == WIDTH)
            {
                basis = s.Units.Width;
                if (!s.Fixed)
                    basis = node.Parent.Box.InnerW();
            }
            else if (property == TOP || property == HEIGHT)
            {
                basis = s.Units.Height;
                if (!s.Fixed)
                    basis = node.Parent.Box.InnerH();
            }
            if (property == ALPHA)
                Opacity = Math.Clamp(s.Units.Pixels(value, 1, s.Font, 1), 0, 1);
            else if (property == TRANSFORM)
                ReadTransform(value, s.Units, b, s.Font);
            else if (property == SCALE)
                ReadScale(value, s.Units, s.Font);
            else if (property == INK)
                Foreground = DZWUnits.Color(value, s.Foreground);
            else if (property == FILL && s.Gradient == "")
                Background = DZWUnits.Color(value, s.Background);
            else if (name == "border-color")
            {
                array<string> colors = new array<string>;
                DZWStyle.Words(value, colors);
                if (!colors.Count())
                    continue;

                Stroke[0] = DZWUnits.Color(colors[0], s.Foreground);
                Stroke[1] = Stroke[0];
                Stroke[2] = Stroke[0];
                if (colors.Count() >= 2)
                    Stroke[1] = DZWUnits.Color(colors[1], s.Foreground);
                if (colors.Count() >= 3)
                    Stroke[2] = DZWUnits.Color(colors[2], s.Foreground);

                Stroke[3] = Stroke[1];
                if (colors.Count() >= 4)
                    Stroke[3] = DZWUnits.Color(colors[3], s.Foreground);
            }
            else if ((property == LEFT || property == TOP) && s.Absolute)
            {
                if (property == LEFT)
                    X = b.ML + s.Units.Pixels(value, basis, s.Font);
                else
                    Y = b.MT + s.Units.Pixels(value, basis, s.Font);
            }
            else if ((property == WIDTH || property == HEIGHT) && !node.IsText() && !node.Boxes.Count() && node.Tag != "input")
            {
                if (property == WIDTH)
                {
                    W = s.Units.Pixels(value, basis, s.Font, b.W);
                    if (s.ContentBox)
                        W += b.PL + b.PR;

                    W = Math.Clamp(W, b.MinW, b.MaxW);
                }
                else
                {
                    H = s.Units.Pixels(value, basis, s.Font, b.H);
                    if (s.ContentBox)
                        H += b.PT + b.PB;

                    H = Math.Clamp(H, b.MinH, b.MaxH);
                }
            }
            else
                continue;

            Mask |= property;
        }
    }
}

class DZWSegment
{
    ref DZWStop Start;
    ref DZWStop End;
    ref DZWCurve Curve;
    int Mask;
}

class DZWAnimation
{
    ref DZWAnimationSpec Spec;
    int Mask;
    float Elapsed;
    protected ref array<ref DZWSegment> m_Segments = new array<ref DZWSegment>;

    void DZWAnimation(DZWNode node, DZWAnimationSpec spec, float elapsed)
    {
        Spec = spec;
        Elapsed = elapsed;
        DZWStop first = new DZWStop;
        first.Capture(node);
        DZWStop last = new DZWStop;
        last.Capture(node);
        last.Offset = 1;
        array<ref DZWStop> stops = new array<ref DZWStop>;
        foreach (DZWKey key : spec.Sequence.Keys)
        {
            DZWStop stop = new DZWStop;
            stop.Resolve(key, node);
            Mask |= stop.Mask;
            if (stop.Offset == 0)
                first.Curve = stop.Curve;

            stops.Insert(stop);
        }

        // Supply missing endpoints from the underlying style. Properties
        // sharing adjacent stops are interpolated with one curve evaluation.
        for (int bit = 1; bit <= Mask; bit *= 2)
        {
            if (!(Mask & bit))
                continue;

            DZWStop previous = first;
            foreach (DZWStop next : stops)
            {
                if (!(next.Mask & bit))
                    continue;

                if (previous.Offset < next.Offset)
                    Connect(previous, next, bit);

                previous = next;
            }

            if (previous.Offset < 1)
                Connect(previous, last, bit);
        }
    }

    protected void Connect(DZWStop a, DZWStop b, int property)
    {
        foreach (DZWSegment pair : m_Segments)
        {
            if (pair.Start == a && pair.End == b)
            {
                pair.Mask |= property;
                return;
            }
        }

        DZWSegment segment = new DZWSegment;
        segment.Start = a;
        segment.End = b;
        segment.Mask = property;
        segment.Curve = a.Curve;
        if (!segment.Curve)
            segment.Curve = Spec.Curve;

        m_Segments.Insert(segment);
    }

    // Apply paused or filled poses even when they no longer need GUI ticks.
    bool Sample(float dt, DZWAppearance output)
    {
        if (!m_Segments.Count())
            return false;

        if (!Spec.Paused)
            Elapsed += dt;

        float localTime = Elapsed - Spec.Delay;
        float duration = Spec.Duration;
        bool running = !Spec.Paused;
        float progress = 0;
        int cycle = 0;
        if (localTime < 0)
        {
            if (!Spec.Backwards)
                return running;
        }
        else if (duration <= 0 || (Spec.Count >= 0 && localTime >= duration * Spec.Count))
        {
            if (!Spec.Forwards)
                return false;

            running = false;
            float repeats = Spec.Count;
            if (repeats < 0)
                repeats = 1;

            cycle = Math.Max(0, Math.Ceil(repeats) - 1);
            progress = repeats - cycle;
        }
        else
        {
            // Only the parity matters for endless loops. Keep long-running
            // indicators precise without accumulating every elapsed second.
            if (Spec.Count < 0 && localTime >= 2 * duration && Elapsed >= 2 * duration)
            {
                float pairs = Math.Floor(Math.Min(Elapsed, localTime) / (2 * duration));
                Elapsed -= pairs * (2 * duration);
                localTime = Elapsed - Spec.Delay;
            }

            cycle = Math.Floor(localTime / duration);
            progress = localTime / duration - cycle;
        }

        bool reverse = Spec.Reverse;
        if (Spec.Alternate && cycle % 2 == 1)
            reverse = !reverse;
        if (reverse)
            progress = 1 - progress;

        foreach (DZWSegment segment : m_Segments)
        {
            if (progress < segment.Start.Offset || progress > segment.End.Offset)
                continue;

            float t = (progress - segment.Start.Offset) / (segment.End.Offset - segment.Start.Offset);
            output.Interpolate(segment.Mask, segment.Start, segment.End, segment.Curve.Evaluate(t));
        }

        return running;
    }
}
