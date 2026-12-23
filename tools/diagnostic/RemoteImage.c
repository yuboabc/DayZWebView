// Native file/texture experiment. Never shipped in the mod.
class DZWTransportProbe
{
    int Version;
    int Bytes;
    int Width;
    int Height;
    ref array<int> Words = new array<int>;
}

class DZWTextureRequest : RestCallback
{
    string Path;
    ImageWidget Picture;

    override void OnFileCreated(string fileName, int dataSize)
    {
        PrintFormat("[DZWNET] file callback name=%1 expected=%2 size=%3 exists=%4", fileName, Path, dataSize, FileExist(Path));
        if (FileExist(Path))
        {
            bool loaded = Picture.LoadImageFile(0, Path, true);
            int sx, sy;
            if (loaded)
            {
                Picture.SetImage(0);
                Picture.GetImageSize(0, sx, sy);
            }
            PrintFormat("[DZWNET] texture path=%1 success=%2 dims=%3x%4",Path,loaded,sx,sy);
        }
    }

    override void OnSuccess(string data, int dataSize)
    {
        PrintFormat("[DZWNET] text callback path=%1 bytes=%2 length=%3",Path,dataSize,data.Length());
        DZWTransportProbe payload = new DZWTransportProbe;
        string reason;
        if (!JsonFileLoader<DZWTransportProbe>.LoadData(data, payload, reason))
        {
            Print("[DZWNET] Bad texture " + reason);
            return;
        }
        FileSerializer file = new FileSerializer;
        if (!file.Open(Path, FileMode.WRITE))
        {
            Print("[DZWNET] cannot open " + Path);
            return;
        }
        foreach (int word : payload.Words)
        {
            if (!file.Write(word))
            {
                Print("[DZWNET] Write failed");
                break;
            }
        }
        file.Close();
        PrintFormat("[DZWNET] wrote %1 words to %2",payload.Words.Count(), Path);
        OnFileCreated(Path, payload.Words.Count() * 4);
    }

    override void OnError(int errorCode)
    {
        PrintFormat("[DZWNET] http error=%1 path=%2",errorCode,Path);
    }

    override void OnTimeout()
    {
        Print("[DZWNET] timeout " + Path);
    }
}

class DZWImageMission : MissionGameplay
{
    protected Widget m_Root;
    protected Widget m_Host;
    protected ref array<ref DZWTextureRequest> m_Pending = new array<ref DZWTextureRequest>;

    override void OnInit()
    {
        super.OnInit();
        g_Game.GetWorld().SetDate(2026, 7, 1, 11, 0);
        vector pos = "4492 0 10216";
        pos[1] = g_Game.SurfaceY(pos[0], pos[2]) + 0.06;
        PlayerBase player = PlayerBase.Cast(g_Game.CreatePlayer(null, "SurvivorM_Mirek", pos, 0, "NONE"));
        g_Game.SelectPlayer(null, player);
        player.SetAllowDamage(false);
        g_Game.GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(Begin, 4000, false);
        g_Game.GetCallQueue(CALL_CATEGORY_SYSTEM).CallLater(Watch, 500, true);
    }

    void Begin()
    {
        int width, height;
        GetScreenSize(width, height);
        PrintFormat("[DZWNET] viewport=%1x%2", width, height);
        if (width != 1920 || height != 1080)
        {
            g_Game.RequestExit(1);
            return;
        }
        GetHud().ShowHudUI(false);
        GetHud().ShowQuickbarUI(false);
        m_Root = g_Game.GetWorkspace().CreateWidgets("DZWebViewDemo/gui/radio.layout");
        m_Host = m_Root.FindAnyWidget("RadioHost");
        RestApi api = GetRestApi();
        if (!api)
            api = CreateRestApi();
        RestContext context = api.GetRestContext("http://127.0.0.1:18647/");
        MakeDirectory("$profile:DZWImages");
        array<string> paths = {"compass_ca.paa", "lookout_co.paa"};
        foreach (int slot, string name : paths)
        {
            DZWTextureRequest cb = new DZWTextureRequest;
            m_Pending.Insert(cb);
            cb.Path = "$profile:DZWImages\\" + name;
            cb.Picture = ImageWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/image.layout", m_Host));
            cb.Picture.SetPos(390 + slot * 540, 300);
            cb.Picture.SetSize(420, 420);
            if (FileExist(cb.Path))
            {
                Print("[DZWNET] local control, no HTTP " + cb.Path);
                cb.OnFileCreated(cb.Path, -1);
                continue;
            }
            int status = context.GET(cb, "gui/shared/images/" + name + ".dzw.json");
            PrintFormat("[DZWNET] transfer=%1 path=%2", status, cb.Path);
        }
    }

    void Watch()
    {
        if (FileExist("$profile:quit.txt"))
            g_Game.RequestExit(0);
    }
}

Mission CreateCustomMission(string path)
{
    return new DZWImageMission;
}
