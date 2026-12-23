// Media lengths are relative to the initial 16px font, not a page's :root.
class DZWMediaCondition
{
    float MinWidth;
    float MaxWidth = 1000000;
    float MinHeight;
    float MaxHeight = 1000000;
    string Orientation;
    bool Unsupported;

    void DZWMediaCondition(string raw)
    {
        raw.ToLower();
        raw.Replace(" ", "");
        raw.Replace(")and(", "|");
        raw.Replace("(", "");
        raw.Replace(")", "");
        if (raw.IndexOf("only") == 0)
            raw = raw.Substring(4, raw.Length() - 4);
        if (raw.IndexOf("screenand") == 0)
            raw = raw.Substring(9, raw.Length() - 9);
        if (raw.IndexOf("alland") == 0)
            raw = raw.Substring(6, raw.Length() - 6);

        if (raw == "screen" || raw == "all")
            return;

        array<string> tests = new array<string>;
        raw.Split("|", tests);
        foreach (string test : tests)
        {
            int colon = test.IndexOf(":");
            if (colon < 1)
            {
                Unsupported = true;
                return;
            }

            string key = test.Substring(0, colon);
            string value = test.Substring(colon + 1, test.Length() - colon - 1);
            if (key == "orientation")
            {
                Orientation = value;
                continue;
            }

            float size = value.ToFloat();
            if (value.Contains("em"))
                size *= 16;
            else if (!value.Contains("px") && value != "0")
                Unsupported = true;

            switch (key)
            {
                case "min-width": MinWidth = Math.Max(size, MinWidth); break;
                case "max-width": MaxWidth = Math.Min(size, MaxWidth); break;
                case "min-height": MinHeight = Math.Max(size, MinHeight); break;
                case "max-height": MaxHeight = Math.Min(size, MaxHeight); break;
                case "width": MinWidth = size; MaxWidth = size; break;
                case "height": MinHeight = size; MaxHeight = size; break;
                default: Unsupported = true; break;
            }
        }
    }

    bool Matches(float w, float h)
    {
        if (Unsupported || w < MinWidth || w > MaxWidth || h < MinHeight || h > MaxHeight)
            return false;

        if (Orientation == "landscape")
            return w > h;
        if (Orientation == "portrait")
            return h >= w;

        return Orientation == "";
    }
}

class DZWMedia
{
    protected ref DZWMedia m_Parent;
    protected ref array<ref DZWMediaCondition> m_Queries = new array<ref DZWMediaCondition>;

    void DZWMedia(string condition, DZWMedia parent)
    {
        m_Parent = parent;
        array<string> queries = new array<string>;
        DZWSource.SplitCSS(condition, ",", queries);
        foreach (string query : queries)
            m_Queries.Insert(new DZWMediaCondition(query));
    }

    bool Matches(DZWUnits units)
    {
        if (m_Parent && !m_Parent.Matches(units))
            return false;

        foreach (DZWMediaCondition test : m_Queries)
        {
            if (test.Matches(units.Width, units.Height))
                return true;
        }

        return false;
    }
}
