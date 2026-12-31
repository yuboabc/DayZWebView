// Cascade data belongs to one element. Inherited text properties are computed
// top-down. Lengths that depend on a parent box remain unresolved until layout.
class DZWStyle extends DZWTransform
{
    ref map<string, string> Values = new map<string, string>;
    protected ref array<DZWDeclaration> m_Pending;
    protected ref array<string> m_Important;
    protected DZWStyle m_Parent;

    string Display = "block";
    string TextAlign = "left";
    string LineRule = "1.35";
    string Align;
    string Justify;
    string Overflow;
    int Foreground = 0xffffffff;
    int Background;
    string Gradient;
    string ImagePath;
    DZWRemoteResources Remote;
    float Ratio;
    // Clockwise from the top edge. Corner properties start at top left.
    int Stroke[4];
    int Edge[4];
    bool Shadow;
    int ShadowColor;
    int ShadowX;
    int ShadowY;
    int ShadowBlur;
    int ShadowSpread;
    // Measurements, labels and inputs use the same native layout pair.
    string FontFolder = "DZWebView/gui/";
    int Font = 16;
    int ExactFont;
    int LetterSpacing;
    int MaxLines;
    string Transform;
    string Decoration;
    string ListStyle;
    bool Ellipsis;
    bool BreakAll;
    float Line;
    float Opacity = 1;
    float Border;
    float Grow;
    float Shrink = 1;
    bool Bold;
    bool Italic;
    bool NoWrap;
    bool PreserveSpaces;
    bool PreserveBreaks;
    bool Absolute;
    bool Fixed;
    int Sort;
    bool Column;
    bool Reverse;
    bool WrapReverse;
    int Order;
    bool Wrap;
    bool Scroll;
    bool Inline;
    bool ContentBox;
    bool Hidden;
    bool Invisible;
    bool IgnorePointer;
    float PivotX;
    float PivotY;
    DZWUnits Units;
    ref array<ref DZWAnimationSpec> Animations;
    ref array<ref DZWTiming> Transitions;
    int TextShadowX;
    int TextShadowY;
    int TextShadowBlur;
    int TextShadowColor;
    int Outline;
    int OutlineColor;

