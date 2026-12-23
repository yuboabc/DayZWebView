// All row groups share the same column widths. Explicit widths on cells
// reserve space first. Auto columns share the rest by preferred text width.
class DZWTable
{
    ref array<float> Widths = new array<float>;
    ref array<bool> Specified = new array<bool>;
    float Gap;
    float RowGap;
    bool Fixed;

    void DZWTable(DZWStyle style, DZWUnits units, float width)
    {
        Fixed = style.Values.Get("table-layout") == "fixed";
        if (style.Values.Get("border-collapse") != "collapse")
        {
            array<string> terms = new array<string>;
            DZWStyle.Words(style.Values.Get("border-spacing"), terms);
            if (terms.Count() > 0)
                Gap = Math.Max(0, units.Pixels(terms[0], width, style.Font));

            RowGap = Gap;
            if (terms.Count() > 1)
                RowGap = Math.Max(0, units.Pixels(terms[1], width, style.Font));
        }
    }

    int Span(DZWNode cell)
    {
        return Math.Clamp(cell.Attr.Get("colspan").ToInt(), 1, 1000);
    }

    void Reserve(int index, int count, float size, bool specified)
    {
        float share = Math.Max(0, (size - (count - 1) * Gap) / count);
        for (int i = index; i < index + count; i++)
        {
            if (i == Widths.Count())
            {
                Widths.Insert(0);
                Specified.Insert(false);
            }

            if (specified && !Specified[i])
            {
                Specified[i] = true;
                Widths[i] = share;
            }
            else if (!Specified[i] && !Fixed)
                Widths[i] = Math.Max(Widths[i], share);
        }
    }

    void Distribute(float width)
    {
        int count = Widths.Count();
        if (!count)
            return;

        float space = Math.Max(0, width - Gap * (count + 1));
        float reserved = 0;
        float flexible = 0;
        int autos = 0;
        foreach (int index, float size : Widths)
        {
            if (Specified[index])
                reserved += size;
            else
            {
                flexible += size;
                autos++;
            }
        }

        float available = Math.Max(0, space - reserved);
        foreach (int i, float natural : Widths)
        {
            if (reserved > space || autos == 0)
            {
                if (reserved > 0)
                    Widths[i] = natural * space / (reserved + flexible);
                else
                    Widths[i] = space / count;
            }
            else if (!Specified[i])
            {
                if (flexible > available)
                    Widths[i] = natural * available / flexible;
                else
                    Widths[i] = natural + (available - flexible) / autos;
            }
        }
    }
}
