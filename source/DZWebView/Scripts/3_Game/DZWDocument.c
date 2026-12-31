// Shared text and local resource handling.
class DZWSource
{
    // Native Substring/SubstringUtf8 truncate at 8191 bytes in DayZ 1.30.
    // Join bounded byte ranges without applying case conversion to the page.
    static string Slice(string source, int start, int length)
    {
        if (start == 0 && length == source.Length())
            return source;

        string result;
        while (length > 8191)
        {
            result += source.Substring(start, 8191);
            start += 8191;
            length -= 8191;
        }

        return result + source.Substring(start, length);
    }

    static bool Space(string ch)
    {
        return ch == " " || ch == "\t" || ch == "\r" || ch == "\n";
    }

    static string Spaces(string text)
    {
        int pos = 0;
        int length = text.Length();
        string result;
        while (pos < length)
        {
            while (pos < length && Space(text.Get(pos)))
                pos++;

            int start = pos;
            while (pos < length && !Space(text.Get(pos)))
                pos++;

            if (pos > start)
            {
                if (result != "")
                    result += " ";

                result += Slice(text, start, pos - start);
            }
        }

        return result;
    }

    // Split a CSS list only between complete values. Quoted attribute values
    // and nested var(), rgb(), minmax() and calc() may contain separators.
    static void SplitCSS(string text, string separator, array<string> parts)
    {
        // A single property or selector has no delimiter to disambiguate.
        // Keep the quote/function scanner for actual lists.
        if (!text.Contains(separator))
        {
            text.TrimInPlace();
            if (text != "")
                parts.Insert(text);
            return;
        }

        int start = 0;
        int depth = 0;
        string quote;
        for (int pos = 0; pos <= text.Length(); pos++)
        {
            if (pos < text.Length())
            {
                string ch = text.Get(pos);
                if (quote != "")
                {
                    if (ch == "\\")
                        pos++;
                    else if (ch == quote)
                        quote = "";

                    continue;
                }

                if (ch == "'" || ch == "\"")
                    quote = ch;
                else if (ch == "(" || ch == "[")
                    depth++;
                else if (ch == ")" || ch == "]")
                    depth--;

                if (depth != 0 || ch != separator)
                    continue;
            }

            if (pos > start)
            {
                string part = text.Substring(start, pos - start).Trim();
                if (part != "")
                    parts.Insert(part);
            }

            start = pos + 1;
        }
    }

    // Return the matching delimiter, ignoring nested functions and strings.
    static int Closing(string text, int open)
    {
        string token = text.Get(open);
        string close = ")";
        if (token == "[")
            close = "]";
        else if (token == "{")
            close = "}";

        int depth = 1;
        string quote;
        for (int i = open + 1; i < text.Length(); i++)
        {
            string ch = text.Get(i);
            if (quote != "")
            {
                if (ch == "\\")
                    i++;
                else if (ch == quote)
                    quote = "";
            }
            else if (ch == "'" || ch == "\"")
                quote = ch;
            else if (ch == token)
                depth++;
            else if (ch == close)
            {
                depth--;
                if (!depth)
                    return i;
            }
        }

        return -1;
    }

    protected static string DecodeEntity(string name)
    {
        switch (name)
        {
            case "amp": return "&";
            case "lt": return "<";
            case "gt": return ">";
            case "quot": return "\"";
            case "apos": return "'";
            case "nbsp": return " ";
            case "copy": return "©";
            case "reg": return "®";
            case "hellip": return "…";
            case "mdash": return "—";
            case "ndash": return "–";
            case "middot": return "·";
            case "bull": return "•";
            case "times": return "×";
            case "deg": return "°";
            case "laquo": return "«";
            case "raquo": return "»";
            case "larr": return "←";
            case "rarr": return "→";
        }

        if (name.Length() < 2 || name.Get(0) != "#")
            return "";

        int radix = 10;
        int start = 1;
        name.ToLower();
        if (name.Get(1) == "x")
        {
            radix = 16;
            start++;
        }

        if (start == name.Length())
            return "";

        int scalar = 0;
        for (int i = start; i < name.Length(); i++)
        {
            int digit = "0123456789abcdef".IndexOf(name.Get(i));
            if (digit < 0 || digit >= radix)
                return "";

            scalar = scalar * radix + digit;
            if (scalar > 0x10ffff)
                return "�";
        }

        if (scalar == 0 || (scalar >= 0xd800 && scalar <= 0xdfff))
            return "�";

        // AsciiToString emits one byte. Encode the scalar as UTF-8.
        if (scalar < 128)
            return scalar.AsciiToString();

        int lead = 192;
        int bytes = 1;
        if (scalar >= 65536)
        {
            lead = 240;
            bytes = 3;
        }
        else if (scalar >= 2048)
        {
            lead = 224;
            bytes = 2;
        }

        string suffix;
        for (int j = 0; j < bytes; j++)
        {
            int tail = 128 + (scalar & 63);
            suffix = tail.AsciiToString() + suffix;
            scalar = scalar >> 6;
        }

        lead += scalar;
        return lead.AsciiToString() + suffix;
    }

