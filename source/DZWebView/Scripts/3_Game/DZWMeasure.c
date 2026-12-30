// A line may be shared with other inline elements. In that case X and Y are
// computed by the enclosing block, after all runs on the line are measured.
class DZWTextLine
{
    string Text;
    float Width;
    float X;
    float Y;
    ref array<float> Glyphs;
}

class DZWParagraph
{
    string Source;
    string Text;
    string Transform;
    string FontFolder;
    int Font;
    int Spacing;
    int MaxLines;
    bool PreserveSpaces;
    bool PreserveBreaks;
    bool BreakAll;
    bool Ellipsis;
    bool Bold;
    bool Italic;
    bool NoWrap;
    bool Fragmented;
    float Natural;
    float Limit = -1;
    ref array<ref DZWTextLine> Lines = new array<ref DZWTextLine>;
}

class DZWMeasure
{
    protected Widget m_Viewport;
    protected ref map<string, TextWidget> m_Probes = new map<string, TextWidget>;
    protected TextWidget m_Probe;
    protected string m_FontFolder;
    protected int m_Font;
    protected int m_Spacing;
    protected bool m_Bold;
    protected bool m_Italic;
    protected ref map<string, float> m_Glyphs = new map<string, float>;

    void DZWMeasure(Widget viewport)
    {
        m_Viewport = viewport;
    }

    protected void UseFont(DZWStyle style)
    {
        if (m_FontFolder != style.FontFolder)
        {
            m_FontFolder = style.FontFolder;
            m_Probe = m_Probes.Get(m_FontFolder);
            if (!m_Probe)
            {
                m_Probe = TextWidget.Cast(g_Game.GetWorkspace().CreateWidgets(m_FontFolder + "text.layout", m_Viewport));
                m_Probe.SetPos(-20000, -20000);
                m_Probe.SetSize(16000, 256);
                m_Probes.Set(m_FontFolder, m_Probe);
            }
        }
        else if (m_Font == style.ExactFont && m_Bold == style.Bold && m_Italic == style.Italic && m_Spacing == style.LetterSpacing)
            return;

        m_Font = style.ExactFont;
        m_Bold = style.Bold;
        m_Italic = style.Italic;
        m_Spacing = style.LetterSpacing;
        m_Probe.SetTextExactSize(m_Font);
        m_Probe.SetBold(m_Bold);
        m_Probe.SetItalic(m_Italic);
        m_Glyphs.Clear();
    }

    protected float NativeWidth(string text)
    {
        int w, h;
        m_Probe.SetText(text);
        m_Probe.GetTextSize(w, h);
        // Faux bold widens SDF glyphs after GetTextSize is calculated.
        if (m_Bold)
            return Math.Ceil(w * 1.055);

        return w;
    }

    // SDF_NotoSansCJK ignores SetTextSpacing. Use one advance per code point
    // only for non-zero tracking. Other text retains native kerning.
    protected float Advance(string glyph)
    {
        float step;
        if (!m_Glyphs.Find(glyph, step))
        {
            if (glyph == " ")
                step = NativeWidth("x x") - NativeWidth("xx");
            else
                step = NativeWidth(glyph);

            step = Math.Max(0, step + m_Spacing);
            m_Glyphs.Set(glyph, step);
        }

        return step;
    }

    protected float Width(string text)
    {
        if (text == "")
            return 0;
        if (m_Spacing == 0 && text.Length() < 1024)
            return NativeWidth(text);

        float result = 0;
        int count = text.LengthUtf8();
        if (m_Spacing == 0)
        {
            for (int start = 0; start < count; start += 240)
                result += NativeWidth(text.SubstringUtf8(start, Math.Min(240, count - start)));
        }
        else
        {
            for (int i = 0; i < count; i++)
                result += Advance(text.SubstringUtf8(i, 1));
        }

        return result;
    }

    protected string StyledText(DZWNode node)
    {
        DZWStyle s = node.Style;
        string raw = node.Text;
        string text;
        if (s.PreserveBreaks)
        {
            int start = 0;
            while (start < raw.Length())
            {
                int end = raw.IndexOfFrom(start, "\n");
                if (end < 0)
                    end = raw.Length();

                int len = end - start;
                if (len > 0 && raw.Get(end - 1) == "\r")
                    len--;

                string line = DZWSource.Slice(raw, start, len);
                if (!s.PreserveSpaces)
                    line = DZWSource.Spaces(line);

                text += line;
                if (end < raw.Length())
                    text += "\n";

                start = end + 1;
            }
        }
        else
            text = DZWSource.Spaces(raw);

        if (s.Transform != "uppercase" && s.Transform != "lowercase")
            return text;

        // The native case conversion buffer holds 1023 bytes.
        int count = text.LengthUtf8();
        string result;
        for (int i = 0; i < count; i += 240)
        {
            string chunk = text.SubstringUtf8(i, Math.Min(240, count - i));
            if (s.Transform == "uppercase")
                chunk.ToUpper();
            else
                chunk.ToLower();

            result += chunk;
        }

        return result;
    }

