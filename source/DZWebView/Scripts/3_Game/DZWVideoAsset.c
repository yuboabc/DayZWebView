// The Windows player opens profile files, not virtual PBO paths or URLs.
// A document may share one transfer between several video elements.
class DZWVideoBlock
{
    int Version;
    string Revision;
    int Offset;
    int Bytes;
    int Duration;
    int SegmentMs;
    int Part = -1;
    ref array<int> Words;
}

class DZWVideoIndex
{
    string URL;
    string Revision;
    int FileID;
    int Duration;
    int SegmentMs;
    ref array<int> Parts;
}

class DZWVideoPiece
{
    int ID;
    ref DZWCacheLease Lease;

    void DZWVideoPiece(int id, DZWCacheLease lease)
    {
        ID = id;
        Lease = lease;
    }
}

class DZWVideoRequest : RestCallback
{
    DZWVideoAsset Owner;

    protected void ReleaseCallback()
    {
        delete this;
    }

    override void OnSuccess(string data, int dataSize)
    {
        g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(ReleaseCallback);
        if (Owner)
            Owner.Receive(data, dataSize);
    }

    override void OnError(int errorCode)
    {
        g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(ReleaseCallback);
        if (Owner)
            Owner.Fail("Video HTTP error " + errorCode.ToString());
    }

    override void OnTimeout()
    {
        g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(ReleaseCallback);
        if (Owner)
            Owner.Fail("Video request timed out");
    }
}

class DZWVideoAsset : Managed
{
    static const int CHUNK = 131072;

    string Path;
    string Error;
    bool Started;
    bool Ready;
    int Bytes;
    int Received;
    int Duration;
    int SegmentMs;
    int Count;
    int FailedPart = -1;
    string PartError;
    protected int m_Part = -1;
    protected bool m_Ahead;
    protected DZWebVideo m_Requester;
    protected ref map<int, ref DZWVideoPiece> m_Parts = new map<int, ref DZWVideoPiece>;
    protected int m_RangeStart;
    protected int m_RangeEnd;
    protected string m_Source;
    protected string m_Origin;
    protected string m_Revision;
    protected string m_Index;
    protected int m_ID;
    protected ref DZWCacheLease m_File;
    protected ref DZWCacheLease m_Subtitles;
    protected ref DZWVideoRequest m_Request;
    protected ref DZWVideoBlock m_Block;
    protected ref FileSerializer m_Output;
    protected int m_Word;

    void DZWVideoAsset(string source, string origin = "", string revision = "")
    {
        m_Source = source;
        m_Origin = origin;
        m_Revision = revision;
    }

    void ~DZWVideoAsset()
    {
        CloseWriter();
    }

    protected void CloseWriter()
    {
        if (m_Request)
            m_Request.Owner = null;
        m_Request = null;
        if (m_Output && m_Output.IsOpen())
            m_Output.Close();
        m_Output = null;
        m_Block = null;
        if (g_Game)
            g_Game.GetCallQueue(CALL_CATEGORY_GUI).Remove(WriteBlock);
    }

    void Fail(string message)
    {
        if (m_Part >= 0)
        {
            FailedPart = m_Part;
            PartError = message;
            m_Part = -1;
        }
        else
            Error = message;
        CloseWriter();
        m_File = null;
    }

    protected string FilePath(int id)
    {
        return DZWRemoteResources.CACHE + "\\video_" + id.ToString() + ".mp4";
    }

    protected DZWVideoIndex ReadIndex()
    {
        if (!FileExist(m_Index))
            return null;
        DZWVideoIndex saved;
        string reason;
        if (!JsonFileLoader<DZWVideoIndex>.LoadFile(m_Index, saved, reason))
            return null;
        if (!saved || saved.URL != m_Origin + m_Source)
            return null;
        if (saved.FileID > 0)
            return saved;
        if (!saved.Parts || saved.SegmentMs < 2000 || saved.SegmentMs > 30000 || saved.Duration <= saved.SegmentMs)
            return null;
        if (saved.Parts.Count() > 1 + (saved.Duration - 1) / saved.SegmentMs)
            return null;
        return saved;
    }

    protected void NewFile()
    {
        m_ID = Math.RandomInt(1, 2147483647);
        while (FileExist(FilePath(m_ID)))
            m_ID = Math.RandomInt(1, 2147483647);
        Path = FilePath(m_ID);
        m_File = DZWCacheLease.Acquire(Path, false);
    }

    protected void SetTimeline(int duration, int step)
    {
        Duration = duration;
        SegmentMs = step;
        Count = 1 + (duration - 1) / step;
        Ready = true;
    }