    static string Decode(string text)
    {
        int pos = text.IndexOf("&");
        if (pos < 0)
            return text;

        string result;
        int start = 0;
        while (pos >= 0)
        {
            int end = pos + 1;
            while (end < text.Length() && end - pos <= 12 && text.Get(end) != ";" && text.Get(end) != "&")
                end++;

            if (end < text.Length() && text.Get(end) == ";")
            {
                string value = DecodeEntity(text.Substring(pos + 1, end - pos - 1));
                if (value != "")
                {
                    result += Slice(text, start, pos - start) + value;
                    start = end + 1;
                }
            }

            pos = text.IndexOfFrom(end, "&");
        }

        return result + Slice(text, start, text.Length() - start);
    }

    static bool Read(string path, out string content)
    {
        FileHandle file = OpenFile(path, FileMode.READ);
        if (!file)
            return false;

        // Use the same string read as JsonFileLoader. Preserve line breaks and UTF-8.
        ReadFile(file, content, 100000000);
        CloseFile(file);
        if (content.IndexOf("﻿") == 0)
            content = Slice(content, 3, content.Length() - 3);

        return true;
    }

    static string Directory(string path)
    {
        path.Replace("\\", "/");
        int slash = path.LastIndexOf("/");
        if (slash < 0)
            return "";

        return path.Substring(0, slash + 1);
    }

    static string ResolveImage(string folder, string source, DZWRemoteResources remote)
    {
        if (source == "" || (!remote && source.Contains("://")))
            return "";
        if (remote)
            return remote.Image(folder, source);
        return Resolve(folder, source);
    }

    static string Resolve(string folder, string path)
    {
        path.Replace("\\", "/");
        if (path.IndexOf("/") == 0)
            return path.Substring(1, path.Length() - 1);

        if (path.IndexOf("set:") == 0 || path.IndexOf("$") == 0)
            return path;

        string joined = folder + path;
        if (!joined.Contains("./"))
            return joined;

        array<string> pieces = new array<string>;
        joined.Split("/", pieces);
        array<string> resolved = new array<string>;
        foreach (string part : pieces)
        {
            if (part == "." || part == "")
                continue;

            if (part == "..")
            {
                if (resolved.Count() > 0)
                    resolved.RemoveOrdered(resolved.Count() - 1);
            }
            else
                resolved.Insert(part);
        }

        return string.Join("/", resolved);
    }
}

class DZWNode : Managed
{
    string Tag;
    string Id;
    string Classes;
    string Text;
    string Value;
    string ImagePath;
    int ImageWidth;
    int ImageHeight;
    // Script bindings outlive virtualized rows without owning the player.
    DayZPlayer PreviewPlayer;
    ref DZWMap MapView;
    ref DZWebCanvas CanvasView;
    ref DZWebVideo VideoView;
    string Click;
    string Argument;
    bool Disabled;
    bool Checked;
    bool Toggle;
    bool Radio;
    int ElementIndex;
    int ElementCount;
    int ListNumber;
    DZWNode Previous;
    bool Edited;
    bool Hover;
    bool Active;
    bool Focus;
    bool FocusWithin;
    bool LeadingSpace;
    bool Preserve;
    bool StyleDirty = true;
    bool Projects;
    DZWNode Parent;
    DZWNode Form;
    DZWNode LabelField;
    ref array<ref DZWNode> Children = new array<ref DZWNode>;
    // The layout tree normally shares the DOM child list. A ::before or
    // ::after box adds a private list without changing selectors or bindings.
    ref array<ref DZWNode> Boxes;
    DZWNode BeforeBox;
    DZWNode AfterBox;
    DZWNode TextBox;
    ref map<string, string> Attr = new map<string, string>;
    ref array<ref DZWDeclaration> InlineStyle;
    ref DZWStyle Style;
    ref DZWBox Box = new DZWBox;
    ref DZWVisual Visual;
    ref DZWBinding Binding;

