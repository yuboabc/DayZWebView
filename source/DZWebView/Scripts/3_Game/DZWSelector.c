class DZWDeclaration
{
    string Name;
    string Raw;
    string Folder;
    bool Important;

    void DZWDeclaration(string name, string value, bool important)
    {
        Name = name;
        Raw = value;
        Important = important;
    }
}

// One compound selector such as button.choice.selected:hover.
class DZWAttribute
{
    string Key;
    string Op;
    string Value;

    bool Parse(string raw)
    {
        int eq = raw.IndexOf("=");
        if (eq < 0)
            Key = raw.Trim();
        else
        {
            if (eq == 0)
                return false;

            Op = "=";
            string prefix = raw.Get(eq - 1);
            if ("~^$*|".Contains(prefix))
                Op = prefix + "=";

            Key = raw.Substring(0, eq + 1 - Op.Length()).Trim();
            Value = raw.Substring(eq + 1, raw.Length() - eq - 1).Trim();
            if (Value.Length() >= 2 && (Value.Get(0) == "'" || Value.Get(0) == "\"") && Value.Get(0) == Value.Get(Value.Length() - 1))
                Value = Value.Substring(1, Value.Length() - 2);
        }

        Key.ToLower();
        return Key != "";
    }

    bool Matches(DZWNode node)
    {
        if (!node.Attr.Contains(Key))
            return false;

        string raw = node.Attr.Get(Key);
        switch (Op)
        {
            case "=": return raw == Value;
            case "~=": return Value != "" && (" " + raw + " ").Contains(" " + Value + " ");
            case "|=": return raw == Value || raw.IndexOf(Value + "-") == 0;
            case "^=": return Value != "" && raw.IndexOf(Value) == 0;
            case "$=": return Value != "" && raw.Length() >= Value.Length() && raw.LastIndexOf(Value) == raw.Length() - Value.Length();
            case "*=": return Value != "" && raw.Contains(Value);
        }

        return true;
    }
}

// :is(), :where() and :not() accept lists of compound selectors. Each
// function in a chain must match, with :not() inverting only its own list.
class DZWAlternatives
{
    bool Negative;
    ref array<ref DZWCompound> Choices = new array<ref DZWCompound>;

    bool Matches(DZWNode node)
    {
        foreach (DZWCompound option : Choices)
        {
            if (option.Matches(node))
                return !Negative;
        }

        return Negative;
    }
}

class DZWCompound
{
    string Tag;
    string Id;
    ref array<string> Classes = new array<string>;
    ref array<ref DZWAttribute> Attributes;
    ref array<ref DZWAlternatives> Groups;
    string Relation;
    bool Root;
    bool Hover;
    bool Active;
    bool Focus;
    bool FocusWithin;
    bool Placeholder;
    bool Disabled;
    bool Enabled;
    bool Checked;
    bool Empty;
    bool Last;
    bool OfType;
    bool FromLast;
    bool Nth;
    int NthStep;
    int Offset;
    bool Interactive;
    int Weight;

    protected bool ParseIndex(string expr)
    {
        Nth = true;
        expr.Replace(" ", "");
        if (expr == "odd" || expr == "even")
        {
            NthStep = 2;
            if (expr == "odd")
                Offset = 1;

            return true;
        }

        int n = expr.IndexOf("n");
        if (n < 0)
        {
            Offset = expr.ToInt();
            return Offset > 0;
        }

        string factor = expr.Substring(0, n);
        NthStep = 1;
        if (factor == "-")
            NthStep = -1;
        else if (factor != "" && factor != "+")
            NthStep = factor.ToInt();

        if (n + 1 < expr.Length())
            Offset = expr.Substring(n + 1, expr.Length() - n - 1).ToInt();

        return true;
    }