    void Start()
    {
        Started = true;
        if (m_Origin == "" && m_Source.IndexOf("$profile:") == 0)
        {
            Path = m_Source;
            Ready = FileExist(Path);
            if (!Ready)
                Fail("Video not found: " + m_Source);
            return;
        }

        if (!FileExist(DZWRemoteResources.CACHE))
            MakeDirectory(DZWRemoteResources.CACHE);

        if (m_Origin != "")
        {
            string url = m_Origin + m_Source;
            m_Index = DZWRemoteResources.CACHE + "\\video_" + m_Origin.Hash().ToString() + "_" + url.Hash().ToString() + ".json";
            DZWVideoIndex cached = ReadIndex();
            if (cached && (m_Revision == "" || cached.Revision == m_Revision))
            {
                if (!cached.FileID)
                {
                    SetTimeline(cached.Duration, cached.SegmentMs);
                    foreach (int number, int id : cached.Parts)
                    {
                        if (id > 0 && FileExist(FilePath(id)))
                            m_Parts.Insert(number, new DZWVideoPiece(id, DZWCacheLease.Acquire(FilePath(id), true)));
                    }
                    return;
                }
                if (FileExist(FilePath(cached.FileID)))
                {
                    Path = FilePath(cached.FileID);
                    m_File = DZWCacheLease.Acquire(Path, true);
                    Ready = true;
                    return;
                }
            }
            if (m_Revision == "")
            {
                Fail("Video unavailable offline");
                return;
            }
            Fetch();
            return;
        }

        // A fresh temporary copy follows this mod revision without stale files.
        NewFile();
        if (!FileExist(m_Source) || !CopyFile(m_Source, Path))
        {
            Fail("Cannot open packaged video: " + m_Source);
            return;
        }
        string captions = m_Source.Substring(0, m_Source.Length() - 4) + ".srt";
        if (FileExist(captions))
        {
            string target = Path.Substring(0, Path.Length() - 4) + ".srt";
            if (CopyFile(captions, target))
                m_Subtitles = DZWCacheLease.Acquire(target, false);
        }
        Ready = true;
    }

    // Only one transfer per URL. A seek takes priority over speculative data.
    string Require(int number, bool ahead, DZWebVideo player)
    {
        DZWVideoPiece piece = m_Parts.Get(number);
        if (piece)
            return piece.Lease.Path;
        if (number == m_Part)
        {
            if (!ahead)
            {
                m_Ahead = false;
                m_Requester = player;
            }
            return "";
        }
        if (number == FailedPart && (ahead || !m_Ahead))
            return "";
        if (m_Revision == "")
        {
            if (!ahead)
            {
                FailedPart = number;
                PartError = "This part of the video is not cached offline";
            }
            return "";
        }
        if (m_Part >= 0)
        {
            if (ahead || (!m_Ahead && m_Requester && m_Requester != player))
                return "";
            CloseWriter();
            m_File = null;
        }
        m_Part = number;
        m_Ahead = ahead;
        m_Requester = player;
        FailedPart = -1;
        Received = 0;
        Bytes = 0;
        Fetch();
        return "";
    }

    float Progress()
    {
        float fraction;
        if (Bytes > 0)
            fraction = 1.0 * Received / Bytes;
        if (!Count)
        {
            if (Ready)
                return 1;
            return fraction;
        }
        if (m_Part < 0)
            fraction = 0;
        return (m_Parts.Count() + fraction) / Count;
    }

    int BufferedUntil(int number)
    {
        // The track is repainted every frame. Scan an existing run only once.
        if (number < m_RangeStart || number > m_RangeEnd)
        {
            m_RangeStart = number;
            m_RangeEnd = number;
        }
        while (m_Parts.Contains(m_RangeEnd))
            m_RangeEnd++;
        if (m_RangeEnd >= Count)
            return Duration;
        return m_RangeEnd * SegmentMs;
    }

