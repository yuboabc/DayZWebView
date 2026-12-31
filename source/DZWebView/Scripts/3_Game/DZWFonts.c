// Font names are shared by mounted resources. CSS aliases live on each sheet.
class DZWFonts
{
    protected static ref map<string, string> s_Names;
    protected static ref map<string, string> s_Aliases;
    protected static ref map<string, string> s_Folders;
    protected static ref array<string> s_Files;

    static string Name(string value)
    {
        value.TrimInPlace();
        int n = value.Length();
        if (n >= 2 && (value.Get(0) == "'" || value.Get(0) == "\"") && value.Get(n - 1) == value.Get(0))
            value = value.Substring(1, n - 2);

        value.ToLower();
        return value;
    }

    protected static void Discover()
    {
        if (s_Names)
            return;

        s_Names = new map<string, string>;
        s_Aliases = new map<string, string>;
        s_Folders = new map<string, string>;
        s_Files = new array<string>;

        string file;
        FileAttr attr;
        string dir = "DZFonts/gui/fonts/";
        FindFileHandle found = FindFile(dir + "*.fnt", file, attr, FindFileFlags.ALL);
        if (!found)
            return;

        bool more = true;
        while (more)
        {
            if (file.Length() > 4)
            {
                string stem = file.Substring(0, file.Length() - 4);
                string path = dir + stem;
                string key = Name(stem);
                if (!s_Names.Contains(key) && FileExist(path + ".edds"))
                {
                    s_Names.Set(key, path);
                    s_Files.Insert(stem);
                }
            }
            more = FindNextFile(found, file, attr);
        }
        CloseFindFile(found);
        s_Files.Sort();

        string yahei = s_Names.Get("dz_ms_yahei");
        if (yahei != "")
        {
            s_Folders.Set(Name(yahei), "DZWebView/gui/yahei/");
            s_Aliases.Set("microsoft yahei", yahei);
            s_Aliases.Set("微软雅黑", yahei);
            s_Aliases.Set("yahei", yahei);
            s_Aliases.Set("msyh", yahei);
        }

        string pingfang = s_Names.Get("dz_pingfang");
        if (pingfang != "")
        {
            s_Folders.Set(Name(pingfang), "DZWebView/gui/pingfang/");
            s_Aliases.Set("pingfang", pingfang);
            s_Aliases.Set("pingfang sc", pingfang);
            s_Aliases.Set("苹方", pingfang);
            s_Aliases.Set("苹方-简", pingfang);
            s_Aliases.Set("平方", pingfang);
        }
    }

    // Return a copy so callers cannot mutate the client catalogue.
    static array<string> Available()
    {
        Discover();
        array<string> result = new array<string>;
        result.Copy(s_Files);
        return result;
    }

    static string Lookup(string key)
    {
        Discover();
        if (s_Names.Contains(key))
            return s_Names.Get(key);
        return s_Aliases.Get(key);
    }

    protected static string Pair(string path, bool remote)
    {
        string lower = Name(path);
        string root = "dzfonts/gui/fonts/";
        if (lower.IndexOf(root) == 0 && lower.Length() > root.Length())
        {
            Discover();
            string file = lower.Substring(root.Length(), lower.Length() - root.Length());
            if (!file.Contains("/"))
                return s_Names.Get(file);
        }

        if (remote || !FileExist(path + ".fnt") || !FileExist(path + ".edds"))
            return "";
        return path;
    }

    // Only local virtual resources can be font sources. A remote sheet may
    // name installed DZFonts faces, but cannot probe paths on the client.
    static string Source(string entry, string folder, bool remote)
    {
        int left = entry.IndexOf("(");
        if (left <= 0)
            return "";
        int right = DZWSource.Closing(entry, left);
        if (right <= left + 1)
            return "";

        string kind = Name(entry.Substring(0, left));
        if (kind == "local")
            return Lookup(Name(entry.Substring(left + 1, right - left - 1)));
        if (kind != "url" || left != 3)
            return "";

        string path = DZWStyle.ImageURL(entry, right);
        path.Replace("\\", "/");
        if (path == "" || path.Contains(":") || path.Contains("$") || path.Contains("//") || path.Contains("\"") || path.Contains("\n") || path.Contains("\r") || path.Contains("?") || path.Contains("#"))
            return "";

        int n = path.Length();
        if (n > 4 && Name(path.Substring(n - 4, 4)) == ".fnt")
            path = path.Substring(0, n - 4);

        // A leading slash pins the path to a PBO root. Also accept the
        // unprefixed virtual paths commonly used by Enforce Script.
        if (path.IndexOf("/") == 0)
        {
            if (path.Contains("./"))
                return "";
            return Pair(DZWSource.Resolve("", path), remote);
        }

        if (path.Contains("/") && !path.Contains("./"))
        {
            string direct = Pair(path, remote);
            if (direct != "")
                return direct;
        }
        if (!remote && folder != "" && !folder.Contains(":") && !folder.Contains("$"))
        {
            string relative = Pair(DZWSource.Resolve(folder, path), false);
            if (relative != "")
                return relative;
        }
        if (!path.Contains("/"))
        {
            Discover();
            return s_Names.Get(Name(path));
        }
        return "";
    }

    // DayZ chooses the native font only during widget creation. Reuse the
    // packaged templates for both measurement and rendering, once per face.
    static string Folder(string path)
    {
        if (path == "")
            return "";
        Discover();
        string key = Name(path);
        if (s_Folders.Contains(key))
            return s_Folders.Get(key);

        string base = "$profile:DZWebViewFonts";
        if (!FileExist(base))
            MakeDirectory(base);
        string folder = base + "/" + key.Hash().ToString() + "/";
        if (!FileExist(folder))
            MakeDirectory(folder);

        // The Chinese UI forces Noto on plain TextWidget. The PingFang template
        // uses MultilineTextWidget with wrapping disabled so our line breaks
        // and the requested font survive both measurement and drawing.
        array<string> layouts = {"text.layout", "input.layout"};
        foreach (string file : layouts)
        {
            string content;
            if (!DZWSource.Read("DZWebView/gui/pingfang/" + file, content))
                return "";
            content.Replace("DZFonts/gui/fonts/dz_pingfang", path);
            FileHandle writer = OpenFile(folder + file, FileMode.WRITE);
            if (!writer)
            {
                s_Folders.Set(key, "");
                return "";
            }
            FPrint(writer, content);
            CloseFile(writer);
        }
        s_Folders.Set(key, folder);
        return folder;
    }
}

class DZWFontFace
{
    string Name;
    string Path;
    ref DZWMedia Media;
}
