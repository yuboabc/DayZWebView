// A manifest is a list of public file revisions, never a list of local paths.
// Only resources actually referenced by the parsed page enter a snapshot.
class DZWCacheManifest
{
    int DZWCache;
    ref map<string, string> Files;

    string Revision(string path)
    {
        string token = Files.Get(path);
        int query = path.IndexOf("?");
        if (token == "" && query >= 0)
            token = Files.Get(path.Substring(0, query));

        if (token.Length() != 64)
            return "";
        for (int i = 0; i < token.Length(); i++)
        {
            if ("0123456789abcdef".IndexOf(token.Get(i)) < 0)
                return "";
        }
        return token;
    }
}

class DZWCacheItem
{
    string Revision;
    int Check;
    int FileID;
    int Bytes;
    int Width;
    int Height;
}

class DZWCacheSnapshot
{
    string URL;
    int Generation;
    ref map<string, ref DZWCacheItem> Items = new map<string, ref DZWCacheItem>;
}

// Views can still display a previous generation while a replacement loads.
// Remove retired files after the last document using them releases its lease.
class DZWCacheLease
{
    protected static ref map<string, DZWCacheLease> s_Open = new map<string, DZWCacheLease>;
    string Path;
    bool Keep;

    static DZWCacheLease Acquire(string path, bool keep)
    {
        DZWCacheLease lease = s_Open.Get(path);
        if (!lease)
        {
            lease = new DZWCacheLease;
            lease.Path = path;
            lease.Keep = keep;
            s_Open.Set(path, lease);
        }
        return lease;
    }

    static void Retire(string path)
    {
        DZWCacheLease lease = s_Open.Get(path);
        if (lease)
            lease.Keep = false;
        else if (FileExist(path))
            DeleteFile(path);
    }

    void ~DZWCacheLease()
    {
        if (s_Open)
            s_Open.Remove(Path);
        if (!Keep && FileExist(Path))
            DeleteFile(Path);
    }
}

class DZWPageCache
{
    protected string m_URL;
    protected string m_Base;
    protected ref DZWCacheSnapshot m_Saved;
    protected ref DZWCacheSnapshot m_Next;
    protected ref DZWCacheManifest m_Manifest;
    protected Widget m_Host;
    protected bool m_Changed;
    protected ref array<ref DZWCacheLease> m_TextFiles = new array<ref DZWCacheLease>;
    bool Offline;
    int Hits;

    void DZWPageCache(string origin, string path, Widget host)
    {
        m_URL = origin + path;
        m_Host = host;
        // Hashes only select local slots. The exact URL must match as well.
        int hostHash = origin.Hash();
        int pageHash = m_URL.Hash();
        m_Base = DZWRemoteResources.CACHE + "\\v1_" + hostHash.ToString() + "_" + pageHash.ToString() + "_";
        for (int slot = 0; slot < 2; slot++)
        {
            string file = IndexPath(slot);
            if (!FileExist(file))
                continue;

            DZWCacheSnapshot saved;
            string error;
            if (!JsonFileLoader<DZWCacheSnapshot>.LoadFile(file, saved, error))
                continue;
            if (saved && saved.URL == m_URL && saved.Items && saved.Generation > 0)
            {
                if (!m_Saved || saved.Generation > m_Saved.Generation)
                    m_Saved = saved;
            }
        }
    }

    protected string IndexPath(int generation)
    {
        int slot = generation % 2;
        return m_Base + slot.ToString() + ".json";
    }

    protected string AssetPath(int number, bool texture)
    {
        if (texture)
            return m_Base + number.ToString() + "_ca.paa";
        return m_Base + number.ToString() + ".txt";
    }

    static string Parameter(string path, string name, string value)
    {
        if (path.Contains("?"))
            return path + "&" + name + "=" + value;
        return path + "?" + name + "=" + value;
    }

    bool Begin(string data, string pagePath)
    {
        string reason;
        m_Manifest = new DZWCacheManifest;
        if (!JsonFileLoader<DZWCacheManifest>.LoadData(data, m_Manifest, reason))
            return false;
        if (!m_Manifest || m_Manifest.DZWCache != 1 || !m_Manifest.Files || m_Manifest.Revision(pagePath) == "")
            return false;

        m_Next = new DZWCacheSnapshot;
        m_Next.URL = m_URL;
        m_Next.Generation = 1;
        if (m_Saved)
            m_Next.Generation = m_Saved.Generation + 1;
        return true;
    }

    bool CanRestore()
    {
        return m_Saved && !Offline;
    }

    string VideoRevision(string path)
    {
        if (!m_Manifest)
            return "";

        return m_Manifest.Revision(path);
    }

    void Restore()
    {
        m_TextFiles.Clear();
        Offline = true;
        Hits = 0;
        m_Manifest = null;
        m_Next = new DZWCacheSnapshot;
    }