    void Defaults(DZWNode node)
    {
        if (node.Parent)
        {
            m_Parent = node.Parent.Style;
            Foreground = m_Parent.Foreground;
            Font = m_Parent.Font;
            LetterSpacing = m_Parent.LetterSpacing;
            Transform = m_Parent.Transform;
            Decoration = m_Parent.Decoration;
            ListStyle = m_Parent.ListStyle;
            BreakAll = m_Parent.BreakAll;
            Bold = m_Parent.Bold;
            Italic = m_Parent.Italic;
            TextAlign = m_Parent.TextAlign;
            LineRule = m_Parent.LineRule;
            NoWrap = m_Parent.NoWrap;
            IgnorePointer = m_Parent.IgnorePointer;
            Invisible = m_Parent.Invisible;
            TextShadowX = m_Parent.TextShadowX;
            TextShadowY = m_Parent.TextShadowY;
            TextShadowBlur = m_Parent.TextShadowBlur;
            TextShadowColor = m_Parent.TextShadowColor;
            Outline = m_Parent.Outline;
            OutlineColor = m_Parent.OutlineColor;
            PreserveSpaces = m_Parent.PreserveSpaces;
            PreserveBreaks = m_Parent.PreserveBreaks;
        }

        switch (node.Tag)
        {
            case "#document":
                Values.Set("overflow-y", "auto");
                break;
            case "head":
                Display = "none";
                break;
            case "pre":
                NoWrap = true;
                PreserveSpaces = true;
                PreserveBreaks = true;
                break;
            case "summary":
                ListStyle = "disclosure";
                Values.Set("padding-left", "1.4em");
                break;
            case "ol":
                ListStyle = "decimal";
                Values.Set("padding-left", "2em");
                break;
            case "ul":
                ListStyle = "disc";
                Values.Set("padding-left", "1.5em");
                break;
            case "li":
                Display = "list-item";
                break;
            case "table":
                Display = "table";
                break;
            case "thead":
            case "tbody":
            case "tfoot":
                Display = "table-row-group";
                break;
            case "tr":
                Display = "table-row";
                break;
            case "th":
            case "td":
                Display = "table-cell";
                Values.Set("vertical-align", "middle");
                if (node.Tag == "th")
                {
                    TextAlign = "center";
                    Bold = true;
                }
                break;
            case "caption":
                TextAlign = "center";
                break;
            case "blockquote":
                Values.Set("margin-left", "2em");
                Values.Set("margin-right", "2em");
                break;
            case "mark":
                Foreground = 0xff000000;
                Background = 0xffffff00;
                Display = "inline";
                break;
            case "u":
            case "ins":
                Decoration = "underline";
                Display = "inline";
                break;
            case "s":
            case "del":
                Decoration = "line-through";
                Display = "inline";
                break;
            case "code":
            case "#before":
            case "#after":
            case "#text":
            case "span":
            case "a":
            case "small":
            case "label":
            case "img":
            case "video":
            case "item-preview":
            case "player-preview":
            case "dayz-map":
            case "canvas":
            case "br":
                Display = "inline";
                if (node.Tag == "img" || node.Tag == "video")
                    Foreground = 0xffffffff;

                if (node.Tag == "small")
                    Values.Set("font-size", "0.84em");
                break;
            case "b":
            case "strong":
                Display = "inline";
                Bold = true;
                break;
            case "i":
            case "em":
                Display = "inline";
                Italic = true;
                break;
            case "h1":
            case "h2":
            case "h3":
            case "h4":
            case "h5":
            case "h6":
                Bold = true;
                float size = 2.2 - node.Tag.Get(1).ToInt() * 0.2;
                Values.Set("font-size", size.ToString() + "em");
                break;
            case "hr":
                Values.Set("height", "1px");
                Background = 0x50ffffff;
                break;
            case "button":
            case "input":
                Display = "inline-block";
                if (node.Toggle)
                {
                    Values.Set("width", "18px");
                    Values.Set("height", "18px");
                    Values.Set("border-width", "1px");
                    Values.Set("border-color", "#819099");
                    Values.Set("border-radius", "4px");
                    if (node.Radio)
                        Values.Set("border-radius", "50%");

                    Background = 0xff1c292e;
                    if (node.Checked)
                        Background = 0xff288a77;

                    Foreground = 0xffffffff;
                    break;
                }

                Values.Set("padding-top", "7px");
                Values.Set("padding-bottom", "7px");
                Values.Set("padding-left", "12px");
                Values.Set("padding-right", "12px");
                Background = 0xff303940;
                if (node.Tag == "button")
                    TextAlign = "center";
                break;
        }

        if (node.Attr.Contains("width"))
            Values.Set("width", node.Attr.Get("width"));

        if (node.Attr.Contains("height"))
            Values.Set("height", node.Attr.Get("height"));
    }

    void Apply(array<ref DZWDeclaration> properties)
    {
        if (!m_Pending)
            m_Pending = new array<DZWDeclaration>;

        foreach (DZWDeclaration item : properties)
        {
            if (item.Name.IndexOf("--") == 0)
                Assign(item.Name, item.Raw, item.Important);
            else
                m_Pending.Insert(item);
        }
    }

    void Assign(string name, string value, bool important)
    {
        if (important)
        {
            if (!m_Important)
                m_Important = new array<string>;

            m_Important.Insert(name);
        }
        else if (m_Important && m_Important.Find(name) >= 0)
            return;

        Values.Set(name, value);
    }

