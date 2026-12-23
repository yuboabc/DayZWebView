// One document at a time per view. The old page stays live until every
// dependency has been fetched, parsed and (for textures) opened by DayZ.
class DZWRemoteTexture
{
    // Little-endian 32-bit words, zero padded at the end of the PAA.
    int Version;
    int Bytes;
    int Width;
    int Height;
    ref array<int> Words;
}

// The native REST layer retains its callbacks in DayZ 1.30. Keep the
// response in the document and retire only this callback on the GUI queue,
// after the native call returns. A cancelled transfer can still finish.
class DZWAssetRequest : RestCallback
{
    DZWPageRequest Parent;
    string Path;
    bool Texture;
    bool Document;

    protected void ReleaseCallback()
    {
        delete this;
    }

    override void OnSuccess(string data, int dataSize)
    {
        g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(ReleaseCallback);
        if (!Parent)
            return;
        if ((Texture && dataSize > 6291456) || (!Texture && dataSize > 1048576))
            Parent.ResourceFailed(Path, "Response exceeds resource limit");
        else
            Parent.ResourceReady(Path, data, Document);
    }

    override void OnError(int errorCode)
    {
        g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(ReleaseCallback);
        if (Parent)
            Parent.ResourceFailed(Path, "REST error " + errorCode.ToString());
    }

    override void OnTimeout()
    {
        g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(ReleaseCallback);
        if (Parent)
            Parent.ResourceFailed(Path, "REST timeout");
    }
}

// Consume responses in document order, regardless of completion order.
// One texture writer runs while up to four resources are pending or ready.
class DZWPageRequest
{
    DZWebView Owner;
    ref DZWLoading Loading;
    ref DZWDocument Page;
    protected RestContext m_Context;
    protected map<string, string> m_Data;
    protected ref map<string, string> m_Text = new map<string, string>;
    protected ref DZWRemoteTexture m_Texture;
    protected ref FileSerializer m_File;
    protected int m_Offset;
    protected int m_Link;
    protected int m_Image;
    protected int m_TotalBytes;
    protected string m_Path;
    protected string m_PagePath;
    protected bool m_Queued;
    protected int m_Next;
    protected ref map<string, ref DZWAssetRequest> m_Window = new map<string, ref DZWAssetRequest>;

    bool Start(DZWebView view, string origin, string path, map<string, string> data)
    {
        Owner = view;
        m_Data = data;
        Page = new DZWDocument;
        Page.Remote = new DZWRemoteResources;
        Page.Remote.Origin = origin;
        RestApi api = GetRestApi();
        if (!api)
            api = CreateRestApi();
        if (api)
            m_Context = api.GetRestContext(origin);

        m_Path = path;
        m_PagePath = path;
        return m_Context && Fetch(path, false, true);
    }

    protected bool Fetch(string path, bool texture, bool document = false)
    {
        DZWAssetRequest request = new DZWAssetRequest;
        request.Path = path;
        request.Parent = this;
        request.Texture = texture;
        request.Document = document;
        m_Window.Set(path, request);
        return m_Context.GET(request, path) < ERestResultState.EREST_ERROR;
    }

    void ResourceFailed(string path, string reason)
    {
        if (Owner)
            Owner.FinishRequest(this, path + ": " + reason);
    }

    void ResourceReady(string path, string data, bool document)
    {
        if (data.IndexOf("﻿") == 0)
            data = DZWSource.Slice(data, 3, data.Length() - 3);
        if (document)
        {
            m_Window.Remove(path);
            if (data == "")
            {
                Fail("Empty HTTP response");
                return;
            }
            DZWHTMLParser parser = new DZWHTMLParser;
            if (!parser.Parse(Page, data, "", m_Data, true, DZWRemoteResources.FolderOf(path)))
            {
                Fail(Page.Error);
                return;
            }
        }
        else
            m_Text.Set(path, data);

        if (m_Queued || m_File)
            return;

        m_Queued = true;
        g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(Advance);
    }

    protected bool Prefetch(bool textures)
    {
        int count = Page.Remote.Links.Count();
        if (textures)
            count = Page.Remote.Images.Count();
        while (m_Next < count && m_Window.Count() < 4)
        {
            string path;
            if (textures)
                path = DZWRemoteResources.TransportPath(Page.Remote.Images[m_Next]);
            else
                path = Page.Remote.Links[m_Next].Path;
            m_Next++;
            if (path == "" || m_Window.Contains(path) || (!textures && m_Text.Contains(path)))
                continue;

            if (!Fetch(path, textures))
            {
                ResourceFailed(path, "Cannot start resource request");
                return false;
            }
        }
        return true;
    }

    void Cancel()
    {
        Owner = null;
        Loading = null;
        foreach (string path, DZWAssetRequest resource : m_Window)
        {
            if (resource)
                resource.Parent = null;
        }

        m_Window.Clear();
        if (g_Game)
        {
            g_Game.GetCallQueue(CALL_CATEGORY_GUI).Remove(Advance);
            g_Game.GetCallQueue(CALL_CATEGORY_GUI).Remove(WriteChunk);
        }
        if (m_File && m_File.IsOpen())
            m_File.Close();

        m_File = null;
        m_Texture = null;
        Page = null;
    }

