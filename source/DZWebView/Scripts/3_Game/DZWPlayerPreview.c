#ifndef SERVER
// PlayerPreviewWidget manages its own display model. The source is always
// an existing player and must never be deleted when the preview goes away.
class DZWPlayerPreview
{
    static const float MIN_ZOOM = 0.62;
    static const float MAX_ZOOM = 3;
    protected Widget m_Clip;
    protected DayZPlayer m_Player;
    protected ref array<EntityAI> m_Equipment = new array<EntityAI>;
    PlayerPreviewWidget Preview;

    void DZWPlayerPreview(Widget clip)
    {
        m_Clip = clip;
        m_Clip.SetFlags(WidgetFlags.CLIPCHILDREN | WidgetFlags.IGNOREPOINTER, false);
    }

    void Clear()
    {
        if (Preview)
            Preview.Unlink();

        Preview = null;
        m_Player = null;
        m_Equipment.Clear();
    }

    protected DayZPlayer Source(DZWNode node)
    {
        string source = node.Attr.Get("data-player");
        if (source == "" || source == "self")
            return g_Game.GetPlayer();
        if (source == "bound")
            return node.PreviewPlayer;
        return null;
    }

    // Check identities as well as counts so a same-slot swap is visible.
    protected bool EquipmentChanged()
    {
        GameInventory inventory = m_Player.GetInventory();
        int count = inventory.AttachmentCount();
        bool changed = m_Equipment.Count() != count;
        if (changed)
            m_Equipment.Resize(count);

        for (int i = 0; i < count; i++)
        {
            EntityAI gear = inventory.GetAttachmentFromIndex(i);
            if (m_Equipment[i] != gear)
            {
                m_Equipment[i] = gear;
                changed = true;
            }
        }

        return changed;
    }

    // Called by the page's GUI tick as well as paint. A local page can open
    // before the player exists and stay open across a respawn.
    void Sync(DZWNode node, bool refresh = false)
    {
        if (!m_Clip || !m_Clip.IsVisibleHierarchy())
            return;

        DayZPlayer player = Source(node);
        if (!player)
        {
            if (Preview)
                Clear();
            return;
        }

        bool initial = !Preview || m_Player != player;
        if (initial)
        {
            if (!Preview)
                Preview = PlayerPreviewWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/player.layout", m_Clip));
            if (!Preview)
                return;

            DZWLayer.SyncNative(Preview, 1);
            m_Player = player;
            Preview.SetPlayer(player);
        }

        if (EquipmentChanged())
            refresh = true;
        if (refresh && !initial)
            Preview.Refresh();
        Preview.UpdateItemInHands(m_Player.GetEntityInHands());
        if (initial || refresh)
        {
            Preview.SetModelPosition(Vector(0, 0, 0.605));
            ApplyView(node);
        }
    }

    static bool Interactive(DZWNode node)
    {
        return node && node.Visual && node.Visual.PlayerView && node.Visual.PlayerView.Preview && !node.Disabled && node.Attr.Get("data-interactive") == "true";
    }

    static float Zoom(DZWNode node)
    {
        if (!node.Attr.Contains("data-zoom"))
            return 1;
        return Math.Clamp(node.Attr.Get("data-zoom").ToFloat(), MIN_ZOOM, MAX_ZOOM);
    }

    protected void ApplyView(DZWNode node)
    {
        float zoom = Zoom(node);
        Preview.SetSize(zoom, zoom);
        Preview.SetModelOrientation(Vector(0, node.Attr.Get("data-yaw").ToFloat(), 0));
    }

    void Paint(DZWNode node, DZWPaint pose)
    {
        pose.PlacePreview(m_Clip, node.Box);
        if (Preview && m_Player && m_Player == Source(node))
            ApplyView(node);
        else
            Sync(node);
    }
}
#endif