    // A successful native load is the commit point. Never index partial files.
    void Accept(int number = -1)
    {
        if (m_Origin == "")
            return;
        DZWCacheLease lease = m_File;
        DZWVideoPiece piece = m_Parts.Get(number);
        if (piece)
            lease = piece.Lease;
        if (!lease || lease.Keep)
            return;
        DZWVideoIndex old = ReadIndex();
        DZWVideoIndex current = new DZWVideoIndex;
        current.URL = m_Origin + m_Source;
        current.Revision = m_Revision;
        int replaced;
        if (piece)
        {
            current.Duration = Duration;
            current.SegmentMs = SegmentMs;
            if (old && old.Revision == m_Revision && old.SegmentMs == SegmentMs && old.Duration == Duration)
                current.Parts = old.Parts;
            else
                current.Parts = new array<int>;
            while (current.Parts.Count() <= number)
                current.Parts.Insert(0);
            replaced = current.Parts[number];
            current.Parts[number] = piece.ID;
        }
        else
            current.FileID = m_ID;
        string reason;
        if (!JsonFileLoader<DZWVideoIndex>.SaveFile(m_Index, current, reason))
            return;
        lease.Keep = true;
        if (replaced > 0)
            DZWCacheLease.Retire(FilePath(replaced));
        if (!old)
            return;
        if (old.FileID > 0)
            DZWCacheLease.Retire(FilePath(old.FileID));
        else if (old.Parts != current.Parts)
        {
            foreach (int id : old.Parts)
            {
                if (id > 0)
                    DZWCacheLease.Retire(FilePath(id));
            }
        }
    }

    protected void Fetch()
    {
        string url = DZWRemoteResources.TransportPath(m_Source);
        url = DZWPageCache.Parameter(url, "__dzw_v", m_Revision);
        url = DZWPageCache.Parameter(url, "__dzw_offset", Received.ToString());
        if (m_Part >= 0)
            url = DZWPageCache.Parameter(url, "__dzw_part", m_Part.ToString());
        else if (!Received)
            url = DZWPageCache.Parameter(url, "__dzw_stream", "1");
        RestContext context = GetRestApi().GetRestContext(m_Origin);
        m_Request = new DZWVideoRequest;
        m_Request.Owner = this;
        if (!context || context.GET(m_Request, url) >= ERestResultState.EREST_ERROR)
            Fail("Cannot start video request");
    }

    void Receive(string data, int dataSize)
    {
        m_Request = null;
        string reason;
        m_Block = new DZWVideoBlock;
        if (dataSize > 524288 || !JsonFileLoader<DZWVideoBlock>.LoadData(data, m_Block, reason))
        {
            Fail("Invalid video response");
            return;
        }
        if (!m_Block || m_Block.Revision != m_Revision)
        {
            Fail("Invalid video revision");
            return;
        }
        if (m_Block.Version == 2 && m_Part < 0 && !Received)
        {
            if (m_Block.SegmentMs < 2000 || m_Block.SegmentMs > 30000 || m_Block.Duration <= m_Block.SegmentMs)
            {
                Fail("Invalid video timeline");
                return;
            }
            SetTimeline(m_Block.Duration, m_Block.SegmentMs);
            m_Block = null;
            return;
        }
        bool match = m_Block.Version == 1 && m_Part < 0;
        if (m_Part >= 0)
            match = m_Block.Version == 2 && m_Block.Part == m_Part;
        if (!match || !m_Block.Words || m_Block.Offset != Received || m_Block.Bytes < 12 || (Received > 0 && m_Block.Bytes != Bytes))
        {
            Fail("Invalid video chunk or revision");
            return;
        }
        Bytes = m_Block.Bytes;
        int size = Math.Min(CHUNK, Bytes - Received);
        if (m_Block.Words.Count() != (size + 3) / 4 || (Received == 0 && m_Block.Words[1] != 0x70797466))
        {
            Fail("Expected an MP4 file with an ftyp header");
            return;
        }
        if (!Received)
        {
            NewFile();
            m_Output = new FileSerializer;
            if (!m_Output.Open(Path, FileMode.WRITE))
            {
                Fail("Cannot create video cache");
                return;
            }
        }
        m_Word = 0;
        g_Game.GetCallQueue(CALL_CATEGORY_GUI).Call(WriteBlock);
    }

    protected void WriteBlock()
    {
        int count = m_Block.Words.Count();
        int end = Math.Min(count, m_Word + 8192);
        while (m_Word < end)
        {
            int word = m_Block.Words[m_Word];
            if (!m_Output.Write(word))
            {
                Fail("Cannot write video cache");
                return;
            }
            m_Word++;
        }
        if (m_Word < count)
        {
            g_Game.GetCallQueue(CALL_CATEGORY_GUI).CallLater(WriteBlock, 1, false);
            return;
        }
        m_Block = null;
        Received += Math.Min(CHUNK, Bytes - Received);
        if (Received < Bytes)
        {
            Fetch();
            return;
        }
        m_Output.Close();
        m_Output = null;
        if (m_Part >= 0)
        {
            m_Parts.Insert(m_Part, new DZWVideoPiece(m_ID, m_File));
            m_File = null;
            m_Part = -1;
        }
        else
            Ready = true;
    }
}
