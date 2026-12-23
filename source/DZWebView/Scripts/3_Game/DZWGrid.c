// Flexible tracks share leftover space. A minmax() track that reaches its
// minimum is frozen before distributing the rest among the other tracks.
class DZWGridAxis
{
    ref array<float> Sizes = new array<float>;
    protected ref array<float> m_Weights = new array<float>;
    protected ref array<bool> m_Auto = new array<bool>;
    protected float m_Limit;
    protected int m_Font;
    protected DZWUnits m_Units;
    protected string m_Implicit;
    float Start;
    float Gap;

    void DZWGridAxis(DZWStyle style, DZWUnits units, float limit, bool column, int count)
    {
        m_Limit = limit;
        m_Units = units;
        m_Font = style.Font;
        string spec;
        if (column)
        {
            Gap = Math.Max(0, units.Pixels(style.Values.Get("column-gap"), limit, m_Font));
            spec = style.Values.Get("grid-template-columns");
        }
        else
        {
            Gap = Math.Max(0, units.Pixels(style.Values.Get("row-gap"), limit, m_Font));
            spec = style.Values.Get("grid-template-rows");
            m_Implicit = style.Values.Get("grid-auto-rows");
        }

        if (spec != "" && spec != "none")
        {
            array<string> tracks = new array<string>;
            DZWStyle.Words(spec, tracks);
            foreach (string term : tracks)
            {
                if (term.IndexOf("repeat(") != 0)
                {
                    Add(term);
                    continue;
                }

                int comma = term.IndexOf(",");
                if (comma < 8 || comma + 2 > term.Length())
                    continue;

                string repeat = term.Substring(7, comma - 7).Trim();
                string pattern = term.Substring(comma + 1, term.Length() - comma - 2).Trim();
                array<string> group = new array<string>;
                DZWStyle.Words(pattern, group);
                int copies = repeat.ToInt();
                if (repeat == "auto-fit" || repeat == "auto-fill")
                {
                    float extent = 0;
                    foreach (string piece : group)
                    {
                        string minimum = piece;
                        if (piece.IndexOf("minmax(") == 0 && piece.IndexOf(",") > 7)
                            minimum = piece.Substring(7, piece.IndexOf(",") - 7).Trim();

                        extent += Math.Max(0, units.Pixels(minimum, limit, m_Font)) + Gap;
                    }

                    copies = Math.Max(1, Math.Floor((limit + Gap) / Math.Max(1, extent)));
                    if (repeat == "auto-fit")
                        copies = Math.Min(copies, count);
                }

                // A CSS track list is external input. Bound expansion to the
                // same 1000-track range used by common grid implementations.
                copies = Math.Clamp(copies, 0, 1000);
                for (int i = 0; i < copies; i++)
                {
                    foreach (string track : group)
                        Add(track);
                }
            }
        }

        if (column && !Sizes.Count())
            Add("1fr");
    }

    protected void Add(string raw)
    {
        float size = 0;
        float share = 0;
        if (raw.IndexOf("minmax(") == 0 && raw.IndexOf(",") > 7 && raw.Length() > 10)
        {
            int comma = raw.IndexOf(",");
            string minimum = raw.Substring(7, comma - 7).Trim();
            size = Math.Max(0, m_Units.Pixels(minimum, m_Limit, m_Font));
            raw = raw.Substring(comma + 1, raw.Length() - comma - 2).Trim();
        }

        bool flexible = raw.Length() > 2 && raw.LastIndexOf("fr") == raw.Length() - 2;
        bool intrinsic = raw == "" || raw == "auto" || raw == "min-content" || raw == "max-content";
        if (flexible)
        {
            share = Math.Max(0, raw.ToFloat());
            if (m_Limit < 0)
                intrinsic = true;
        }
        else if (!intrinsic)
            size = Math.Max(size, m_Units.Pixels(raw, m_Limit, m_Font));

        m_Auto.Insert(intrinsic);
        m_Weights.Insert(share);
        Sizes.Insert(size);
    }

    void Ensure(int count)
    {
        while (Sizes.Count() < count)
            Add(m_Implicit);
    }

    void Accommodate(int start, int span, float pixels)
    {
        int autoCount = 0;
        for (int i = start; i < start + span; i++)
        {
            if (m_Auto[i])
                autoCount++;
        }

        if (!autoCount)
            return;

        float extra = pixels - Measure(start, span);
        if (extra <= 0)
            return;

        for (int j = start; j < start + span; j++)
        {
            if (m_Auto[j])
                Sizes[j] = Sizes[j] + extra / autoCount;
        }
    }

    bool Definite(int start, int span)
    {
        for (int i = start; i < start + span; i++)
        {
            if (m_Auto[i])
                return false;
        }

        return true;
    }