    float Natural(DZWNode node)
    {
        DZWParagraph p = node.Box.Paragraph;
        DZWStyle s = node.Style;
        if (!p)
        {
            p = new DZWParagraph;
            node.Box.Paragraph = p;
        }

        bool sameFont = p.FontFolder == s.FontFolder && p.Font == s.ExactFont && p.Bold == s.Bold && p.Italic == s.Italic && p.Spacing == s.LetterSpacing;
        bool sameWhitespace = p.PreserveBreaks == s.PreserveBreaks && p.PreserveSpaces == s.PreserveSpaces;
        if (sameFont && sameWhitespace && p.Source == node.Text && p.Transform == s.Transform)
            return p.Natural;

        p.Source = node.Text;
        p.Text = StyledText(node);
        p.Transform = s.Transform;
        p.Spacing = s.LetterSpacing;
        p.FontFolder = s.FontFolder;
        p.Font = s.ExactFont;
        p.Bold = s.Bold;
        p.Italic = s.Italic;
        p.PreserveBreaks = s.PreserveBreaks;
        p.PreserveSpaces = s.PreserveSpaces;
        p.Limit = -1;
        UseFont(s);
        p.Natural = 0;
        int start = 0;
        while (start < p.Text.Length())
        {
            int end = p.Text.IndexOfFrom(start, "\n");
            if (end < 0)
                end = p.Text.Length();

            p.Natural = Math.Max(p.Natural, Width(DZWSource.Slice(p.Text, start, end - start)));
            start = end + 1;
        }

        return p.Natural;
    }

    protected DZWTextLine Add(DZWParagraph p, string text, float width)
    {
        DZWTextLine line = new DZWTextLine;
        line.Text = text;
        line.Width = width;
        if (p.Spacing != 0)
        {
            line.Glyphs = new array<float>;
            int count = text.LengthUtf8();
            float x = 0;
            for (int i = 0; i < count; i++)
            {
                line.Glyphs.Insert(x);
                x += Advance(text.SubstringUtf8(i, 1));
            }
        }

        p.Lines.Insert(line);
        return line;
    }

    protected bool WordChar(string glyph)
    {
        return glyph.Length() == 1 && "0123456789abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_'".Contains(glyph);
    }

    // A null result asks the caller to start this word on the next line.
    // A fresh line always consumes at least one complete UTF-8 character.
    DZWTextLine Take(DZWNode node, int start, float width, bool partial, bool last, out int next)
    {
        DZWParagraph p = node.Box.Paragraph;
        DZWStyle s = node.Style;
        UseFont(s);
        next = start;
        int length = p.Text.Length();
        int end = p.Text.IndexOfFrom(start, "\n");
        if (end < 0)
            end = length;

        string row = DZWSource.Slice(p.Text, start, end - start);
        bool elide = last && end < length;
        float rowWidth = p.Natural;
        if ((start != 0 || end < length) && (row.Length() < 1024 || s.NoWrap))
            rowWidth = Width(row);

        if (s.Ellipsis && rowWidth > width)
            elide = true;
        if (last && rowWidth > width)
            elide = true;

        next = end;
        if (elide || (!s.NoWrap && rowWidth > width && end > start))
        {
            string suffix;
            if (elide)
                suffix = "…";

            int low = 0;
            int count = row.LengthUtf8();
            int high = Math.Min(2047, count);
            while (low < high)
            {
                int mid = (low + high + 1) / 2;
                if (Width(row.SubstringUtf8(0, mid) + suffix) <= width)
                    low = mid;
                else
                    high = mid - 1;
            }

            if (elide)
            {
                row = row.SubstringUtf8(0, low) + suffix;
                next = length;
                return Add(p, row, Width(row));
            }

            if (low == 0 && partial)
                return null;

            low = Math.Max(1, low);
            if (!s.BreakAll && low < count)
            {
                string following = row.SubstringUtf8(low, 1);
                string tail = row.SubstringUtf8(low - 1, 1);
                if (low > 1 && ("，。！、？：；）》】”’…".Contains(following) || "（《【“‘".Contains(tail)))
                    low--;
                else if (WordChar(following) && WordChar(tail))
                {
                    int cut = low;
                    while (cut > 0 && WordChar(row.SubstringUtf8(cut - 1, 1)))
                        cut--;

                    if (cut > 0)
                        low = cut;
                    else if (partial)
                        return null;
                }
            }

            row = row.SubstringUtf8(0, low);
            next = start + row.Length();
            if (!s.PreserveSpaces)
            {
                while (next < end && p.Text.Get(next) == " ")
                    next++;

                if (row.Get(row.Length() - 1) == " ")
                    row = DZWSource.Slice(row, 0, row.Length() - 1);
            }

            rowWidth = Width(row);
        }

        if (next == end && end < length)
            next++;

        return Add(p, row, rowWidth);
    }

    float Wrap(DZWNode node, float width)
    {
        float natural = Natural(node);
        DZWParagraph p = node.Box.Paragraph;
        DZWStyle s = node.Style;
        width = Math.Max(1, Math.Floor(width));
        if (p.Limit == width && p.NoWrap == s.NoWrap && p.Ellipsis == s.Ellipsis && p.MaxLines == s.MaxLines && p.BreakAll == s.BreakAll)
            return s.Line * p.Lines.Count();

        p.Fragmented = false;
        p.Limit = width;
        p.NoWrap = s.NoWrap;
        p.Ellipsis = s.Ellipsis;
        p.MaxLines = s.MaxLines;
        p.BreakAll = s.BreakAll;
        p.Lines.Clear();
        if (p.Text == "")
            return 0;

        if ((natural <= width || (s.NoWrap && !s.Ellipsis && !s.MaxLines)) && !p.Text.Contains("\n"))
        {
            if (p.Spacing != 0)
                UseFont(s);

            Add(p, p.Text, natural);
            return s.Line;
        }

        int cursor = 0;
        while (cursor < p.Text.Length())
        {
            bool last = s.MaxLines > 0 && p.Lines.Count() + 1 == s.MaxLines;
            int next;
            Take(node, cursor, width, false, last, next);
            cursor = next;
        }

        return s.Line * p.Lines.Count();
    }
}