    protected void Fail(string reason)
    {
        if (Owner)
            Owner.FinishRequest(this, m_Path + ": " + reason);
    }

    protected void BeginTexture(string data)
    {
        // Native REST FILE is deprecated in DayZ 1.30. GET carries texture
        // words in JSON, avoiding binary NULs in Enforce strings.
        string reason;
        m_Texture = new DZWRemoteTexture;
        if (!JsonFileLoader<DZWRemoteTexture>.LoadData(data, m_Texture, reason))
        {
            Fail("Invalid texture transport");
            return;
        }
        if (!m_Texture || m_Texture.Version != 1 || !m_Texture.Words || m_Texture.Bytes < 128 || m_Texture.Bytes > 2097152 || m_Texture.Words.Count() != (m_Texture.Bytes + 3) / 4)
        {
            Fail("Invalid PAA length or version");
            return;
        }
        int magic = m_Texture.Words[0];
        if (magic != 0x4747ff01 && magic != 0x4747ff05)
        {
            Fail("Expected a DXT1 or DXT5 PAA");
            return;
        }
        m_TotalBytes += m_Texture.Bytes;
        if (m_TotalBytes > 8388608)
        {
            Fail("Page textures exceed 8 MiB");
            return;
        }

        m_File = new FileSerializer;
        string cachePath = Page.Remote.Files.Get(Page.Remote.Images[m_Image]);
        if (!m_File.Open(cachePath, FileMode.WRITE))
        {
            Fail("Cannot write texture cache");
            return;
        }

        m_Offset = 0;
        g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(WriteChunk);
    }

    protected void WriteChunk()
    {
        int count = m_Texture.Words.Count();
        int end = Math.Min(count, m_Offset + 4096);
        while (m_Offset < end)
        {
            int word = m_Texture.Words[m_Offset];
            if (!m_File.Write(word))
            {
                Fail("Cannot write texture");
                return;
            }
            m_Offset++;
        }
        if (m_Offset < count)
        {
            g_Game.GetCallQueue(CALL_CATEGORY_GUI).CallLater(WriteChunk, 1, false);
            return;
        }

        m_File.Close();
        m_File = null;
        string cachePath = Page.Remote.Files.Get(Page.Remote.Images[m_Image]);
        if (m_Texture.Width > 0 && m_Texture.Height > 0 && m_Texture.Width <= 16384 && m_Texture.Height <= 16384)
        {
            DZWImageSize size = new DZWImageSize;
            size.Width = m_Texture.Width;
            size.Height = m_Texture.Height;
            Page.Remote.Sizes.Set(cachePath, size);
        }
        m_Texture = null;
        ImageWidget probe = ImageWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/image.layout", Owner.GetRoot()));
        probe.Show(false);
        bool loaded = probe.LoadImageFile(0, cachePath);
        probe.Unlink();
        if (!loaded)
        {
            Fail("DayZ cannot open the downloaded PAA");
            return;
        }
        m_Image++;
        Advance();
    }

    protected void Advance()
    {
        m_Queued = false;
        if (!Owner || m_File)
            return;

        // Interleave external sheets with <style> in source order. A repeated
        // link participates in the cascade again without a second GET.
        while (m_Link < Page.Remote.Links.Count())
        {
            DZWRemoteLink link = Page.Remote.Links[m_Link];
            string source = link.InlineCSS;
            m_Path = m_PagePath;
            Page.Sheet.Folder = Page.Folder;
            if (link.Path != "")
            {
                if (!m_Text.Contains(link.Path))
                {
                    Prefetch(false);
                    return;
                }
                m_Window.Remove(link.Path);
                m_Path = link.Path;
                source = m_Text.Get(link.Path);
                Page.Sheet.Folder = DZWRemoteResources.FolderOf(link.Path);
            }

            if (link.Actions)
            {
                string reason;
                if (!Page.Remote.Rules.Parse(source, Page, reason))
                {
                    Fail(reason);
                    return;
                }
            }
            else if (!Page.Sheet.Parse(source))
            {
                Fail(Page.Sheet.Error);
                return;
            }
            m_Link++;
        }

        Page.Sheet.Folder = Page.Folder;
        if (!Page.Remote.Sealed)
        {
            Page.Remote.Sealed = true;
            m_Text.Clear();
            m_Next = 0;
            if (Page.Remote.Images.Count() > 0)
            {
                Page.BindRemote(m_Data);
                Loading.Preview(Page);
            }
        }
        if (m_Image < Page.Remote.Images.Count())
        {
            if (m_Image == 0 && !FileExist(DZWRemoteResources.CACHE))
                MakeDirectory(DZWRemoteResources.CACHE);

            string path = DZWRemoteResources.TransportPath(Page.Remote.Images[m_Image]);
            if (!Prefetch(true))
                return;
            if (m_Text.Contains(path))
            {
                m_Path = path;
                m_Window.Remove(path);
                string body = m_Text.Get(path);
                m_Text.Remove(path);
                BeginTexture(body);
            }
            return;
        }

        Owner.FinishRequest(this, "");
    }
}