    void DZWNode(string tag, DZWNode parent = null)
    {
        Tag = tag;
        Boxes = Children;
        Parent = parent;
        if (parent)
            parent.Children.Insert(this);
    }

    bool HasClass(string token)
    {
        string names = " " + Classes + " ";
        return names.Contains(" " + token + " ");
    }

    bool IsButton()
    {
        // Native controls handle their own pointer gestures.
        if (Tag == "dayz-map" || (Tag == "video" && Attr.Contains("controls")))
            return false;

        if (Tag == "label")
            return Click != "" || LabelField || Attr.Contains("for");

        return Tag == "button" || Tag == "summary" || Click != "" || Toggle || (Tag == "a" && Attr.Get("href").IndexOf("#") == 0);
    }

    bool IsMedia()
    {
        return Tag == "img" || Tag == "item-preview" || Tag == "player-preview" || Tag == "dayz-map" || Tag == "canvas" || Tag == "video";
    }

    bool SetImagePath(string folder, string source, DZWRemoteResources remote)
    {
        string resolved = DZWSource.ResolveImage(folder, source, remote);
        if (resolved == "")
            return false;

        ImagePath = resolved;
        ImageWidth = 0;
        ImageHeight = 0;
        return true;
    }

    void IndexChildren()
    {
        ElementCount = 0;
        int number = 1;
        if (Tag == "ol" && Attr.Contains("start"))
            number = Attr.Get("start").ToInt();

        DZWNode previous;
        foreach (DZWNode child : Children)
        {
            if (child.Tag == "#text")
                continue;

            ElementCount++;
            child.ElementIndex = ElementCount;
            child.Previous = previous;
            if (child.Tag == "li")
            {
                if (child.Attr.Contains("value"))
                    number = child.Attr.Get("value").ToInt();

                child.ListNumber = number;
                number++;
            }

            previous = child;
        }
    }

    bool ContainsNode(DZWNode child)
    {
        while (child)
        {
            if (child == this)
                return true;

            child = child.Parent;
        }

        return false;
    }

    bool IsText()
    {
        return !TextBox && (Text != "" || Binding != null || Tag == "#text");
    }

    string TextContent()
    {
        if (Tag == "br")
            return "\n";

        string result = Text;
        if (!Preserve && (!Style || !Style.PreserveBreaks))
            result = DZWSource.Spaces(result);

        foreach (DZWNode child : Children)
        {
            if (child.LeadingSpace && result != "" && (!Style || !Style.PreserveSpaces))
                result += " ";

            result += child.TextContent();
        }

        return result;
    }

    // A change can move siblings through an ancestor's flex or block layout.
    // Only that path needs to be visited unless the allocated sizes change.
    void Changed(bool restyle = false)
    {
        if (restyle)
            StyleDirty = true;

        if (TextBox && TextBox.Text != Text)
        {
            TextBox.Text = Text;
            TextBox.Box.LayoutDirty = true;
            TextBox.Box.IntrinsicDirty = true;
        }

        DZWNode current = this;
        while (current)
        {
            current.Box.LayoutDirty = true;
            current.Box.IntrinsicDirty = true;
            current = current.Parent;
        }
    }

    // Markup holds a dispatch key, never a script function name.
    bool ParseAction()
    {
        Click = Attr.Get("data-action");
        Argument = Attr.Get("data-value");
        if (Click != "" || !Attr.Contains("onclick"))
            return true;

        string expr = Attr.Get("onclick").Trim();
        int open = expr.IndexOf("(");
        if (open < 0)
        {
            Click = expr;
            return true;
        }

        if (open == 0 || expr.Get(expr.Length() - 1) != ")")
            return false;

        Click = expr.Substring(0, open).Trim();
        string arg = expr.Substring(open + 1, expr.Length() - open - 2).Trim();
        if (arg == "")
            return true;

        string quote = arg.Get(0);
        if (arg.Length() < 2 || (quote != "'" && quote != "\"") || arg.Get(arg.Length() - 1) != quote)
            return false;

        Argument = arg.Substring(1, arg.Length() - 2);
        return !Argument.Contains(quote);
    }
}

// Literal parts and keys alternate. Values never re-enter the markup parser.
class DZWBinding
{
    ref array<string> Parts = new array<string>;
    ref array<string> Keys = new array<string>;