    bool Parse(string token)
    {
        int pos = 0;
        while (pos < token.Length())
        {
            string marker = token.Get(pos);
            if (marker == "[")
            {
                int close = DZWSource.Closing(token, pos);
                if (close < 0)
                    return false;

                DZWAttribute test = new DZWAttribute;
                if (!test.Parse(token.Substring(pos + 1, close - pos - 1)))
                    return false;

                if (!Attributes)
                    Attributes = new array<ref DZWAttribute>;

                Attributes.Insert(test);
                Weight += 100;
                pos = close + 1;
                continue;
            }

            if (marker == "#" || marker == "." || marker == ":")
                pos++;
            else
                marker = "";

            int start = pos;
            while (pos < token.Length())
            {
                string ch = token.Get(pos);
                if (ch == "#" || ch == "." || ch == ":" || ch == "[" || ch == "(")
                    break;

                pos++;
            }

            if (start == pos)
                return false;

            string name = token.Substring(start, pos - start);
            if (marker == "#")
            {
                Id = name;
                Weight += 10000;
            }
            else if (marker == ".")
            {
                Classes.Insert(name);
                Weight += 100;
            }
            else if (marker == ":")
            {
                if (pos < token.Length() && token.Get(pos) == "(")
                {
                    int end = DZWSource.Closing(token, pos);
                    if (end < 0)
                        return false;

                    string arg = token.Substring(pos + 1, end - pos - 1).Trim();
                    pos = end + 1;
                    if (name == "nth-child" || name == "nth-last-child" || name == "nth-of-type" || name == "nth-last-of-type")
                    {
                        OfType = name.Contains("of-type");
                        FromLast = name.Contains("last-");
                        if (!ParseIndex(arg))
                            return false;

                        Weight += 100;
                    }
                    else if (name == "not" || name == "is" || name == "where")
                    {
                        array<string> options = new array<string>;
                        DZWSource.SplitCSS(arg, ",", options);
                        if (!options.Count())
                            return false;

                        DZWAlternatives group = new DZWAlternatives;
                        group.Negative = name == "not";
                        int highest = 0;
                        foreach (string option : options)
                        {
                            DZWCompound part = new DZWCompound;
                            if (!part.Parse(option))
                                return false;

                            group.Choices.Insert(part);
                            highest = Math.Max(highest, part.Weight);
                            Interactive = Interactive || part.Interactive;
                        }

                        if (!Groups)
                            Groups = new array<ref DZWAlternatives>;

                        Groups.Insert(group);
                        if (name != "where")
                            Weight += highest;
                    }
                    else
                        return false;

                    continue;
                }

                Weight += 100;
                switch (name)
                {
                    case "root": Root = true; break;
                    case "hover": Hover = true; break;
                    case "active": Active = true; break;
                    case "focus": Focus = true; break;
                    case "focus-within": FocusWithin = true; break;
                    case "placeholder-shown": Placeholder = true; break;
                    case "disabled": Disabled = true; break;
                    case "enabled": Enabled = true; break;
                    case "checked": Checked = true; break;
                    case "empty": Empty = true; break;
                    case "first-child": Nth = true; Offset = 1; break;
                    case "last-child": Last = true; break;
                    case "only-child": Last = true; Nth = true; Offset = 1; break;
                    case "first-of-type": OfType = true; Nth = true; Offset = 1; break;
                    case "last-of-type": OfType = true; Last = true; break;
                    case "only-of-type": OfType = true; Last = true; Nth = true; Offset = 1; break;
                    default: return false;
                }
            }
            else if (name != "*")
            {
                Tag = name;
                Tag.ToLower();
                Weight++;
            }
        }

        Interactive = Interactive || Hover || Active || Focus || FocusWithin;
        return true;
    }

