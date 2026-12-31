#ifndef SERVER
// The visual owns the local entity. Its parent frame owns the widget.
class DZWItemPreview
{
    protected ItemPreviewWidget m_Widget;
    protected EntityAI m_Item;
    protected string m_Kind;

    void DZWItemPreview(Widget parent)
    {
        m_Widget = ItemPreviewWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/item.layout", parent));
    }

    void ~DZWItemPreview()
    {
        Clear();
    }

    void SyncLayer()
    {
        if (m_Widget)
            DZWLayer.SyncNative(m_Widget, 2);
    }

    void Clear()
    {
        if (m_Widget && m_Item)
            m_Widget.SetItem(null);
        if (m_Item && g_Game)
            g_Game.ObjectDelete(m_Item);

        m_Item = null;
        m_Kind = "";
    }

    void Paint(DZWNode node, DZWPaint pose)
    {
        if (!m_Widget)
            return;

        string kind = node.Attr.Get("data-item");
        if (kind != m_Kind)
        {
            Clear();
            m_Kind = kind;
            if (kind == "")
                return;

            if (!g_Game.ConfigIsExisting("CfgVehicles " + kind) && !g_Game.ConfigIsExisting("CfgWeapons " + kind) && !g_Game.ConfigIsExisting("CfgMagazines " + kind))
                return;

            int flags = ECE_LOCAL | ECE_KEEPHEIGHT | ECE_NOLIFETIME | ECE_NOPERSISTENCY_WORLD | ECE_NOPERSISTENCY_CHAR;
            Object created = g_Game.CreateObjectEx(kind, vector.Zero, flags);
            m_Item = EntityAI.Cast(created);
            if (!m_Item)
            {
                if (created)
                    g_Game.ObjectDelete(created);
                return;
            }

            m_Item.DisableSimulation(true);
            m_Widget.SetItem(m_Item);
            m_Widget.SetView(m_Item.GetViewIndex());
        }

        if (!m_Item)
            return;

        pose.PlacePreview(m_Widget, node.Box);
        m_Widget.SetModelOrientation(Vector(0, node.Attr.Get("data-yaw").ToFloat(), 0));
    }
}
#endif