    string Variables(string raw, string stack = " ")
    {
        int pos = raw.IndexOf("var(");
        while (pos >= 0)
        {
            int end = DZWSource.Closing(raw, pos + 3);
            if (end == -1)
                return "";

            string key = raw.Substring(pos + 4, end - pos - 4);
            string replacement = "";
            int comma = key.IndexOf(",");
            string fallback = "";
            if (comma >= 0)
            {
                fallback = key.Substring(comma + 1, key.Length() - comma - 1).Trim();
                key = key.Substring(0, comma);
            }

            key.TrimInPlace();
            DZWStyle owner = this;
            while (owner && !owner.Values.Contains(key))
                owner = owner.m_Parent;

            if (owner && !stack.Contains(" " + key + " "))
                replacement = owner.Variables(owner.Values.Get(key), stack + key + " ");
            else if (!owner && key.IndexOf("--dzw-layer-") == 0)
                replacement = DZWLayer.Preset(key);

            // Do not evaluate an unused fallback. It may refer to an unset
            // variable or contain a complete calc(), gradient or rgb() value.
            if (replacement == "" && fallback != "")
                replacement = Variables(fallback, stack);

            if (replacement == "")
                return "";

            raw = raw.Substring(0, pos) + replacement + raw.Substring(end + 1, raw.Length() - end - 1);
            pos = raw.IndexOfFrom(pos + replacement.Length(), "var(");
        }

        return raw;
    }

    // Split on top-level whitespace, preserving calc(), minmax() and rgba().
    static void Words(string value, array<string> parts)
    {
        DZWSource.SplitCSS(value, " ", parts);
    }

    static string ImageURL(string value, int end)
    {
        string path = value.Substring(4, end - 4).Trim();
        if (path.Length() >= 2 && (path.Get(0) == "'" || path.Get(0) == "\"") && path.Get(0) == path.Get(path.Length() - 1))
            path = path.Substring(1, path.Length() - 2);
        return path;
    }

