// Shared parsing for animation and transition. Expand shorthands in the
// cascade so that later longhand declarations and !important work normally.
class DZWTiming
{
    string Name;
    float Duration;
    float Delay;
    ref DZWCurve Curve;
    int Mask;

    static void Expand(DZWStyle style, string property, string value, bool important)
    {
        bool animation = property == "animation";
        string prefix = property + "-";
        string names;
        string durations;
        string delays;
        string easings;
        string counts;
        string directions;
        string fills;
        string states;
        array<string> groups = new array<string>;
        DZWSource.SplitCSS(value, ",", groups);
        foreach (string group : groups)
        {
            string name = "all";
            if (animation)
                name = "none";

            string duration = "0s";
            string delay = "0s";
            string easing = "ease";
            string count = "1";
            string direction = "normal";
            string fill = "none";
            string state = "running";
            bool timed = false;
            array<string> terms = new array<string>;
            DZWStyle.Words(group, terms);
            foreach (string term : terms)
            {
                if (DZWCurve.IsTime(term))
                {
                    if (timed)
                        delay = term;
                    else
                        duration = term;

                    timed = true;
                }
                else if (DZWCurve.IsFunction(term))
                    easing = term;
                else if (animation && (term == "infinite" || "0123456789.".Contains(term.Get(0))))
                    count = term;
                else if (animation && (term == "normal" || term == "reverse" || term == "alternate" || term == "alternate-reverse"))
                    direction = term;
                else if (animation && (term == "both" || term == "forwards" || term == "backwards" || term == "none"))
                    fill = term;
                else if (animation && (term == "running" || term == "paused"))
                    state = term;
                else
                    name = term;
            }

            string sep = "";
            if (names != "")
                sep = ",";

            names += sep + name;
            durations += sep + duration;
            delays += sep + delay;
            easings += sep + easing;
            if (animation)
            {
                counts += sep + count;
                directions += sep + direction;
                fills += sep + fill;
                states += sep + state;
            }
        }

        style.Assign(prefix + "duration", durations, important);
        style.Assign(prefix + "delay", delays, important);
        style.Assign(prefix + "timing-function", easings, important);
        if (animation)
        {
            style.Assign("animation-name", names, important);
            style.Assign("animation-iteration-count", counts, important);
            style.Assign("animation-direction", directions, important);
            style.Assign("animation-fill-mode", fills, important);
            style.Assign("animation-play-state", states, important);
        }
        else
            style.Assign("transition-property", names, important);
    }

    // CSS repeats shorter lists to match the number of animation names.
    static void Resolve(DZWStyle style, bool animation, DZWStyleSheet sheet)
    {
        string prefix = "transition-";
        string names = style.Values.Get("transition-property");
        if (animation)
        {
            prefix = "animation-";
            names = style.Values.Get("animation-name");
        }
        else if (names == "")
            names = "all";

        if (names == "none" || names == "")
            return;

        array<string> keys = new array<string>;
        array<string> durations = new array<string>;
        array<string> delays = new array<string>;
        array<string> curves = new array<string>;
        array<string> counts;
        array<string> directions;
        array<string> fills;
        array<string> states;
        DZWSource.SplitCSS(names, ",", keys);
        DZWSource.SplitCSS(style.Values.Get(prefix + "duration"), ",", durations);
        DZWSource.SplitCSS(style.Values.Get(prefix + "delay"), ",", delays);
        DZWSource.SplitCSS(style.Values.Get(prefix + "timing-function"), ",", curves);
        if (animation)
        {
            counts = new array<string>;
            directions = new array<string>;
            fills = new array<string>;
            states = new array<string>;
            DZWSource.SplitCSS(style.Values.Get("animation-iteration-count"), ",", counts);
            DZWSource.SplitCSS(style.Values.Get("animation-direction"), ",", directions);
            DZWSource.SplitCSS(style.Values.Get("animation-fill-mode"), ",", fills);
            DZWSource.SplitCSS(style.Values.Get("animation-play-state"), ",", states);
        }

        foreach (int i, string key : keys)
        {
            if (key == "none")
                continue;

            DZWTiming item;
            if (animation)
            {
                DZWKeyframes sequence = sheet.Sequence(key, style.Units);
                if (!sequence)
                    continue;

                DZWAnimationSpec spec = new DZWAnimationSpec;
                spec.Sequence = sequence;
                if (counts.Count())
                {
                    string count = counts[i % counts.Count()];
                    spec.Count = Math.Max(0, count.ToFloat());
                    if (count == "infinite")
                        spec.Count = -1;
                }

                if (directions.Count())
                {
                    string direction = directions[i % directions.Count()];
                    spec.Alternate = direction == "alternate" || direction == "alternate-reverse";
                    spec.Reverse = direction == "reverse" || direction == "alternate-reverse";
                }

                if (fills.Count())
                {
                    string fill = fills[i % fills.Count()];
                    spec.Forwards = fill == "forwards" || fill == "both";
                    spec.Backwards = fill == "backwards" || fill == "both";
                }

                if (states.Count())
                    spec.Paused = states[i % states.Count()] == "paused";

                if (!style.Animations)
                    style.Animations = new array<ref DZWAnimationSpec>;

                style.Animations.Insert(spec);
                item = spec;
            }
            else
            {
                if (!style.Transitions)
                    style.Transitions = new array<ref DZWTiming>;

                item = new DZWTiming;
                style.Transitions.Insert(item);
            }

            item.Name = key;
            if (durations.Count())
                item.Duration = Math.Max(0, DZWCurve.Seconds(durations[i % durations.Count()]));
            if (delays.Count())
                item.Delay = DZWCurve.Seconds(delays[i % delays.Count()]);

            string easing = "ease";
            if (curves.Count())
                easing = curves[i % curves.Count()];

            item.Curve = new DZWCurve(easing);
        }
    }
}

class DZWAnimationSpec extends DZWTiming
{
    DZWKeyframes Sequence;
    float Count = 1;
    bool Alternate;
    bool Reverse;
    bool Forwards;
    bool Backwards;
    bool Paused;
}