    bool Matches(DZWNode node, bool structural = false)
    {
        if (!node.Parent || node.Tag == "#text")
            return false;

        if (Tag != "" && Tag != node.Tag)
            return false;

        if (Id != "" && Id != node.Id)
            return false;

        if (Root && node.Parent.Parent)
            return false;

        foreach (string name : Classes)
        {
            if (!node.HasClass(name))
                return false;
        }

        if (Attributes)
        {
            foreach (DZWAttribute test : Attributes)
            {
                if (!test.Matches(node))
                    return false;
            }
        }

        if (Empty && (node.Children.Count() || node.Text != ""))
            return false;

        if (Nth || Last)
        {
            int index = node.ElementIndex;
            int count = node.Parent.ElementCount;
            if (OfType)
            {
                count = 0;
                foreach (DZWNode child : node.Parent.Children)
                {
                    if (child.Tag == node.Tag)
                        count++;

                    if (child == node)
                        index = count;
                }
            }

            if (Last && index != count)
                return false;

            if (FromLast)
                index = count - index + 1;

            if (Nth)
            {
                int diff = index - Offset;
                if (NthStep == 0 && diff != 0)
                    return false;
                if (NthStep != 0 && (diff % NthStep != 0 || diff / NthStep < 0))
                    return false;
            }
        }

        if (structural)
            return true;

        if (Groups)
        {
            foreach (DZWAlternatives group : Groups)
            {
                if (!group.Matches(node))
                    return false;
            }
        }

        if (FocusWithin && !node.FocusWithin)
            return false;
        if (Placeholder && (node.Tag != "input" || node.Value != "" || !node.Attr.Contains("placeholder")))
            return false;

        if (Checked && !node.Checked)
            return false;
        if (Enabled && (node.Disabled || (!node.IsButton() && node.Tag != "input" && !node.MapView)))
            return false;

        if ((Hover && !node.Hover) || (Active && !node.Active))
            return false;

        if ((Focus && !node.Focus) || (Disabled && !node.Disabled))
            return false;

        return true;
    }
}

class DZWRule
{
    string Pseudo;
    bool Sibling;
    ref array<ref DZWCompound> Parts = new array<ref DZWCompound>;
    ref array<ref DZWDeclaration> Properties;
    int Weight;
    ref DZWMedia Media;

    bool Compile(string selector, bool stylesheet = false)
    {
        if (stylesheet)
        {
            int pseudoAt = selector.LastIndexOf(":");
            if (pseudoAt >= 0)
            {
                string name = selector.Substring(pseudoAt + 1, selector.Length() - pseudoAt - 1);
                if (name == "before" || name == "after")
                {
                    Pseudo = name;
                    Weight++;
                    if (pseudoAt > 0 && selector.Get(pseudoAt - 1) == ":")
                        pseudoAt--;

                    selector = selector.Substring(0, pseudoAt);
                    if (!pseudoAt || " >+~".Contains(selector.Get(pseudoAt - 1)))
                        selector += "*";
                }
            }
        }

        // Combinators may touch selectors, but a quoted attribute value
        // or an nth-child expression may itself contain spaces and '+'.
        string normalized;
        int depth = 0;
        int start = 0;
        for (int i = 0; i < selector.Length(); i++)
        {
            string ch = selector.Get(i);
            if (ch == "(" || ch == "[")
                depth++;
            else if (ch == ")" || ch == "]")
                depth--;
            else if (!depth && (ch == ">" || ch == "+" || ch == "~"))
            {
                normalized += selector.Substring(start, i - start) + " " + ch + " ";
                start = i + 1;
            }
        }

        normalized += selector.Substring(start, selector.Length() - start);
        array<string> tokens = new array<string>;
        DZWSource.SplitCSS(normalized, " ", tokens);
        string relation;
        foreach (string token : tokens)
        {
            if (token == ">" || token == "+" || token == "~")
            {
                if (relation != "" || Parts.Count() == 0)
                    return false;

                relation = token;
                if (token != ">")
                    Sibling = true;

                continue;
            }

            DZWCompound part = new DZWCompound;
            if (!part.Parse(token))
                return false;

            part.Relation = relation;
            relation = "";
            Weight += part.Weight;
            Parts.Insert(part);
        }

        return relation == "" && Parts.Count() > 0;
    }

    // Match right to left. A descendant may have more than one possible ancestor.
    bool Matches(DZWNode node, int index)
    {
        DZWCompound part = Parts[index];
        if (!part.Matches(node))
            return false;

        if (index == 0)
            return true;

        if (part.Relation == "+" || part.Relation == "~")
        {
            DZWNode sibling = node.Previous;
            while (sibling)
            {
                if (Matches(sibling, index - 1))
                    return true;
                if (part.Relation == "+")
                    break;

                sibling = sibling.Previous;
            }

            return false;
        }

        DZWNode ancestor = node.Parent;
        while (ancestor && ancestor.Parent)
        {
            if (Matches(ancestor, index - 1))
                return true;

            if (part.Relation == ">")
                break;

            ancestor = ancestor.Parent;
        }

        return false;
    }
}
