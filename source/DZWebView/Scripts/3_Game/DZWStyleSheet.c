class DZWStyleSheet
{
    string Error;
    string Folder;
    DZWRemoteResources Remote;
    bool SiblingRules;
    bool HasSticky;
    bool HasProjections;
    protected ref array<ref DZWRule> m_Rules = new array<ref DZWRule>;
    protected ref array<DZWCompound> m_Interactive = new array<DZWCompound>;
    protected ref array<ref DZWKeyframes> m_Keyframes;
    protected ref array<ref DZWFontFace> m_FontFaces;

    protected bool Fail(string message)
    {
        Error = "CSS: " + message;
        return false;
    }

    bool Declarations(string block, array<ref DZWDeclaration> output)
    {
        array<string> entries = new array<string>;
        DZWSource.SplitCSS(block, ";", entries);
        foreach (string entry : entries)
        {
            entry = DZWSource.Spaces(entry);
            if (entry == "")
                continue;

            int colon = entry.IndexOf(":");
            if (colon <= 0 || colon == entry.Length() - 1)
                return Fail("Invalid declaration '" + entry + "'");

            string name = entry.Substring(0, colon).Trim();
            if (name.IndexOf("--") != 0)
                name.ToLower();

            string raw = entry.Substring(colon + 1, entry.Length() - colon - 1).Trim();
            int priority = raw.LastIndexOf("!important");
            bool important = priority >= 0 && priority + 10 == raw.Length();
            if (important)
                raw = raw.Substring(0, priority).Trim();

            if (raw == "")
                return Fail("Missing value for " + name);

            // Collect every static URL, including rules that become active
            // only after a class change, a media query or a hover.
            if (Remote && raw.IndexOf("url(") == 0 && (name == "background" || name == "background-image" || name.IndexOf("--") == 0))
            {
                int end = DZWSource.Closing(raw, 3);
                if (end < 5)
                    return Fail("Invalid remote image: " + raw);

                string url = DZWStyle.ImageURL(raw, end);
                if (Remote.Image(Folder, url) == "")
                    return Fail("Invalid or undeclared remote image: " + raw);

                // A custom property can be used in a different stylesheet.
                // Preserve its defining base directory across var() expansion.
                if (name.IndexOf("--") == 0 && url.IndexOf("set:") != 0)
                    raw = "url(/" + Remote.Resolve(Folder, url) + raw.Substring(end, raw.Length() - end);
            }

            DZWDeclaration item = new DZWDeclaration(name, raw, important);
            item.Folder = Folder;
            output.Insert(item);
        }

        return true;
    }

    bool Parse(string source)
    {
        string css;
        int start = 0;
        int comment = source.IndexOf("/*");
        while (comment >= 0)
        {
            int close = source.IndexOfFrom(comment + 2, "*/");
            if (close < 0)
                return Fail("Unclosed comment");

            css += DZWSource.Slice(source, start, comment - start) + " ";
            start = close + 2;
            comment = source.IndexOfFrom(start, "/*");
        }

        css += DZWSource.Slice(source, start, source.Length() - start);
        return Rules(css, null);
    }

    protected bool Rules(string css, DZWMedia media)
    {
        int pos = 0;
        while (pos < css.Length())
        {
            // Only normalize the headers and declarations. Never pass the
            // entire stylesheet through native string trimming/replacement.
            while (pos < css.Length() && DZWSource.Space(css.Get(pos)))
                pos++;

            if (pos == css.Length())
                break;

            if (css.Get(pos) == "@" && css.IndexOfFrom(pos, "@charset") == pos)
            {
                int stop = css.IndexOfFrom(pos, ";");
                if (stop < 0)
                    return Fail("Unclosed @charset");

                pos = stop + 1;
                continue;
            }

            int open = css.IndexOfFrom(pos, "{");
            if (open < 0)
                return Fail("Expected '{' after " + css.Substring(pos, css.Length() - pos));

            string head = DZWSource.Spaces(css.Substring(pos, open - pos));
            int end = DZWSource.Closing(css, open);
            if (end < 0)
                return Fail("Missing '}' after " + head);

            string block = DZWSource.Slice(css, open + 1, end - open - 1);
            pos = end + 1;
            if (head.IndexOf("@media") == 0)
            {
                if (head.Length() <= 6)
                    return Fail("Missing @media condition");

                DZWMedia nested = new DZWMedia(head.Substring(6, head.Length() - 6).Trim(), media);
                if (!Rules(block, nested))
                    return false;

                continue;
            }

            if (head == "@font-face")
            {
                array<ref DZWDeclaration> descriptors = new array<ref DZWDeclaration>;
                if (!Declarations(block, descriptors))
                    return false;

                DZWFontFace face = new DZWFontFace;
                string sources;
                foreach (DZWDeclaration descriptor : descriptors)
                {
                    if (descriptor.Name == "font-family")
                        face.Name = DZWFonts.Name(descriptor.Raw);
                    else if (descriptor.Name == "src")
                        sources = descriptor.Raw;
                }

                array<string> candidates = new array<string>;
                DZWSource.SplitCSS(sources, ",", candidates);
                foreach (string candidate : candidates)
                {
                    face.Path = DZWFonts.Source(candidate, Folder, Remote != null);
                    if (face.Path != "")
                        break;
                }
                if (face.Name != "" && face.Path != "")
                {
                    face.Media = media;
                    if (!m_FontFaces)
                        m_FontFaces = new array<ref DZWFontFace>;
                    m_FontFaces.Insert(face);
                }
                continue;
            }

            if (head.IndexOf("@keyframes ") == 0 || head.IndexOf("@-webkit-keyframes ") == 0)
            {
                int space = head.IndexOf(" ") + 1;
                DZWKeyframes frames = new DZWKeyframes;
                frames.Name = head.Substring(space, head.Length() - space);
                frames.Media = media;
                if (!frames.Parse(block, this))
                    return Fail("Invalid @keyframes " + frames.Name);

                if (!m_Keyframes)
                    m_Keyframes = new array<ref DZWKeyframes>;

                m_Keyframes.Insert(frames);
                continue;
            }

            if (head == "" || head.IndexOf("@") == 0 || block.Contains("{"))
                return Fail("Unsupported rule: " + head);

            array<ref DZWDeclaration> properties = new array<ref DZWDeclaration>;
            if (!Declarations(block, properties))
                return false;

            array<string> selectors = new array<string>;
            DZWSource.SplitCSS(head, ",", selectors);
            foreach (string selector : selectors)
            {
                DZWRule rule = new DZWRule;
                if (!rule.Compile(selector.Trim(), true))
                    return Fail("Invalid selector: " + selector);

                rule.Media = media;
                rule.Properties = properties;
                if (rule.Sibling)
                    SiblingRules = true;

                foreach (DZWCompound part : rule.Parts)
                {
                    if (part.Interactive)
                        m_Interactive.Insert(part);
                }

                // Stable order: equal specificity is resolved by source order.
                int index = m_Rules.Count();
                while (index > 0 && m_Rules[index - 1].Weight > rule.Weight)
                    index--;

                if (index == m_Rules.Count())
                    m_Rules.Insert(rule);
                else
                    m_Rules.InsertAt(rule, index);
            }
        }

        return true;
    }

    string ResolveFont(string family, DZWUnits units)
    {
        array<string> names = new array<string>;
        DZWSource.SplitCSS(family, ",", names);
        foreach (string token : names)
        {
            string key = DZWFonts.Name(token);
            if (key == "initial" || key == "noto sans cjk" || key == "sans-serif" || key == "system-ui" || key == "serif" || key == "monospace")
                break;

            string folder;
            if (m_FontFaces)
            {
                for (int i = m_FontFaces.Count() - 1; i >= 0; i--)
                {
                    DZWFontFace face = m_FontFaces[i];
                    if (face.Name == key && (!face.Media || face.Media.Matches(units)))
                    {
                        folder = DZWFonts.Folder(face.Path);
                        if (folder != "")
                            return folder;
                    }
                }
            }
            folder = DZWFonts.Folder(DZWFonts.Lookup(key));
            if (folder != "")
                return folder;
        }
        return "DZWebView/gui/";
    }

    DZWKeyframes Sequence(string name, DZWUnits units)
    {
        if (!m_Keyframes)
            return null;

        for (int i = m_Keyframes.Count() - 1; i >= 0; i--)
        {
            DZWKeyframes frames = m_Keyframes[i];
            if (frames.Name == name && (!frames.Media || frames.Media.Matches(units)))
                return frames;
        }

        return null;
    }

    bool Tracks(DZWNode node)
    {
        foreach (DZWCompound part : m_Interactive)
        {
            if (part.Matches(node, true))
                return true;
        }

        return false;
    }

    // Generated text is never parsed as markup, including attribute values.
    protected DZWNode Generated(DZWNode owner, DZWNode previous, string tag, DZWStyle style, DZWUnits units)
    {
        DZWNode box = previous;
        if (style)
        {
            if (!box)
            {
                box = new DZWNode(tag);
                box.Parent = owner;
            }

            style.Defaults(box);
            style.Remote = Remote;
            style.Compute(box, units, this);
            string content = style.Values.Get("content");
            if (content != "" && content != "none" && content != "normal")
            {
                array<string> pieces = new array<string>;
                DZWStyle.Words(content, pieces);
                string result;
                foreach (string piece : pieces)
                {
                    int length = piece.Length();
                    string first = piece.Get(0);
                    if (length >= 2 && (first == "'" || first == "\"") && piece.Get(length - 1) == first)
                        result += piece.Substring(1, length - 2);
                    else if (length > 6 && piece.IndexOf("attr(") == 0 && piece.Get(length - 1) == ")")
                    {
                        string key = piece.Substring(5, length - 6).Trim();
                        key.ToLower();
                        result += owner.Attr.Get(key);
                    }
                }

                box.Style = style;
                box.Text = result;
                box.Box.LayoutDirty = true;
                box.Box.MetricsDirty = true;
                box.Box.IntrinsicDirty = true;
                return box;
            }
        }

        if (previous && previous.Visual)
            previous.Visual.Frame.Unlink();

        return null;
    }

    protected void Compose(DZWNode node, DZWStyle before, DZWStyle after, DZWUnits units)
    {
        DZWNode prefix = Generated(node, node.BeforeBox, "#before", before, units);
        DZWNode suffix = Generated(node, node.AfterBox, "#after", after, units);
        DZWNode run = node.TextBox;
        node.BeforeBox = prefix;
        node.AfterBox = suffix;
        if (run && ((!prefix && !suffix) || (node.Text == "" && !node.Binding)))
        {
            if (run.Visual)
                run.Visual.Frame.Unlink();

            run = null;
            node.TextBox = null;
        }

        if (!prefix && !suffix)
        {
            node.Boxes = node.Children;
            return;
        }

        array<ref DZWNode> boxes = new array<ref DZWNode>;
        if (prefix)
            boxes.Insert(prefix);

        if (node.Text != "" || node.Binding)
        {
            if (!run)
            {
                run = new DZWNode("#text");
                run.Parent = node;
                node.TextBox = run;
                node.Box.Paragraph = null;
            }

            run.Text = node.Text;
            Resolve(run, units, true);
            boxes.Insert(run);
        }

        foreach (DZWNode child : node.Children)
            boxes.Insert(child);

        if (suffix)
            boxes.Insert(suffix);

        node.Boxes = boxes;
    }

    void Resolve(DZWNode node, DZWUnits units, bool force)
    {
        if (!force && !node.Box.LayoutDirty)
            return;

        bool changed = force || node.StyleDirty;
        if (changed)
        {
            DZWStyle style = new DZWStyle;
            node.Style = style;
            style.Remote = Remote;
            node.StyleDirty = false;
            node.Box.MetricsDirty = true;
            node.Box.IntrinsicDirty = true;
            node.Box.LayoutDirty = true;
            style.Defaults(node);
            DZWStyle before;
            DZWStyle after;
            if (node.Parent && node.Tag != "#text")
            {
                foreach (DZWRule rule : m_Rules)
                {
                    if (rule.Media && !rule.Media.Matches(units))
                        continue;

                    if (!rule.Matches(node, rule.Parts.Count() - 1))
                        continue;

                    if (rule.Pseudo == "")
                        style.Apply(rule.Properties);
                    else if (rule.Pseudo == "before")
                    {
                        if (!before)
                            before = new DZWStyle;

                        before.Apply(rule.Properties);
                    }
                    else
                    {
                        if (!after)
                            after = new DZWStyle;

                        after.Apply(rule.Properties);
                    }
                }

                if (node.InlineStyle)
                    style.Apply(node.InlineStyle);
            }

            style.Compute(node, units, this);
            if (before || after || node.BeforeBox || node.AfterBox)
            {
                if (node.IsMedia() || node.Tag == "input" || node.Tag == "br" || node.Tag == "hr" || style.Display == "table" || style.Display == "table-row" || style.Display == "table-row-group")
                {
                    before = null;
                    after = null;
                }

                Compose(node, before, after, units);
            }
        }

        // Propagate native content during the existing dirty style walk.
        // A fixed child is drawn independently of its logical ancestors.
        if (HasProjections)
            node.Projects = node.MapView || node.Tag == "item-preview" || node.Tag == "player-preview";
        bool update = changed;
        foreach (DZWNode child : node.Children)
        {
            if (SiblingRules && child.StyleDirty)
                update = true;

            Resolve(child, units, update);
            if (HasProjections && child.Projects && !child.Style.Fixed && child.Style.Display != "none" && !child.Style.Invisible)
                node.Projects = true;
        }
    }
}
