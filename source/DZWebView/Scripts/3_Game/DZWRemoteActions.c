// Version 1 declarative actions. These are UI operations, never source code.
// Only named actions already registered by the owner can cross into the mod.
class DZWRemoteStep
{
    string op;
    string id;
    string key;
    string value;
    string when;

    bool Valid(DZWDocument page)
    {
        if (when != "" && when != "checked" && when != "unchecked")
            return false;

        if (op == "data")
            return key.IndexOf("ui.") == 0 && key.Length() > 3;
        if (op == "emit")
            return key != "";

        DZWNode node = page.IDs.Get(id);
        if (!node)
            return false;

        switch (op)
        {
            case "text":
                return !node.Binding && node.Children.Count() == 0 && node.Tag != "input" && node.Tag != "img";
            case "value":
                return node.Tag == "input";
            case "image":
                return node.Tag == "img" && page.Remote.Image(page.Folder, value) != "";
            case "scroll":
                return value == "start" || value == "center" || value == "end" || value == "nearest";
        }

        if (value != "true" && value != "false" && value != "toggle" && value != "$checked")
            return false;

        switch (op)
        {
            case "visible":
            case "disabled":
                return true;
            case "class":
                return key != "" && !key.Contains(" ");
            case "checked":
                return node.Toggle;
            case "open":
                return node.Tag == "details";
        }

        return false;
    }

    protected bool Flag(bool current, DZWebEvent e)
    {
        if (value == "toggle")
            return !current;
        if (value == "$checked")
            return e.Checked;
        return value == "true";
    }

    bool Execute(DZWebView view, DZWDocument page, DZWebEvent e)
    {
        DZWNode node = page.IDs.Get(id);
        if (!node && op != "data")
            return false;

        string text = value;
        if (value == "$value")
            text = e.Value;
        else if (value == "$argument")
            text = e.Argument;
        else if (value == "$id")
            text = e.Id;

        switch (op)
        {
            case "data":
                view.SetData(key, text);
                return true;
            case "text":
                return view.SetText(id, text);
            case "value":
                return view.SetValue(id, text);
            case "image":
                return view.SetAttribute(id, "src", value);
            case "visible":
                return view.SetVisible(id, Flag(!node.Attr.Contains("hidden"), e));
            case "disabled":
                return view.SetDisabled(id, Flag(node.Disabled, e));
            case "class":
                return view.SetClass(id, key, Flag(node.HasClass(key), e));
            case "checked":
                return view.SetChecked(id, Flag(node.Checked, e));
            case "open":
                return view.SetOpen(id, Flag(view.IsOpen(id), e));
            case "scroll":
                return view.ScrollIntoView(id, value);
        }
        return false;
    }
}

class DZWRemoteAction
{
    string name;
    ref array<ref DZWRemoteStep> steps;
}

class DZWRemoteConfig
{
    int version;
    ref map<string, string> data = new map<string, string>;
    ref array<ref DZWRemoteAction> actions;
}

class DZWRemoteActions
{
    ref DZWRemoteConfig Config;
    ref map<string, DZWRemoteAction> Handlers = new map<string, DZWRemoteAction>;

    bool Parse(string json, DZWDocument page, out string reason)
    {
        Config = new DZWRemoteConfig;
        if (!JsonFileLoader<DZWRemoteConfig>.LoadData(json, Config, reason))
            return false;

        reason = "Expected actions version 1";
        if (!Config || Config.version != 1 || !Config.actions || !Config.data)
            return false;

        foreach (string key, string initial : Config.data)
        {
            if (key.IndexOf("ui.") != 0 || key.Length() <= 3)
            {
                reason = "Page data keys must start with ui.";
                return false;
            }
        }

        foreach (DZWRemoteAction action : Config.actions)
        {
            if (!action || action.name == "" || !action.steps || !action.steps.Count() || !Handlers.Insert(action.name, action))
            {
                reason = "Missing or duplicate action";
                return false;
            }
            foreach (int index, DZWRemoteStep step : action.steps)
            {
                // A host callback may close the menu or load a new page.
                if (!step || !step.Valid(page) || (step.op == "emit" && index + 1 != action.steps.Count()))
                {
                    reason = "Invalid step " + index.ToString() + " of " + action.name;
                    return false;
                }
            }
        }

        reason = "";
        return true;
    }
}
