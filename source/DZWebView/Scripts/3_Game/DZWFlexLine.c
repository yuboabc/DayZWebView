class DZWFlexItem
{
    DZWNode Node;
    string Align;
    float Base;
    float Size;
    float Min;
    float Max;
    float Before;
    float After;
    float CrossBefore;
    float CrossAfter;
    float CrossSize;
    bool AutoBefore;
    bool AutoAfter;
    bool AutoCrossBefore;
    bool AutoCrossAfter;
    bool Frozen;
    bool Measured;
    bool Stretch;

    void DZWFlexItem(DZWNode node, bool column, string align)
    {
        Node = node;
        Align = node.Style.Values.Get("align-self");
        if (Align == "" || Align == "auto")
            Align = align;

        DZWBox b = node.Box;
        map<string, string> v = node.Style.Values;
        if (column)
        {
            Min = b.MinH;
            Max = b.MaxH;
            Before = b.MT;
            After = b.MB;
            CrossBefore = b.ML;
            CrossAfter = b.MR;
            AutoBefore = v.Get("margin-top") == "auto";
            AutoAfter = v.Get("margin-bottom") == "auto";
            AutoCrossBefore = v.Get("margin-left") == "auto";
            AutoCrossAfter = v.Get("margin-right") == "auto";
            Stretch = b.Width < 0;
        }
        else
        {
            Min = b.MinW;
            Max = b.MaxW;
            Before = b.ML;
            After = b.MR;
            CrossBefore = b.MT;
            CrossAfter = b.MB;
            AutoBefore = v.Get("margin-left") == "auto";
            AutoAfter = v.Get("margin-right") == "auto";
            AutoCrossBefore = v.Get("margin-top") == "auto";
            AutoCrossAfter = v.Get("margin-bottom") == "auto";
            Stretch = b.Height < 0;
        }

        Stretch = Stretch && Align == "stretch" && !AutoCrossBefore && !AutoCrossAfter;
    }

    float Factor(bool growing)
    {
        if (growing)
            return Node.Style.Grow;

        return Node.Style.Shrink * Base;
    }
}

class DZWFlexLine
{
    ref array<ref DZWFlexItem> Items = new array<ref DZWFlexItem>;
    float Used;
    float Cross;
    float Start;
    float Gap;

    static void Spacing(string alignment, float free, int count, out float offset, out float extra)
    {
        offset = 0;
        extra = 0;
        if (free <= 0 || count < 1)
            return;

        switch (alignment)
        {
            case "center":
                offset = free * 0.5;
                break;
            case "end":
            case "flex-end":
                offset = free;
                break;
            case "space-between":
                if (count > 1)
                    extra = free / (count - 1);
                break;
            case "space-around":
                extra = free / count;
                offset = extra * 0.5;
                break;
            case "space-evenly":
                extra = free / (count + 1);
                offset = extra;
                break;
        }
    }

    void Distribute(float available, float gap, string justify)
    {
        Gap = gap;
        if (available < 0)
            return;

        float free = available - Used;
        bool growing = free > 0;
        // Freeze clamped items, then share the remainder among flexible items.
        float remaining = free;
        bool repeat = true;
        while (repeat)
        {
            repeat = false;
            float weight = 0;
            foreach (DZWFlexItem active : Items)
            {
                if (!active.Frozen)
                    weight += active.Factor(growing);
            }

            if (weight <= 0)
                break;

            float perUnit = remaining / weight;
            foreach (DZWFlexItem item : Items)
            {
                if (item.Frozen)
                    continue;

                float desired = item.Base + perUnit * item.Factor(growing);
                item.Size = Math.Clamp(desired, item.Min, item.Max);
                if (item.Size != desired)
                {
                    item.Frozen = true;
                    remaining -= item.Size - item.Base;
                    repeat = true;
                }
            }
        }

        int autos = 0;
        foreach (DZWFlexItem sized : Items)
        {
            Used += sized.Size - sized.Base;
            if (sized.AutoBefore)
                autos++;
            if (sized.AutoAfter)
                autos++;
        }

        free = Math.Max(0, available - Used);
        if (autos > 0)
        {
            foreach (DZWFlexItem spaced : Items)
            {
                if (spaced.AutoBefore)
                    spaced.Before = free / autos;
                if (spaced.AutoAfter)
                    spaced.After = free / autos;
            }
        }
        else
        {
            float extra;
            Spacing(justify, free, Items.Count(), Start, extra);
            Gap += extra;
        }
    }
}
