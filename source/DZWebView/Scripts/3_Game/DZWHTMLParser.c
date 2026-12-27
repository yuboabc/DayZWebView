// One cursor over the original UTF-8 buffer. Delimiters are ASCII byte offsets.
class DZWHTMLParser
{
    protected string m_HTML;
    protected int m_Pos;
    protected int m_Length;
    protected DZWDocument m_Doc;

    protected bool Fail(string reason)
    {
        int line = 1;
        for (int i = 0; i < m_Pos; i++)
        {
            if (m_HTML.Get(i) == "\n")
                line++;
        }
        m_Doc.Error = string.Format("HTML line %1: %2", line, reason);
        return false;
    }

    protected bool Space(string ch)
    {
        return ch == " " || ch == "\t" || ch == "\n" || ch == "\r";
    }

    protected void SkipSpace()
    {
        while (m_Pos < m_Length && Space(m_HTML.Get(m_Pos)))
            m_Pos++;
    }

    protected string Name()
    {
        int start = m_Pos;
        while (m_Pos < m_Length)
        {
            string ch = m_HTML.Get(m_Pos);
            if (Space(ch) || ch == "=" || ch == ">" || ch == "/" || ch == "<")
                break;

            m_Pos++;
        }

        string name = m_HTML.Substring(start, m_Pos - start);
        name.ToLower();
        return name;
    }

    protected bool Attributes(DZWNode node, out bool closed)
    {
        closed = false;
        SkipSpace();
        while (m_Pos < m_Length)
        {
            string ch = m_HTML.Get(m_Pos);
            if (ch == "/" && m_Pos + 1 < m_Length && m_HTML.Get(m_Pos + 1) == ">")
            {
                closed = true;
                m_Pos += 2;
                return true;
            }

            if (ch == ">")
            {
                m_Pos++;
                return true;
            }

            string key = Name();
            if (key == "")
                return Fail("Expected attribute name in <" + node.Tag + ">");

            SkipSpace();
            string value = "";
            if (m_Pos < m_Length && m_HTML.Get(m_Pos) == "=")
            {
                m_Pos++;
                SkipSpace();
                if (m_Pos == m_Length)
                    return Fail("Missing value for " + key);

                string quote = m_HTML.Get(m_Pos);
                if (quote == "'" || quote == "\"")
                {
                    m_Pos++;
                    int end = m_HTML.IndexOfFrom(m_Pos, quote);
                    if (end < 0)
                        return Fail("Unclosed attribute " + key);

                    value = DZWSource.Slice(m_HTML, m_Pos, end - m_Pos);
                    m_Pos = end + 1;
                }
                else
                {
                    int start = m_Pos;
                    while (m_Pos < m_Length && !Space(m_HTML.Get(m_Pos)) && m_HTML.Get(m_Pos) != ">")
                        m_Pos++;

                    value = DZWSource.Slice(m_HTML, start, m_Pos - start);
                }
            }

            node.Attr.Set(key, DZWSource.Decode(value));
            SkipSpace();
        }

        return Fail("Unclosed <" + node.Tag + ">");
    }

