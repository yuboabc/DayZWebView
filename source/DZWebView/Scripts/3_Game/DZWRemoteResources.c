// Per-document resources. Only the host selects the origin. HTML, CSS and
// configuration can reference paths on that origin, never arbitrary local files.
class DZWImageSize
{
    int Width;
    int Height;
}

class DZWRemoteLink
{
    string Path;
    string InlineCSS;
    bool Actions;
}

class DZWRemoteResources
{
    static const string CACHE = "$profile:DZWebView";
    static const int MAX_IMAGES = 48;
    protected static int s_Serial;

    string Origin;
    string URL;
    DZWPageCache Cache;
    ref array<ref DZWCacheLease> Leases = new array<ref DZWCacheLease>;
    ref array<ref DZWRemoteLink> Links = new array<ref DZWRemoteLink>;
    ref array<string> Images = new array<string>;
    ref map<string, string> Files = new map<string, string>;
    ref map<string, ref DZWImageSize> Sizes = new map<string, ref DZWImageSize>;
    ref map<string, string> VideoRevisions = new map<string, string>;
    ref map<string, DZWVideoAsset> VideoFiles = new map<string, DZWVideoAsset>;
    ref DZWRemoteActions Rules;
    bool Sealed;

    void SetSize(string file, int width, int height)
    {
        if (width > 0 && height > 0 && width <= 16384 && height <= 16384)
        {
            DZWImageSize size = new DZWImageSize;
            size.Width = width;
            size.Height = height;
            Sizes.Set(file, size);
        }
    }

    static string FolderOf(string path)
    {
        int query = path.IndexOf("?");
        if (query >= 0)
            path = path.Substring(0, query);
        return DZWSource.Directory(path);
    }

    string Resolve(string folder, string href)
    {
        href.TrimInPlace();
        if (href.IndexOf(Origin) == 0)
            href = href.Substring(Origin.Length() - 1, href.Length() - Origin.Length() + 1);

        int hash = href.IndexOf("#");
        if (hash >= 0)
            href = href.Substring(0, hash);

        string parameters;
        int q = href.IndexOf("?");
        if (q >= 0)
        {
            parameters = href.Substring(q, href.Length() - q);
            href = href.Substring(0, q);
        }

        if (href == "" || href.Contains(":") || href.Contains("\\") || href.IndexOf("//") == 0 || href.IndexOf("$") == 0)
            return "";

        if (href.Get(0) == "/")
            folder = "";

        array<string> segments = new array<string>;
        array<string> parts = new array<string>;
        string combined = folder + href;
        combined.Split("/", parts);
        foreach (string part : parts)
        {
            if (part == "." || part == "")
                continue;
            if (part == "..")
            {
                if (segments.Count() == 0)
                    return "";
                segments.RemoveOrdered(segments.Count() - 1);
            }
            else
                segments.Insert(part);
        }

        if (segments.Count() == 0)
            return "";
        return string.Join("/", segments) + parameters;
    }

    string Image(string folder, string src)
    {
        if (src.IndexOf("set:") == 0)
            return src;

        string path = Resolve(folder, src);
        if (path == "")
            return "";

        if (Files.Contains(path))
            return Files.Get(path);

        if (Sealed || Images.Count() >= MAX_IMAGES)
            return "";

        string cachePath;
        if (Cache)
            cachePath = Cache.ResolveImage(path, this);
        else
        {
            s_Serial++;
            cachePath = CACHE + "\\page_" + s_Serial.ToString() + "_ca.paa";
            Leases.Insert(DZWCacheLease.Acquire(cachePath, false));
        }
        Files.Insert(path, cachePath);
        Images.Insert(path);
        return cachePath;
    }

    DZWVideoAsset Video(string folder, string src)
    {
        string path = Resolve(folder, src);
        if (!DZWebVideo.IsMP4(path))
            return null;
        if (!VideoRevisions.Contains(path))
        {
            if (Sealed || !Cache || VideoRevisions.Count() >= 8)
                return null;
            string revision = Cache.VideoRevision(path);
            if (!Cache.Offline && revision == "")
                return null;
            VideoRevisions.Insert(path, revision);
        }
        DZWVideoAsset movie = VideoFiles.Get(path);
        if (!movie)
        {
            movie = new DZWVideoAsset(path, Origin, VideoRevisions.Get(path));
            VideoFiles.Set(path, movie);
        }
        return movie;
    }

    static string TransportPath(string path)
    {
        int q = path.IndexOf("?");
        if (q < 0)
            return path + ".dzw.json";
        return path.Substring(0, q) + ".dzw.json" + path.Substring(q, path.Length() - q);
    }

    bool AddLink(string folder, string href, bool actions)
    {
        if (Links.Count() >= 48 || (actions && Rules))
            return false;

        DZWRemoteLink link = new DZWRemoteLink;
        link.Path = Resolve(folder, href);
        if (link.Path == "")
            return false;
        link.Actions = actions;
        if (actions)
            Rules = new DZWRemoteActions;

        Links.Insert(link);
        return true;
    }

    void AddStyle(string css)
    {
        DZWRemoteLink link = new DZWRemoteLink;
        link.InlineCSS = css;
        Links.Insert(link);
    }
}
