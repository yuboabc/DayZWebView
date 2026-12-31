// A document has no stack until it mounts a fixed element or an explicit
// foreground z-index. Entries are owned by their visuals, not by this index.
class DZWLayerStack
{
    protected ref array<DZWLayer> m_Entries = new array<DZWLayer>;
    bool Dirty;

    void Add(DZWLayer layer)
    {
        int pos = m_Entries.Count();
        while (pos > 0)
        {
            DZWLayer prev = m_Entries[pos - 1];
            if (prev.Fixed == layer.Fixed)
            {
                if (prev.Order <= layer.Order)
                    break;
            }
            else if (!prev.Fixed)
                break;
            pos--;
        }
        if (pos == m_Entries.Count())
            m_Entries.Insert(layer);
        else
            m_Entries.InsertAt(layer, pos);
        Dirty = true;
    }

    void Remove(DZWLayer layer)
    {
        m_Entries.RemoveOrdered(m_Entries.Find(layer));
        Dirty = true;
    }

    bool Raise(DZWLayer layer)
    {
        int pos = m_Entries.Find(layer);
        if (pos + 1 == m_Entries.Count() || m_Entries[pos + 1].Order != layer.Order)
            return false;

        m_Entries.RemoveOrdered(pos);
        Add(layer);
        Apply();
        return true;
    }

    // DayZ 1.30 projects models and maps after priorities 0..99 and
    // 100..199. Keep the front native window separate from those behind
    // it. Menus above it must also cover the projected image.
    void Apply(bool immediate = false)
    {
        if (!Dirty)
            return;
        Dirty = false;
        int tail = m_Entries.Count() - 1;
        int last = tail;
        while (last >= 0)
        {
            DZWLayer candidate = m_Entries[last];
            if (!candidate.Fixed && candidate.Order < DZWLayer.FOREGROUND)
            {
                last = -1;
                break;
            }
            if (candidate.Projects && candidate.Order >= 0)
                break;
            last--;
        }

        int lower = -1;
        if (last > 0 && m_Entries[last].Fixed)
        {
            for (int i = last - 1; i >= 0 && m_Entries[i].Fixed; i--)
            {
                if (m_Entries[i].Projects && m_Entries[i].Order >= 0)
                {
                    lower = i;
                    break;
                }
            }
        }

        int rank = DZWLayer.FIRST_INDEXED - 1;
        bool compact = last >= 0 || (tail >= 0 && m_Entries[tail].Fixed);
        DZWLayer previous;
        foreach (int index, DZWLayer layer : m_Entries)
        {
            if (layer.Order < 0)
                continue;
            // Reserving both native passes also compresses ordinary content
            // into 4..99. Remap the whole range together so e.g. z:99 can
            // never jump in front of z:100 when a second window opens.
            if (!compact || (lower < 0 && !layer.Fixed && layer.Order < DZWLayer.FOREGROUND))
                rank = layer.Order;
            else if (index > last && rank < 2 * DZWLayer.FOREGROUND)
                rank = 2 * DZWLayer.FOREGROUND;
            else if (index > lower && rank < DZWLayer.FOREGROUND)
                rank = DZWLayer.FOREGROUND;
            else if (layer.Fixed || !previous || previous.Order != layer.Order)
                rank++;
            if (index <= lower && rank >= DZWLayer.FOREGROUND)
                rank = DZWLayer.FOREGROUND - 1;
            else if (index <= last && rank >= 2 * DZWLayer.FOREGROUND)
                rank = 2 * DZWLayer.FOREGROUND - 1;
            previous = layer;
            int old = layer.Frame.GetSort();
            if (old != rank)
            {
                layer.Frame.SetSort(rank, immediate);
#ifndef SERVER
                if (layer.Projects && (old < DZWLayer.FOREGROUND) != (rank < DZWLayer.FOREGROUND))
                    layer.Node.Visual.SyncProjection(layer.Node, true);
#endif
            }
        }
    }
}

class DZWLayer
{
    static const int FIRST_INDEXED = 4; // Content, sticky and scroll track use 0..3.
    static const int POPUP = 5000;
    static const int FOREGROUND = 100;
    Widget Frame;
    DZWNode Node;
    DZWLayerStack Stack;
    int Order;
    bool Fixed;
    bool Projects;
    bool Placed;
    bool Constrain;
    float X;
    float Y;

    // Look up unshadowed presets on demand. No per-document variable table.
    static string Preset(string key)
    {
        switch (key)
        {
            case "--dzw-layer-background": return "0";
            case "--dzw-layer-content": return "100";
            case "--dzw-layer-navigation": return "1000";
            case "--dzw-layer-popup": return POPUP.ToString();
            case "--dzw-layer-backdrop": return "6000";
            case "--dzw-layer-dialog": return "7000";
            case "--dzw-layer-dropdown": return "8000";
            case "--dzw-layer-context-menu": return "9000";
            case "--dzw-layer-tooltip": return "10000";
        }
        return "";
    }

    // DayZ skips the native 3D/map pass under a foreground ancestor unless
    // the preview itself also participates in the foreground pass.
    static void SyncNative(Widget control, int normal)
    {
        Widget owner = control.GetParent();
        while (owner)
        {
            if (owner.GetSort() >= FOREGROUND)
            {
                normal += FOREGROUND;
                break;
            }
            owner = owner.GetParent();
        }
        if (control.GetSort() != normal)
            control.SetSort(normal, false);
    }

    void DZWLayer(DZWNode node)
    {
        Node = node;
        Frame = node.Visual.Frame;
    }

    void Detach()
    {
        if (Stack)
        {
            Stack.Remove(this);
            Stack = null;
        }
    }

    void Bind(DZWDocument page, DZWNode node)
    {
        DZWStyle style = node.Style;
        if (Stack && (Fixed != style.Fixed || Order != style.Sort))
            Detach();
        if (!Stack)
        {
            if (!page.Layers)
                page.Layers = new DZWLayerStack;
            Stack = page.Layers;
            Order = style.Sort;
            Fixed = style.Fixed;
            if (Order < 0)
                Frame.SetSort(Order, false);
            else if ((Fixed || Order >= FOREGROUND) && Frame.GetSort() < FOREGROUND)
                Frame.SetSort(FOREGROUND, false);
            Stack.Add(this);
        }
        if (Projects != node.Projects)
        {
            Projects = node.Projects;
            Stack.Dirty = true;
        }
    }

    // Removing a DOM ancestor or recycling a list row does not unlink a
    // lifted descendant. Reparenting to normal flow disarms this cleanup.
    void ~DZWLayer()
    {
        Detach();
        if (Fixed && Frame)
            Frame.Unlink();
    }
}