    // Text and images share URL resolution. A version is always associated
    // with the full, resolved source path, including its original query.
    protected DZWCacheItem SelectItem(string path, bool texture, out string content)
    {
        DZWCacheItem saved;
        if (m_Saved)
            saved = m_Saved.Items.Get(path);
        string version;
        if (m_Manifest)
            version = m_Manifest.Revision(path);
        if (saved && saved.FileID > 0 && (Offline || (version != "" && saved.Revision == version)))
        {
            string file = AssetPath(saved.FileID, texture);
            if (FileExist(file))
            {
                if (texture && saved.Bytes >= 128 && saved.Bytes <= 2097152 && Probe(file))
                    return saved;
                if (!texture && saved.Bytes == 0 && DZWSource.Read(file, content) && saved.Check == content.Hash())
                    return saved;
            }
        }

        m_Changed = true;
        DZWCacheItem fresh = new DZWCacheItem;
        fresh.Revision = version;
        // Allocate a different file for every new revision. Never overwrite
        // a visible texture or a file from the last complete snapshot.
        fresh.FileID = Math.RandomInt(1, 2147483647);
        while (FileExist(AssetPath(fresh.FileID, texture)))
            fresh.FileID = Math.RandomInt(1, 2147483647);
        return fresh;
    }

    bool Probe(string path)
    {
        ImageWidget probe = ImageWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/image.layout", m_Host));
        probe.Show(false);
        bool opened = probe.LoadImageFile(0, path);
        probe.Unlink();
        return opened;
    }

    bool ReadText(string path, out string text)
    {
        DZWCacheItem item = SelectItem(path, false, text);
        m_Next.Items.Set(path, item);
        if (!m_Saved || m_Saved.Items.Get(path) != item)
            return false;

        m_TextFiles.Insert(DZWCacheLease.Acquire(AssetPath(item.FileID, false), true));
        Hits++;
        return true;
    }

    // Keep raw UTF-8 separate. Long strings in a JSON index do not round-trip
    // reliably through DayZ 1.30 and would be rewritten on every change.
    bool StoreText(string path, string data)
    {
        if (!FileExist(DZWRemoteResources.CACHE))
            MakeDirectory(DZWRemoteResources.CACHE);

        DZWCacheItem item = m_Next.Items.Get(path);
        string file = AssetPath(item.FileID, false);
        m_TextFiles.Insert(DZWCacheLease.Acquire(file, false));
        FileHandle handle = OpenFile(file, FileMode.WRITE);
        if (!handle)
            return false;
        FPrint(handle, data);
        CloseFile(handle);
        string check;
        if (!DZWSource.Read(file, check) || check != data)
            return false;
        item.Check = data.Hash();
        return true;
    }

    string ResolveImage(string path, DZWRemoteResources resources)
    {
        string unused;
        DZWCacheItem item = SelectItem(path, true, unused);
        m_Next.Items.Set(path, item);
        string file = AssetPath(item.FileID, true);
        resources.Leases.Insert(DZWCacheLease.Acquire(file, item.Bytes > 0));
        if (item.Bytes > 0)
        {
            Hits++;
            resources.SetSize(file, item.Width, item.Height);
        }
        return file;
    }

    int ImageBytes(string path)
    {
        return m_Next.Items.Get(path).Bytes;
    }

    void StoreImage(string path, DZWRemoteTexture texture)
    {
        DZWCacheItem item = m_Next.Items.Get(path);
        item.Bytes = texture.Bytes;
        item.Width = texture.Width;
        item.Height = texture.Height;
    }

    string Revision(string path)
    {
        return m_Next.Items.Get(path).Revision;
    }

    // Only publish after parsing every dependency and opening all PAA files.
    // Two alternating slots keep the last complete snapshot until the new
    // index is readable. New images remain temporary until this point.
    void Commit(DZWRemoteResources resources)
    {
        if (Offline || (!m_Changed && m_Saved && m_Saved.Items.Count() == m_Next.Items.Count()))
            return;

        string index = IndexPath(m_Next.Generation);
        string reason;
        DZWCacheSnapshot written;
        bool saved = JsonFileLoader<DZWCacheSnapshot>.SaveFile(index, m_Next, reason);
        if (saved)
            saved = JsonFileLoader<DZWCacheSnapshot>.LoadFile(index, written, reason);
        if (!saved || !written || written.URL != m_URL || written.Generation != m_Next.Generation)
        {
            Print("[DZWebView] Cache index could not be saved: " + reason);
            return;
        }

        foreach (DZWCacheLease textFile : m_TextFiles)
            textFile.Keep = true;
        foreach (DZWCacheLease lease : resources.Leases)
            lease.Keep = true;
        if (!m_Saved)
            return;

        DeleteFile(IndexPath(m_Saved.Generation));
        foreach (string key, DZWCacheItem old : m_Saved.Items)
        {
            if (old && old.FileID > 0 && m_Next.Items.Get(key) != old)
                DZWCacheLease.Retire(AssetPath(old.FileID, old.Bytes > 0));
        }
    }
}