    protected void Expand(DZWDeclaration item)
    {
        string name = item.Name;
        string value = item.Raw;
        bool important = item.Important;
        if (value.Contains("var("))
        {
            value = Variables(value);
            if (value == "")
                return;
        }

        if (name == "animation" || name == "transition")
        {
            DZWTiming.Expand(this, name, value, important);
            return;
        }

        if ((name == "background-image" || name == "background") && value.IndexOf("url(") == 0)
        {
            int end = DZWSource.Closing(value, 3);
            if (end < 5)
                return;

            string path = ImageURL(value, end);
            if (path == "" || (!Remote && path.Contains("://")))
                return;

            if (Remote)
                path = Remote.Image(item.Folder, path);
            else
                path = DZWSource.Resolve(item.Folder, path);
            if (path == "")
                return;

            Assign("background-image", "url(" + path + ")", important);
            if (name == "background")
            {
                string rest = value.Substring(end + 1, value.Length() - end - 1).Trim();
                int slash = rest.IndexOf("/");
                if (slash >= 0)
                {
                    string size = rest.Substring(slash + 1, rest.Length() - slash - 1).Trim();
                    if (size.IndexOf("cover") == 0)
                        Assign("background-size", "cover", important);
                    else if (size.IndexOf("contain") == 0)
                        Assign("background-size", "contain", important);

                    rest = rest.Substring(0, slash).Trim();
                }

                if (rest != "" && rest != "no-repeat")
                    Assign("background-position", rest, important);
            }

            return;
        }

        if (name == "background")
        {
            if (value.IndexOf("linear-gradient(") == 0)
            {
                Assign("background-image", value, important);
                Assign("background-color", "transparent", important);
                return;
            }

            Assign("background-image", "none", important);
            name = "background-color";
        }
        if (name == "overflow")
            name = "overflow-y";
        if (name == "list-style")
            name = "list-style-type";

        bool sideBorder = name == "border-top" || name == "border-right" || name == "border-bottom" || name == "border-left";
        bool borderList = name == "border-width" || name == "border-style" || name == "border-color" || name == "border-radius";
        bool shorthand = name == "padding" || name == "margin" || name == "flex" || name == "gap" || name == "inset";
        if (name == "flex-flow" || name == "place-items" || name == "place-content" || name == "place-self" || name == "font")
            shorthand = true;
        if (!shorthand && !sideBorder && !borderList && name != "border")
        {
            Assign(name, value, important);
            return;
        }

        array<string> parts = new array<string>;
        Words(value, parts);
        int count = parts.Count();
        if (count == 0)
            return;

        string top = parts[0];
        string right = top;
        if (count > 1)
            right = parts[1];

        if (name == "font")
        {
            if (value == "inherit")
            {
                Assign("font-size", value, important);
                Assign("font-weight", value, important);
                Assign("font-style", value, important);
                Assign("line-height", value, important);
                return;
            }

            Assign("font-weight", "normal", important);
            Assign("font-style", "normal", important);
            Assign("line-height", "normal", important);
            foreach (int index, string field : parts)
            {
                if (field == "italic" || field == "oblique")
                    Assign("font-style", "italic", important);
                else if (field == "bold" || field == "bolder" || (field.Length() == 3 && field.ToInt() >= 100))
                    Assign("font-weight", field, important);
                else if (field.Contains("px") || field.Contains("em") || field.Contains("%") || field.Contains("vw") || field.Contains("vh"))
                {
                    int divider = field.IndexOf("/");
                    if (divider > 0)
                    {
                        Assign("font-size", field.Substring(0, divider), important);
                        Assign("line-height", field.Substring(divider + 1, field.Length() - divider - 1), important);
                    }
                    else
                    {
                        Assign("font-size", field, important);
                        if (index + 2 < count && parts[index + 1] == "/")
                            Assign("line-height", parts[index + 2], important);
                    }

                    break;
                }
            }
        }
        else if (name == "flex-flow")
        {
            foreach (string direction : parts)
            {
                if (direction == "wrap" || direction == "nowrap" || direction == "wrap-reverse")
                    Assign("flex-wrap", direction, important);
                else
                    Assign("flex-direction", direction, important);
            }
        }
        else if (name.IndexOf("place-") == 0)
        {
            string target = name.Substring(5, name.Length() - 5);
            Assign("align" + target, top, important);
            Assign("justify" + target, right, important);
        }
        else if (name == "gap")
        {
            Assign("row-gap", top, important);
            Assign("column-gap", right, important);
        }
        else if (name == "border" || sideBorder)
        {
            string width = "3px";
            string color = "currentcolor";
            string kind = "solid";
            foreach (string term : parts)
            {
                if (term == "none" || term == "hidden" || term == "solid")
                    kind = term;
                else if ("0123456789.".Contains(term.Get(0)) || term.IndexOf("calc(") == 0)
                    width = term;
                else
                    color = term;
            }

            string sides[4] = {"border-top", "border-right", "border-bottom", "border-left"};
            foreach (string side : sides)
            {
                if (sideBorder && name != side)
                    continue;

                Assign(side + "-width", width, important);
                Assign(side + "-style", kind, important);
                Assign(side + "-color", color, important);
            }
        }
        else if (name == "flex")
        {
            string grow = top;
            string shrink = "1";
            string basis = "0%";
            if (top == "none" || top == "auto" || top == "initial")
            {
                grow = "0";
                basis = "auto";
                if (top == "none")
                    shrink = "0";
                else if (top == "auto")
                    grow = "1";
            }
            else if (top.Contains("px") || top.Contains("%") || top.Contains("em") || top.Contains("("))
            {
                basis = top;
                grow = "1";
            }
            else if (count >= 2)
            {
                if (right == "auto" || right.Contains("px") || right.Contains("%") || right.Contains("em"))
                    basis = right;
                else
                    shrink = right;

                if (count >= 3)
                    basis = parts[2];
            }

            Assign("flex-grow", grow, important);
            Assign("flex-shrink", shrink, important);
            Assign("flex-basis", basis, important);
        }
        else
        {
            string bottom = top;
            string left = right;
            if (count >= 3)
                bottom = parts[2];
            if (count == 4)
                left = parts[3];

            if (name == "border-radius")
            {
                Assign("border-top-left-radius", top, important);
                Assign("border-top-right-radius", right, important);
                Assign("border-bottom-right-radius", bottom, important);
                Assign("border-bottom-left-radius", left, important);
                return;
            }

            if (borderList)
            {
                string suffix = name.Substring(6, name.Length() - 6);
                Assign("border-top" + suffix, top, important);
                Assign("border-right" + suffix, right, important);
                Assign("border-bottom" + suffix, bottom, important);
                Assign("border-left" + suffix, left, important);
                return;
            }

            string prefix = name + "-";
            if (name == "inset")
                prefix = "";

            Assign(prefix + "top", top, important);
            Assign(prefix + "right", right, important);
            Assign(prefix + "bottom", bottom, important);
            Assign(prefix + "left", left, important);
        }
    }