    bool Compile(string source)
    {
        int pos = 0;
        int start = source.IndexOf("{{");
        while (start >= 0)
        {
            int end = source.IndexOfFrom(start + 2, "}}");
            if (end < 0)
                return false;

            string key = source.Substring(start + 2, end - start - 2).Trim();
            if (key == "")
                return false;

            Parts.Insert(DZWSource.Slice(source, pos, start - pos));
            Keys.Insert(key);
            pos = end + 2;
            start = source.IndexOfFrom(pos, "{{");
        }

        Parts.Insert(DZWSource.Slice(source, pos, source.Length() - pos));
        return true;
    }

    string Format(map<string, string> data)
    {
        string result = Parts[0];
        foreach (int index, string key : Keys)
            result += data.Get(key) + Parts[index + 1];

        return result;
    }
}

class DZWDocument
{
    ref DZWNode Root = new DZWNode("#document");
    ref DZWLayerStack Layers;
    ref DZWStyleSheet Sheet = new DZWStyleSheet;
    ref map<string, DZWNode> IDs = new map<string, DZWNode>;
    ref map<string, ref array<DZWNode>> Bound = new map<string, ref array<DZWNode>>;
    string Error;
    ref DZWRemoteResources Remote;
    bool HasInputs;
    string Folder;
    ref map<string, string> Templates = new map<string, string>;
    ref array<DZWNode> Toggles = new array<DZWNode>;
    ref array<DZWNode> Details = new array<DZWNode>;
    ref array<DZWNode> Controls = new array<DZWNode>;
    ref array<DZWNode> TabOrder = new array<DZWNode>;
    ref array<DZWNode> Animated = new array<DZWNode>;
    ref array<DZWNode> PlayerPreviews = new array<DZWNode>;
    ref array<DZWNode> Maps = new array<DZWNode>;
    ref array<DZWNode> Videos = new array<DZWNode>;

    // The host may update bindings while the document is in flight. ui.*
    // belongs to the active remote page only.
    map<string, string> BindRemote(map<string, string> host)
    {
        map<string, string> values = host;
        if (Remote.Rules)
        {
            values = new map<string, string>;
            foreach (string key, string initial : host)
                values.Set(key, initial);
            foreach (string uiKey, string value : Remote.Rules.Config.data)
                values.Set(uiKey, value);
        }

        foreach (string bindingKey, array<DZWNode> targets : Bound)
        {
            foreach (DZWNode node : targets)
                node.Text = node.Binding.Format(values);
        }

        return values;
    }

    protected void Register(DZWNode node)
    {
        if (node.Tag == "item-preview" || node.Tag == "player-preview" || node.MapView)
            Sheet.HasProjections = true;

        if (node.Id != "")
            IDs.Set(node.Id, node);

        if (node.Tag == "details")
            Details.Insert(node);
        if (node.Tag == "player-preview")
            PlayerPreviews.Insert(node);
        if (node.Tag == "dayz-map")
            Maps.Insert(node);
        if (node.VideoView)
            Videos.Insert(node);

        if (node.Tag == "form")
            node.Form = node;
        else if (node.Parent)
            node.Form = node.Parent.Form;

        if (node.Tag == "label")
            node.LabelField = null;

        if (node.Toggle)
            Toggles.Insert(node);
        else if (node.Tag == "input")
            HasInputs = true;

        if (node.Tag == "input")
        {
            Controls.Insert(node);
            DZWNode label = node.Parent;
            while (label && label.Tag != "label")
                label = label.Parent;

            if (label && !label.Attr.Contains("for") && !label.LabelField)
                label.LabelField = node;
        }

        if ((node.Tag == "input" || (node.IsButton() && node.Tag != "label")) && node.Attr.Get("tabindex").ToInt() >= 0)
            TabOrder.Insert(node);

        if (!node.Binding)
            return;

        foreach (string key : node.Binding.Keys)
        {
            if (!Bound.Contains(key))
                Bound.Set(key, new array<DZWNode>);

            array<DZWNode> targets = Bound.Get(key);
            if (targets.Find(node) == -1)
                targets.Insert(node);
        }
    }

    void IndexTree(DZWNode node)
    {
        if (node == Root)
        {
            IDs.Clear();
            Bound.Clear();
            Toggles.Clear();
            Details.Clear();
            Controls.Clear();
            TabOrder.Clear();
            PlayerPreviews.Clear();
            Maps.Clear();
            Videos.Clear();
            HasInputs = false;
        }

        Register(node);
        foreach (DZWNode child : node.Children)
            IndexTree(child);
    }