    void Distribute(string align)
    {
        if (!Sizes.Count() || m_Limit < 0)
            return;

        float remaining = m_Limit - (Sizes.Count() - 1) * Gap;
        float weight = 0;
        int autoCount = 0;
        foreach (int index, float base : Sizes)
        {
            if (m_Auto[index])
                autoCount++;

            if (m_Weights[index] > 0)
                weight += m_Weights[index];
            else
                remaining -= base;
        }

        while (weight > 0)
        {
            bool frozen = false;
            float unit = remaining / Math.Max(1, weight);
            foreach (int i, float share : m_Weights)
            {
                if (share > 0 && share * unit < Sizes[i])
                {
                    remaining -= Sizes[i];
                    weight -= share;
                    m_Weights[i] = 0;
                    frozen = true;
                }
            }

            if (!frozen)
            {
                foreach (int j, float factor : m_Weights)
                {
                    if (factor > 0)
                        Sizes[j] = unit * factor;
                }

                break;
            }
        }

        float free = m_Limit - Measure(0, Sizes.Count());
        if (autoCount > 0 && free > 0 && (align == "" || align == "normal" || align == "stretch"))
        {
            foreach (int k, bool expand : m_Auto)
            {
                if (expand)
                    Sizes[k] = Sizes[k] + free / autoCount;
            }
        }
        else
        {
            float extra;
            DZWFlexLine.Spacing(align, free, Sizes.Count(), Start, extra);
            Gap += extra;
        }
    }

    float Measure(int start, int span)
    {
        float size = Gap * (span - 1);
        for (int i = start; i < start + span; i++)
            size += Sizes[i];

        return size;
    }

    float Position(int index)
    {
        if (!index)
            return Start;

        return Start + Measure(0, index) + Gap;
    }
}

class DZWGridCell
{
    DZWNode Node;
    int Row = -1;
    int Column = -1;
    int Across = 1;
    int Down = 1;

    protected void ReadRange(string name, int count, out int start, out int span)
    {
        map<string,string> v = Node.Style.Values;
        string range = v.Get(name);
        string left = v.Get(name + "-start");
        string right = v.Get(name + "-end");
        int slash = range.IndexOf("/");
        start = -1;
        span = 1;
        if (slash >= 0)
        {
            left = range.Substring(0, slash).Trim();
            right = range.Substring(slash + 1, range.Length() - slash - 1).Trim();
        }
        else if (range != "")
            left = range;

        if (left.IndexOf("span ") == 0)
            span = left.Substring(5, left.Length() - 5).ToInt();
        else if (left.ToInt() > 0)
            start = left.ToInt() - 1;
        else if (left.ToInt() < 0)
            start = Math.Max(0, count + left.ToInt() + 1);

        if (right.IndexOf("span ") == 0)
            span = right.Substring(5, right.Length() - 5).ToInt();
        else if (right.ToInt() != 0)
        {
            int stop = right.ToInt() - 1;
            if (stop < 0)
                stop += count + 2;

            if (start == -1)
                start = Math.Max(0, stop - span);

            span = stop - start;
        }

        span = Math.Clamp(span, 1, 1000);
        start = Math.Min(start, 999);
    }

    void DZWGridCell(DZWNode node, int columns, int rows)
    {
        Node = node;
        ReadRange("grid-column", columns, Column, Across);
        ReadRange("grid-row", rows, Row, Down);
        Across = Math.Min(columns, Across);
        Column = Math.Min(columns - Across, Column);
    }
}

// Place explicit items first, then fill available cells in document order.
class DZWGrid
{
    ref DZWGridAxis X;
    ref DZWGridAxis Y;
    ref array<ref DZWGridCell> Cells = new array<ref DZWGridCell>;

    void DZWGrid(DZWStyle style, DZWUnits units, float width, float height, array<DZWNode> items)
    {
        X = new DZWGridAxis(style, units, width, true, items.Count());
        Y = new DZWGridAxis(style, units, height, false, items.Count());
        int cols = X.Sizes.Count();
        foreach (DZWNode node : items)
            Cells.Insert(new DZWGridCell(node, cols, Y.Sizes.Count()));

        int cursor = 0;
        bool dense = style.Values.Get("grid-auto-flow").Contains("dense");
        map<int, bool> filled = new map<int, bool>;
        for (int pass = 0; pass < 2; pass++)
        {
            foreach (DZWGridCell cell : Cells)
            {
                bool fixed = cell.Row >= 0 && cell.Column >= 0;
                if ((pass == 0) != fixed)
                    continue;

                int at = cursor;
                if (dense)
                    at = 0;
                if (cell.Row >= 0)
                    at = cell.Row * cols;
                if (cell.Column >= 0)
                {
                    if (at % cols > cell.Column && cell.Row < 0)
                        at += cols;

                    at = (at / cols) * cols + cell.Column;
                }

                while (!fixed)
                {
                    if ((at % cols) + cell.Across > cols)
                        at += cols - (at % cols);

                    bool free = true;
                    for (int dy = 0; dy < cell.Down && free; dy++)
                    {
                        for (int dx = 0; dx < cell.Across; dx++)
                        {
                            if (filled.Contains(at + dy * cols + dx))
                            {
                                free = false;
                                break;
                            }
                        }
                    }

                    if (free)
                        break;

                    if (cell.Column >= 0)
                        at += cols;
                    else
                        at++;
                }

                cell.Row = at / cols;
                cell.Column = at % cols;
                Y.Ensure(cell.Row + cell.Down);
                if (!fixed)
                    cursor = at + cell.Across;

                for (int y = 0; y < cell.Down; y++)
                {
                    for (int x = 0; x < cell.Across; x++)
                        filled.Set(at + y * cols + x, true);
                }
            }
        }
    }
}