    // File pages use the local resolver. Remote pages collect resources in document order.
    bool Parse(DZWDocument doc, string html, string css, map<string, string> data, bool allowLinks, string folder, bool fragment = false)
    {
        m_Doc = doc;
        m_HTML = html;
        m_Length = html.Length();
        doc.Folder = folder;
        doc.Sheet.Folder = folder;
        doc.Sheet.Remote = doc.Remote;
        if (css != "" && !doc.Sheet.Parse(css))
            return Fail(doc.Sheet.Error);

        DZWNode current = doc.Root;
        bool pendingSpace = false;
        while (m_Pos < m_Length)
        {
            int next = html.IndexOfFrom(m_Pos, "<");
            if (next < 0)
                next = m_Length;

            if (next > m_Pos)
            {
                string raw = DZWSource.Slice(html, m_Pos, next - m_Pos);
                // Preserve the original whitespace until the cascade has
                // resolved white-space, including rules in external CSS.
                if (current.Tag == "pre" && current.Children.Count() == 0 && raw.IndexOf("\n") == 0)
                    raw = DZWSource.Slice(raw, 1, raw.Length() - 1);

                int nonspace = 0;
                if (!current.Preserve)
                {
                    while (nonspace < raw.Length() && Space(raw.Get(nonspace)))
                        nonspace++;
                }

                if (nonspace < raw.Length())
                {
                    DZWNode leaf = new DZWNode("#text", current);
                    leaf.Text = DZWSource.Decode(raw);
                    leaf.LeadingSpace = pendingSpace || Space(raw.Get(0));
                }

                pendingSpace = raw.Length() > 0 && Space(raw.Get(raw.Length() - 1));
                m_Pos = next;
                continue;
            }

            if (m_Pos + 4 <= m_Length && html.Substring(m_Pos, 4) == "<!--")
            {
                int commentEnd = html.IndexOfFrom(m_Pos + 4, "-->");
                if (commentEnd < 0)
                    return Fail("Unclosed comment");

                m_Pos = commentEnd + 3;
                continue;
            }

            m_Pos++;
            if (m_Pos == m_Length)
                return Fail("Incomplete tag");

            if (html.Get(m_Pos) == "!")
            {
                int docEnd = html.IndexOfFrom(m_Pos, ">");
                if (docEnd < 0)
                    return Fail("Unclosed declaration");

                m_Pos = docEnd + 1;
                continue;
            }

            if (html.Get(m_Pos) == "/")
            {
                m_Pos++;
                string closeName = Name();
                SkipSpace();
                if (current == doc.Root || current.Tag != closeName || m_Pos >= m_Length || html.Get(m_Pos) != ">")
                    return Fail("Unexpected </" + closeName + "> inside <" + current.Tag + ">");

                m_Pos++;
                current = current.Parent;
                pendingSpace = false;
                continue;
            }

            string tag = Name();
            if (tag == "")
                return Fail("Expected tag name");

            DZWNode node = new DZWNode(tag);
            bool closed;
            if (!Attributes(node, closed))
                return false;

            if (tag == "script")
                return Fail("Scripts are unsupported. Bind a named action instead.");

            if (fragment && (tag == "template" || tag == "style" || tag == "link" || tag == "head"))
                return Fail("Page resources must be declared outside the fragment");

            if (tag == "template")
            {
                int templateEnd = html.IndexOfFrom(m_Pos, "</template>");
                if (templateEnd < 0)
                    return Fail("Missing </template>");

                string templateId = node.Attr.Get("id");
                if (templateId == "" || !doc.Templates.Insert(templateId, DZWSource.Slice(html, m_Pos, templateEnd - m_Pos)))
                    return Fail("Missing or duplicate template id");

                m_Pos = templateEnd + 11;
                continue;
            }

            if (tag == "meta")
                continue;

            if (tag == "link")
            {
                string rel = node.Attr.Get("rel");
                string href = node.Attr.Get("href");
                if (doc.Remote)
                {
                    if (rel == "stylesheet" || rel == "dz-actions")
                    {
                        if (!doc.Remote.AddLink(folder, href, rel == "dz-actions"))
                            return Fail("Invalid or duplicate remote link: " + href);
                    }
                    else if (rel == "preload" && node.Attr.Get("as") == "image")
                    {
                        if (doc.Remote.Image(folder, href) == "")
                            return Fail("Invalid image preload: " + href);
                    }
                    else if (rel == "preload" && node.Attr.Get("as") == "video")
                    {
                        if (!doc.Remote.Video(folder, href))
                            return Fail("Invalid video declaration: " + href);
                    }
                    continue;
                }

                if (rel != "stylesheet")
                    continue;

                if (!allowLinks || href == "" || href.Contains("://"))
                    return Fail("Stylesheet links require LoadFile and a local path");

                string path = DZWSource.Resolve(folder, href);
                string sheetText;
                if (!DZWSource.Read(path, sheetText))
                    return Fail("Cannot read " + path);

                doc.Sheet.Folder = DZWSource.Directory(path);
                if (!doc.Sheet.Parse(sheetText))
                    return Fail(path + ": " + doc.Sheet.Error);

                doc.Sheet.Folder = folder;
                continue;
            }

            if (tag == "style" || tag == "title")
            {
                string ending = "</" + tag + ">";
                int end = html.IndexOfFrom(m_Pos, ending);
                if (end < 0)
                    return Fail("Missing " + ending);

                if (tag == "style")
                {
                    string block = DZWSource.Slice(html, m_Pos, end - m_Pos);
                    if (doc.Remote)
                        doc.Remote.AddStyle(block);
                    else if (!doc.Sheet.Parse(block))
                        return Fail(doc.Sheet.Error);
                }

                m_Pos = end + ending.Length();
                continue;
            }

            node.Parent = current;
            current.Children.Insert(node);
            node.Preserve = current.Preserve || tag == "pre" || node.Attr.Get("style").Contains("white-space: pre");
            node.LeadingSpace = pendingSpace;
            pendingSpace = false;
            if (!closed && tag != "br" && tag != "input" && tag != "img" && tag != "hr")
                current = node;
        }

        if (current != doc.Root)
            return Fail("Missing </" + current.Tag + ">");

        return doc.Prepare(doc.Root, data, folder);
    }
}