    void Compute(DZWNode node, DZWUnits units, DZWStyleSheet sheet)
    {
        Units = units;
        if (m_Pending)
        {
            foreach (DZWDeclaration item : m_Pending)
                Expand(item);

            m_Pending = null;
        }

        m_Important = null;
        if (Values.Contains("animation-name"))
            DZWTiming.Resolve(this, true, sheet);
        if (Values.Contains("transition-duration") || Values.Contains("transition-delay"))
            DZWTiming.Resolve(this, false, sheet);

        if (Values.Contains("display"))
            Display = Values.Get("display");

        if (node.Attr.Contains("hidden") || node.Tag == "head")
            Display = "none";
        if (node.Tag == "input" && node.Attr.Get("type") == "hidden")
            Display = "none";
        if (node.Parent && node.Parent.Tag == "details" && node.Tag != "summary" && !node.Parent.Attr.Contains("open"))
            Display = "none";

        if (Values.Contains("list-style-type"))
            ListStyle = Values.Get("list-style-type");

        Inline = Display == "inline" || Display == "inline-block" || Display == "inline-flex" || Display == "inline-grid";
        string position = Values.Get("position");
        Fixed = position == "fixed";
        Absolute = Fixed || position == "absolute";
        if (position == "sticky")
        {
            sheet.HasSticky = true;
            Sort = 2;
        }
        else if (Fixed)
            Sort = DZWLayer.POPUP;
        if (Values.Contains("z-index") && (!Fixed || Values.Get("z-index") != "auto"))
            Sort = Values.Get("z-index").ToInt();
        ContentBox = Values.Get("box-sizing") == "content-box";
        string ratio = Values.Get("aspect-ratio");
        if (ratio != "" && ratio != "auto")
        {
            int slash = ratio.IndexOf("/");
            Ratio = ratio.ToFloat();
            if (slash > 0)
            {
                float denominator = ratio.Substring(slash + 1, ratio.Length() - slash - 1).Trim().ToFloat();
                if (denominator > 0)
                    Ratio /= denominator;
            }
        }

        string flow = Values.Get("flex-direction");
        Column = flow == "column" || flow == "column-reverse";
        Reverse = flow == "column-reverse" || flow == "row-reverse";
        WrapReverse = Values.Get("flex-wrap") == "wrap-reverse";
        Wrap = WrapReverse || Values.Get("flex-wrap") == "wrap";
        Order = Values.Get("order").ToInt();
        Justify = Values.Get("justify-content");
        Align = Values.Get("align-items");
        if (Align == "")
            Align = "stretch";

        if (Values.Contains("flex-grow"))
            Grow = Math.Max(0, Values.Get("flex-grow").ToFloat());
        if (Values.Contains("flex-shrink"))
            Shrink = Math.Max(0, Values.Get("flex-shrink").ToFloat());

        Overflow = Values.Get("overflow-y");
        Scroll = Overflow == "scroll" || Overflow == "auto";
        Hidden = Overflow == "hidden" || Overflow == "clip" || Scroll;
        if (Values.Contains("visibility"))
            Invisible = Values.Get("visibility") != "visible";
        if (Values.Contains("pointer-events"))
            IgnorePointer = Values.Get("pointer-events") == "none";

        if (node.Parent && !node.Parent.Parent && node.Tag == "html")
            units.RootSize = 16;

        string family = Values.Get("font-family");
        if (family == "" || family == "inherit" || family == "unset")
        {
            if (m_Parent)
                FontFolder = m_Parent.FontFolder;
        }
        else
            FontFolder = sheet.ResolveFont(family, units);

        string fontSize = Values.Get("font-size");
        if (fontSize != "inherit")
            Font = Math.Max(1, Math.Round(units.Pixels(fontSize, Font, Font, Font)));
        if (node.Parent && !node.Parent.Parent && node.Tag == "html")
            units.RootSize = Font;

        if (Values.Contains("text-align"))
            TextAlign = Values.Get("text-align");
        if (Values.Contains("letter-spacing"))
            LetterSpacing = Math.Round(units.Pixels(Values.Get("letter-spacing"), Font, Font));
        if (Values.Contains("text-transform"))
            Transform = Values.Get("text-transform");
        if (Values.Contains("text-decoration"))
            Decoration = Values.Get("text-decoration");
        if (Values.Contains("word-break"))
            BreakAll = Values.Get("word-break") == "break-all";
        if (Values.Contains("white-space"))
        {
            string mode = Values.Get("white-space");
            NoWrap = mode == "nowrap" || mode == "pre";
            PreserveSpaces = mode == "pre" || mode == "pre-wrap" || mode == "break-spaces";
            PreserveBreaks = PreserveSpaces || mode == "pre-line";
        }

        MaxLines = Math.Max(0, Values.Get("line-clamp").ToInt());
        if (Values.Contains("-webkit-line-clamp"))
            MaxLines = Math.Max(0, Values.Get("-webkit-line-clamp").ToInt());

        Ellipsis = Values.Get("text-overflow") == "ellipsis" && NoWrap && Hidden;
        if (Values.Contains("font-weight"))
        {
            string weight = Values.Get("font-weight");
            if (weight == "inherit" && m_Parent)
                Bold = m_Parent.Bold;
            else
                Bold = weight == "bold" || weight == "bolder" || weight.ToInt() >= 600;
        }

        if (Values.Get("font-style") == "inherit" && m_Parent)
            Italic = m_Parent.Italic;
        else if (Values.Contains("font-style"))
            Italic = Values.Get("font-style") == "italic";

        bool ownLine = Values.Contains("line-height") && Values.Get("line-height") != "inherit";
        if (ownLine)
            LineRule = Values.Get("line-height");

        if (LineRule == "normal")
            LineRule = "1.35";

        if (LineRule.Contains("px") || LineRule.Contains("%") || LineRule.Contains("em") || LineRule.Contains("vw") || LineRule.Contains("vh") || LineRule.Contains("vmin") || LineRule.Contains("vmax"))
        {
            // Lengths and percentages inherit the computed line box. Only a
            // unitless multiplier scales again with a child's font size.
            if (ownLine || !m_Parent)
                Line = units.Pixels(LineRule, Font, Font);
            else
                Line = m_Parent.Line;
        }
        else
            Line = Font * LineRule.ToFloat();

        ExactFont = Math.Max(1, Math.Round(Font * units.TextScale));
        Line = Math.Max(1, Math.Round(Line));
        if (Values.Contains("opacity"))
            Opacity = Math.Clamp(units.Pixels(Values.Get("opacity"), 1, Font, 1), 0, 1);

        Foreground = DZWUnits.Color(Values.Get("color"), Foreground);
        if (node.Toggle && node.Checked && Values.Contains("accent-color"))
            Background = DZWUnits.Color(Values.Get("accent-color"), Background);

        Background = DZWUnits.Color(Values.Get("background-color"), Background);
        string imageValue = Values.Get("background-image");
        if (imageValue.IndexOf("linear-gradient(") == 0 && imageValue.Length() > 17)
            Gradient = imageValue;
        else if (imageValue.IndexOf("url(") == 0 && imageValue.Length() > 5)
            ImagePath = imageValue.Substring(4, imageValue.Length() - 5);

        string sides[4] = {"border-top", "border-right", "border-bottom", "border-left"};
        int defaultStroke = DZWUnits.Color(Values.Get("border-color"), Foreground);
        float defaultWidth = units.Pixels(Values.Get("border-width"), 0, Font);
        foreach (int sideIndex, string side : sides)
        {
            string kind = Values.Get(side + "-style");
            if (kind != "none" && kind != "hidden")
                Edge[sideIndex] = Math.Max(0, Math.Round(units.Pixels(Values.Get(side + "-width"), 0, Font, defaultWidth)));

            Stroke[sideIndex] = DZWUnits.Color(Values.Get(side + "-color"),defaultStroke);
            Border = Math.Max(Border, Edge[sideIndex]);
        }

        if (Values.Contains("-webkit-text-stroke"))
        {
            array<string> outlineParts = new array<string>;
            Words(Values.Get("-webkit-text-stroke"), outlineParts);
            if (outlineParts.Count() > 0)
                Outline = Math.Max(0, Math.Round(units.Pixels(outlineParts[0], 0, Font)));
            if (outlineParts.Count() > 1)
                OutlineColor = DZWUnits.Color(outlineParts[1], Foreground);
            else
                OutlineColor = Foreground;
        }

        if (Values.Contains("box-shadow"))
            ParseShadow(Values.Get("box-shadow"), units, false);
        if (Values.Contains("text-shadow"))
            ParseShadow(Values.Get("text-shadow"), units, true);
    }