    bool Prepare(DZWNode node, map<string, string> data, string folder)
    {
        if ((node.Tag == "canvas" || node.Tag == "dayz-map" || node.Tag == "video") && node.Children.Count() > 0)
        {
            Error = node.Tag + " cannot contain child elements or text";
            return false;
        }

        if (node.Tag == "video")
        {
            node.VideoView = new DZWebVideo;
            Error = node.VideoView.Configure(node, folder, Remote);
            if (Error != "")
                return false;
        }
        else if (node.Tag == "canvas")
        {
            node.ImageWidth = 300;
            node.ImageHeight = 150;
            if (node.Attr.Contains("width"))
                node.ImageWidth = DZWebCanvas.Dimension(node.Attr.Get("width"));
            if (node.Attr.Contains("height"))
                node.ImageHeight = DZWebCanvas.Dimension(node.Attr.Get("height"));
            if (node.ImageWidth <= 0 || node.ImageHeight <= 0)
            {
                Error = "Canvas width and height must be positive integers. Use CSS for display units.";
                return false;
            }

            node.CanvasView = new DZWebCanvas(node.ImageWidth, node.ImageHeight, folder, Remote);
        }
        else if (node.Tag == "dayz-map")
        {
            node.ImageWidth = 480;
            node.ImageHeight = 320;
            node.MapView = new DZWMap;
            foreach (string name, string value : node.Attr)
            {
                if (!node.MapView.Configure(name, value))
                {
                    Error = "Invalid dayz-map attribute: " + name;
                    return false;
                }
            }
        }

        // Fragments and repeated templates inherit the source document's origin.
        if (node.Tag == "item-preview" || node.Tag == "player-preview")
        {
            if (Remote)
            {
                Error = node.Tag + " is only available in local documents";
                return false;
            }

            // A preview has no texture to probe for its intrinsic size.
            if (node.Tag == "player-preview")
            {
                node.ImageWidth = 180;
                node.ImageHeight = 320;
            }
            else
            {
                node.ImageWidth = 48;
                node.ImageHeight = 48;
            }
        }

        node.Id = node.Attr.Get("id");
        if (node.Id != "" && (IDs.Contains(node.Id) || Templates.Contains(node.Id)))
        {
            Error = "Duplicate id: " + node.Id;
            return false;
        }

        node.Classes = DZWSource.Spaces(node.Attr.Get("class"));
        node.Disabled = node.Attr.Contains("disabled");
        node.Checked = node.Attr.Contains("checked");
        if (!node.ParseAction())
        {
            Error = "Expected a named action with at most one string argument";
            return false;
        }

        if (node.Attr.Contains("style"))
        {
            node.InlineStyle = new array<ref DZWDeclaration>;
            if (!Sheet.Declarations(node.Attr.Get("style"), node.InlineStyle))
            {
                Error = Sheet.Error;
                return false;
            }
        }

        if (node.Tag == "img")
        {
            string src = node.Attr.Get("src");
            if (node.Attr.Contains("data-dayz-src"))
                src = node.Attr.Get("data-dayz-src");

            if (!node.SetImagePath(folder, src, Remote))
            {
                Error = "Invalid or undeclared image source: " + src;
                return false;
            }
        }

        if (node.Tag == "input" || node.Tag == "button")
        {
            string kind = node.Attr.Get("type");
            kind.ToLower();
            node.Radio = kind == "radio";
            node.Toggle = node.Radio || kind == "checkbox";
            node.Value = node.Attr.Get("value");
            if (node.Toggle && !node.Attr.Contains("value"))
                node.Value = "on";
        }

        // A text-only element uses its own box. Mixed content keeps source order.
        if (node.Parent && node.Children.Count() == 1 && node.Children[0].Tag == "#text")
        {
            node.Text = node.Children[0].Text;
            node.Children.Clear();
        }

        if (node.Text.Contains("{{"))
        {
            node.Binding = new DZWBinding;
            if (!node.Binding.Compile(node.Text))
            {
                Error = "Malformed {{key}} binding in <" + node.Tag + ">";
                return false;
            }

            node.Text = node.Binding.Format(data);
        }

        Register(node);
        node.IndexChildren();
        foreach (DZWNode child : node.Children)
        {
            if (!Prepare(child, data, folder))
                return false;
        }

        return true;
    }
}