    protected void ParseShadow(string shadowRule, DZWUnits units, bool text)
    {
        if (text)
            TextShadowColor = 0;

        if (shadowRule != "" && shadowRule != "none" && !shadowRule.Contains("inset"))
        {
            array<string> args = new array<string>;
            Words(shadowRule, args);
            int color = Foreground;
            int values[4];
            int offset = 0;
            foreach (string arg : args)
            {
                if (!"0123456789.-+".Contains(arg.Get(0)))
                {
                    color = DZWUnits.Color(arg, Foreground);
                    continue;
                }

                if (offset >= 4)
                    return;

                values[offset] = Math.Round(units.Pixels(arg, 0, Font));
                offset++;
            }

            if (offset < 2)
                return;

            if (text)
            {
                TextShadowX = values[0];
                TextShadowY = values[1];
                TextShadowBlur = Math.Max(1, values[2]);
                TextShadowColor = color;
            }
            else
            {
                ShadowX = values[0];
                ShadowY = values[1];
                ShadowBlur = Math.Max(0, values[2]);
                ShadowSpread = values[3];
                ShadowColor = color;
                Shadow = true;
            }
        }
    }

    protected float Origin(string value, float size)
    {
        if (value == "left" || value == "top")
            return 0;
        if (value == "right" || value == "bottom")
            return size;
        if (value == "center")
            return size * 0.5;

        return Units.Pixels(value, size, Font, size * 0.5);
    }

    void TransformBox(DZWBox box)
    {
        ReadTransform(Values.Get("transform"), Units, box, Font);
        ReadScale(Values.Get("scale"), Units, Font);
        if (!Values.Contains("transform-origin"))
            return;

        array<string> terms = new array<string>;
        Words(Values.Get("transform-origin"), terms);
        if (!terms.Count())
            return;

        string x = terms[0];
        string y = "center";
        if (terms.Count() > 1)
            y = terms[1];

        if (x == "top" || x == "bottom" || y == "left" || y == "right")
        {
            string swap = x;
            x = y;
            y = swap;
        }

        PivotX = Origin(x, box.W);
        PivotY = Origin(y, box.H);
    }
}
