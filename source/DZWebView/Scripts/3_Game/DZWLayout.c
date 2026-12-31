class DZWLayout
{
    bool Preview;
    ref DZWUnits Units = new DZWUnits;
    protected ref DZWMeasure m_Text;
    protected Widget m_Viewport;
    protected ImageWidget m_ImageProbe;

    void DZWLayout(Widget viewport)
    {
        m_Text = new DZWMeasure(viewport);
        m_Viewport = viewport;
    }

    void Reflow(DZWDocument document, float width, float height, bool resized)
    {
        Units.Width = width;
        Units.Height = height;
        if (resized)
        {
            Units.RootSize = 16;
            // SetTextExactSize is relative to DayZ's 1080-line reference UI,
            // while the CSS boxes and GetTextSize are in physical pixels.
            int screenW;
            int screenH;
            GetScreenSize(screenW, screenH);
            Units.TextScale = 1080.0 / screenH;
        }

        document.Sheet.Resolve(document.Root, Units, resized);
        document.Root.Box.Resolve(document.Root, Units, width, height);
        Arrange(document.Root, width, height);
        if (document.Sheet.HasSticky)
            PinHeaders(document.Root, document.Root, 0);
    }

    // An ancestor scrolls its descendants in a single frame. A sticky header
    // moves back by the scrolled distance until its containing block ends.
    protected void PinHeaders(DZWNode parent, DZWNode scroller, float y)
    {
        DZWBox container = parent.Box;
        if (container.StickyItems)
            container.StickyItems.Clear();

        if (parent.Style.Scroll)
        {
            scroller = parent;
            y = 0;
        }

        foreach (DZWNode child : parent.Boxes)
        {
            if (child.Style.Display == "none")
                continue;

            DZWBox b = child.Box;
            float start = y + b.Y;
            float shift = 0;
            if (child.Style.Values.Get("position") == "sticky" && child.Style.Values.Contains("top"))
            {
                DZWBox scroll = scroller.Box;
                if (!scroll.StickyItems)
                    scroll.StickyItems = new array<DZWNode>;

                scroll.StickyItems.Insert(child);
                float offset = Units.Pixels(child.Style.Values.Get("top"), scroll.InnerH(), child.Style.Font);
                b.StickyStart = start - offset;
                float space = container.InnerH();
                if (parent == scroller)
                    space = container.ContentH;

                b.StickyTravel = Math.Max(0, space - b.Y - b.H - b.MB);
                shift = Math.Clamp(Math.Min(scroll.ScrollY, scroll.ScrollMax) - b.StickyStart, 0, b.StickyTravel);
            }

            if (b.StickyShift != shift)
            {
                b.StickyShift = shift;
                if (child.Visual)
                    child.Visual.MoveSticky(child);
            }

            if (child.Boxes.Count())
            {
                if (child.Style.Fixed)
                    PinHeaders(child, child, 0);
                else
                    PinHeaders(child, scroller, start + b.PT);
            }
        }
    }

    // Intrinsic widths do not depend on previously painted widget coordinates.
    protected void IntrinsicImage(DZWNode node)
    {
        if (node.ImageWidth > 0)
            return;

        if (node.Style.Remote)
        {
            DZWImageSize size = node.Style.Remote.Sizes.Get(node.ImagePath);
            if (size)
            {
                node.ImageWidth = size.Width;
                node.ImageHeight = size.Height;
                return;
            }
        }
        if (!m_ImageProbe)
        {
            m_ImageProbe = ImageWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/image.layout", m_Viewport));
            m_ImageProbe.Show(false);
        }

        if (m_ImageProbe.LoadImageFile(0, node.ImagePath))
            m_ImageProbe.GetImageSize(0, node.ImageWidth, node.ImageHeight);

        if (node.ImageWidth <= 0 || node.ImageHeight <= 0)
        {
            node.ImageWidth = 32;
            node.ImageHeight = 32;
        }
    }

    protected float Preferred(DZWNode node, float available, DZWBox metrics = null)
    {
        DZWBox box = metrics;
        if (!box)
            box = node.Box;

        if (box.Width >= 0)
            return box.Width;

        float content = 0;
        if (node.IsText())
            content = m_Text.Natural(node);
        else if (node.Tag == "input")
            content = node.Style.Font * 10;
        else if (node.IsMedia())
        {
            float ratio = node.Style.Ratio;
            if (Preview && node.Tag == "img")
            {
                content = 48;
                if (ratio <= 0)
                    ratio = 1;
            }
            else
            {
                IntrinsicImage(node);
                if (ratio <= 0)
                    ratio = 1.0 * node.ImageWidth / node.ImageHeight;
                content = node.ImageWidth;
            }
            if (box.Height >= 0)
                content = (box.Height - box.PT - box.PB) * ratio;
        }
        else
        {
            float limit = Math.Max(0, available - box.PL - box.PR);
            if (!node.Box.IntrinsicDirty && node.Box.NaturalLimit == limit)
                return Math.Clamp(node.Box.NaturalContent + box.PL + box.PR, box.MinW, box.MaxW);

            bool flex = node.Style.Display == "flex" || node.Style.Display == "inline-flex";
            float gap = Units.Pixels(node.Style.Values.Get("column-gap"), limit, node.Style.Font);
            float run = 0;
            foreach (DZWNode child : node.Boxes)
            {
                if (child.Style.Display == "none" || child.Style.Absolute)
                    continue;

                // Provisional measurements must not overwrite retained geometry.
                DZWBox probe = new DZWBox;
                probe.Resolve(child, Units, limit, -1);
                float size = Preferred(child, limit, probe) + probe.ML + probe.MR;
                if ((flex && !node.Style.Column) || (!flex && child.Style.Inline && child.Tag != "br"))
                {
                    if (run > 0 && flex)
                        run += gap;
                    else if (run > 0 && child.LeadingSpace)
                        run += node.Style.Font * 0.28;

                    run += size;
                    content = Math.Max(content, run);
                }
                else
                {
                    content = Math.Max(content, size);
                    run = 0;
                }
            }

            node.Box.NaturalLimit = limit;
            node.Box.NaturalContent = content;
            node.Box.IntrinsicDirty = false;
        }

        return Math.Clamp(content + box.PL + box.PR, box.MinW, box.MaxW);
    }

    protected float AutoWidth(DZWNode node, float available, bool stretch)
    {
        DZWBox box = node.Box;
        if (box.Width >= 0)
            return box.Width;

        float width = Math.Max(0, available - box.ML - box.MR);
        if (!stretch)
            width = Math.Min(width, Preferred(node, available));

        return Math.Clamp(width, box.MinW, box.MaxW);
    }

    // Requested sizes are border-box pixels. A negative height means intrinsic.
    protected void Arrange(DZWNode node, float width, float height)
    {
        DZWBox box = node.Box;
        if (!box.LayoutDirty && box.RequestedW == width && box.RequestedH == height)
            return;

        box.LayoutDirty = false;
        box.RequestedW = width;
        box.RequestedH = height;
        box.VisitChildren = true;
        DZWStyle style = node.Style;
        box.W = Math.Clamp(width, box.MinW, box.MaxW);
        if (height < 0 && style.Ratio > 0)
        {
            height = box.W / style.Ratio;
            if (style.ContentBox)
                height = box.InnerW() / style.Ratio + box.PT + box.PB;
        }

        float innerH = -1;
        if (height >= 0)
        {
            box.H = Math.Clamp(height, box.MinH, box.MaxH);
            innerH = box.InnerH();
        }

        float innerW = box.InnerW();
        float content = Flow(node, innerW, innerH);
        if (height < 0)
        {
            float natural = content + box.PT + box.PB;
            box.H = Math.Clamp(natural, box.MinH, box.MaxH);
            if (box.H != natural && node.Boxes.Count() > 0)
                content = Flow(node, innerW, box.InnerH());
        }

        // Absolutely positioned children use the final containing block. They
        // extend scroll range but never participate in intrinsic height.
        box.Windowed = false;
        foreach (DZWNode child : node.Boxes)
        {
            DZWStyle cs = child.Style;
            if (cs.Display == "none")
                continue;

            DZWBox cb = child.Box;
            if (style.Scroll && !cs.Fixed && cs.Values.Get("content-visibility") == "auto")
                box.Windowed = true;

            if (cs.Absolute)
            {
                float basisW = innerW;
                float basisH = box.InnerH();
                if (cs.Fixed)
                {
                    basisW = Units.Width;
                    basisH = Units.Height;
                }
                cb.Resolve(child, Units, basisW, basisH);
                map<string, string> v = cs.Values;
                bool hasLeft = v.Contains("left") && v.Get("left") != "auto";
                bool hasRight = v.Contains("right") && v.Get("right") != "auto";
                bool hasTop = v.Contains("top") && v.Get("top") != "auto";
                bool hasBottom = v.Contains("bottom") && v.Get("bottom") != "auto";
                float left = Units.Pixels(v.Get("left"), basisW, cs.Font);
                float right = Units.Pixels(v.Get("right"), basisW, cs.Font);
                float top = Units.Pixels(v.Get("top"), basisH, cs.Font);
                float bottom = Units.Pixels(v.Get("bottom"), basisH, cs.Font);
                float absoluteW = AutoWidth(child, basisW - left - right, hasLeft && hasRight);
                float absoluteH = cb.Height;
                if (absoluteH < 0 && hasTop && hasBottom)
                    absoluteH = Math.Max(0, basisH - top - bottom - cb.MT - cb.MB);

                Arrange(child, absoluteW, absoluteH);
                cb.X = left + cb.ML;
                cb.Y = top + cb.MT;
                if (!hasLeft && hasRight)
                    cb.X = basisW - right - cb.MR - cb.W;
                if (!hasTop && hasBottom)
                    cb.Y = basisH - bottom - cb.MB - cb.H;

                // A viewport layer contributes neither scroll extent nor snap points.
                if (cs.Fixed)
                    continue;
            }
            else if (cs.Values.Get("position") == "relative")
            {
                cb.X += Units.Pixels(cs.Values.Get("left"), innerW, cs.Font);
                cb.Y += Units.Pixels(cs.Values.Get("top"), box.InnerH(), cs.Font);
            }

            if (child.Tag != "br")
            {
                float extent = cb.Y + cb.H + cb.MB;
                if (!cs.Hidden)
                    extent = Math.Max(extent, cb.Y + cb.PT + cb.ContentH);

                content = Math.Max(content, extent);
            }
        }

        box.ContentH = content;
        if (style.Values.Contains("transform") || style.Values.Contains("scale") || style.Values.Contains("transform-origin"))
            style.TransformBox(box);

        box.ScrollMax = 0;
        if (box.SnapPoints)
            box.SnapPoints.Clear();

        if (style.Scroll)
        {
            box.ScrollMax = Math.Max(0, content - box.InnerH());
            string snap = style.Values.Get("scroll-snap-type");
            if (box.ScrollMax > 0 && (snap == "y mandatory" || snap == "block mandatory"))
            {
                if (!box.SnapPoints)
                    box.SnapPoints = new array<float>;

                foreach (DZWNode stop : node.Boxes)
                {
                    if (stop.Style.Display == "none" || stop.Style.Fixed)
                        continue;

                    string align = stop.Style.Values.Get("scroll-snap-align");
                    float point = stop.Box.Y;
                    if (align == "center")
                        point -= (box.InnerH() - stop.Box.H) * 0.5;
                    else if (align == "end")
                        point -= box.InnerH() - stop.Box.H;
                    else if (align != "start")
                        continue;

                    box.SnapPoints.Insert(Math.Clamp(point, 0, box.ScrollMax));
                }

                box.ScrollY = box.Snap(box.ScrollY);
            }
        }

        float side = Math.Min(Math.Round(box.W), Math.Round(box.H));
        float fallback = Units.Pixels(style.Values.Get("border-radius"), side, style.Font);
        string corners[4] = {"border-top-left-radius", "border-top-right-radius", "border-bottom-right-radius", "border-bottom-left-radius"};
        box.Radius = 0;
        foreach (int ci, string corner : corners)
        {
            float radius = Units.Pixels(style.Values.Get(corner), side, style.Font, fallback);
            box.Corner[ci] = Math.Clamp(Math.Round(radius), 0, Math.Floor(side * 0.5));
            box.Radius = Math.Max(box.Radius, box.Corner[ci]);
        }
    }

    protected float Flow(DZWNode node, float width, float height)
    {
        if (node.IsText())
            return m_Text.Wrap(node, width);
        if (node.Tag == "input")
            return node.Style.Line;
        if (node.IsMedia())
        {
            if (height >= 0)
                return height;

            if (Preview && node.Tag == "img")
                return width;
            IntrinsicImage(node);
            return width * node.ImageHeight / node.ImageWidth;
        }

        if (node.Boxes.Count() == 0)
            return 0;

        if (node.Style.Display == "flex" || node.Style.Display == "inline-flex")
            return Flex(node, width, height);

        if (node.Style.Display == "grid" || node.Style.Display == "inline-grid")
            return Grid(node, width, height);

        if (node.Style.Display == "table")
        {
            DZWTable table = new DZWTable(node.Style, Units, width);
            node.Box.Table = table;
            MeasureRows(node, table, width);
            table.Distribute(width);
        }
        else if (node.Style.Display == "table-row" && node.Box.Table)
            return TableRow(node, width, height);

        return Block(node, width, height);
    }

    protected void MeasureRows(DZWNode parent, DZWTable table, float width)
    {
        foreach (DZWNode row : parent.Boxes)
        {
            if (row.Style.Fixed)
                continue;
            if (row.Style.Display == "table-row-group")
            {
                row.Box.LayoutDirty = true;
                MeasureRows(row, table, width);
                continue;
            }

            if (row.Style.Display != "table-row")
                continue;

            row.Box.Table = table;
            row.Box.LayoutDirty = true;
            int column = 0;
            foreach (DZWNode cell : row.Children)
            {
                if (cell.Style.Display == "none" || cell.Style.Fixed)
                    continue;

                DZWBox probe = new DZWBox;
                probe.Resolve(cell, Units, width, -1);
                int span = table.Span(cell);
                float preferred = Preferred(cell, width, probe);
                table.Reserve(column, span, preferred, probe.Width >= 0);
                column += span;
            }
        }
    }

    protected float TableRow(DZWNode row, float width, float height)
    {
        DZWTable table = row.Box.Table;
        float x = table.Gap;
        float tallest = Math.Max(0, height - table.RowGap);
        int column = 0;
        foreach (DZWNode cell : row.Children)
        {
            if (cell.Style.Display == "none" || cell.Style.Fixed)
                continue;

            int span = table.Span(cell);
            float w = (span - 1) * table.Gap;
            for (int i = 0; i < span; i++)
            {
                w += table.Widths[column];
                column++;
            }

            DZWBox box = cell.Box;
            box.Resolve(cell, Units, width, height);
            Arrange(cell, w, box.Height);
            box.X = x;
            box.Y = table.RowGap * 0.5;
            x += w + table.Gap;
            tallest = Math.Max(tallest, box.H);
        }

        foreach (DZWNode item : row.Children)
        {
            if (item.Style.Display != "none" && !item.Style.Fixed && item.Box.H != tallest)
                Arrange(item, item.Box.W, tallest);
        }

        return tallest + table.RowGap;
    }

    protected void FinishInline(array<DZWNode> row, string align, float space, float top, float height)
    {
        float shift = 0;
        if (align == "center")
            shift = space * 0.5;
        if (align == "right" || align == "end")
            shift = space;

        foreach (DZWNode child : row)
        {
            DZWBox b = child.Box;
            DZWParagraph p = b.Paragraph;
            if (p && p.Fragmented)
            {
                DZWTextLine run = p.Lines[p.Lines.Count() - 1];
                run.X += shift;
                run.Y = top + (height - child.Style.Line) * 0.5;
                if (p.Lines.Count() == 1)
                {
                    b.X = run.X;
                    b.Y = run.Y;
                    b.W = run.Width;
                }
                else
                {
                    float right = Math.Max(b.X + b.W, run.X + run.Width);
                    b.X = Math.Min(b.X, run.X);
                    b.W = right - b.X;
                }

                b.H = run.Y + child.Style.Line - b.Y;
                b.ContentH = b.H;
                continue;
            }

            b.X += shift;
            b.Y = top + b.MT + (height - b.H - b.MT - b.MB) * 0.5;
        }

        row.Clear();
    }

    protected float Block(DZWNode node, float width, float height)
    {
        float y = 0;
        float x = 0;
        float line = 0;
        array<DZWNode> row = new array<DZWNode>;
        foreach (DZWNode child : node.Boxes)
        {
            DZWStyle style = child.Style;
            if (style.Absolute || style.Display == "none")
                continue;

            if (child.Tag == "br")
            {
                FinishInline(row, node.Style.TextAlign, width - x, y, line);
                y += Math.Max(line, node.Style.Line);
                x = 0;
                line = 0;
                continue;
            }

            DZWBox b = child.Box;
            b.Resolve(child, Units, width, height);
            float space = 0;
            if (child.LeadingSpace && x > 0 && !node.Style.PreserveSpaces)
                space = node.Style.Font * 0.28;

            // Ordinary inline text shares the current line. Keep interactive
            // and decorated boxes intact so their hit area matches the frame.
            bool plainText = style.Display == "inline" && child.IsText() && !child.IsButton();
            bool bare = !style.Hidden && !style.Shadow && !style.Background && style.Gradient == "" && !style.Values.Contains("transform") && !style.Values.Contains("scale") && !style.Animations;
            bool intrinsic = b.MinW == 0 && b.MinH == 0 && b.Width < 0 && b.Height < 0;
            if (plainText && bare && intrinsic && b.ML == 0 && b.MR == 0 && b.MT == 0 && b.MB == 0)
            {
                m_Text.Natural(child);
                DZWParagraph p = b.Paragraph;
                p.Lines.Clear();
                p.Limit = -1;
                p.Fragmented = true;
                b.PaintDirty = true;
                b.LayoutDirty = false;
                b.RequestedW = -1;
                b.ScrollMax = 0;
                b.ContentH = 0;
                b.W = 0;
                b.H = 0;
                int cursor = 0;
                while (cursor < p.Text.Length())
                {
                    int next;
                    DZWTextLine run = m_Text.Take(child, cursor, Math.Floor(width - x - space), x > 0, false, next);
                    if (run)
                    {
                        run.X = x + space;
                        x = run.X + run.Width;
                        line = Math.Max(line, style.Line);
                        row.Insert(child);
                        cursor = next;
                    }

                    space = 0;
                    if (cursor < p.Text.Length())
                    {
                        FinishInline(row, node.Style.TextAlign, width - x, y, line);
                        y += line;
                        x = 0;
                        line = 0;
                    }
                }

                continue;
            }

            float childW = AutoWidth(child, width, !style.Inline);
            if (row.Count() > 0 && (!style.Inline || (!node.Style.NoWrap && x + space + b.ML + childW + b.MR > width)))
            {
                FinishInline(row, node.Style.TextAlign, width - x, y, line);
                y += line;
                x = 0;
                line = 0;
                space = 0;
            }

            Arrange(child, childW, b.Height);
            if (style.Inline)
            {
                b.X = x + space + b.ML;
                x = b.X + b.W + b.MR;
                line = Math.Max(line, b.H + b.MT + b.MB);
                row.Insert(child);
            }
            else
            {
                b.X = b.ML;
                if (style.Values.Get("margin-left") == "auto")
                {
                    b.X = Math.Max(0, width - b.W - b.MR);
                    if (style.Values.Get("margin-right") == "auto")
                        b.X *= 0.5;
                }

                b.Y = y + b.MT;
                y = b.Y + b.H + b.MB;
            }
        }

        if (row.Count() > 0)
            FinishInline(row, node.Style.TextAlign, width - x, y, line);

        return y + line;
    }

    // order changes painting positions, never document order or selectors.
    protected array<DZWNode> OrderedItems(DZWNode node)
    {
        array<DZWNode> items = new array<DZWNode>;
        foreach (DZWNode child : node.Boxes)
        {
            if (child.Style.Display == "none" || child.Style.Absolute || child.Tag == "br")
                continue;

            int pos = items.Count();
            while (pos > 0 && items[pos - 1].Style.Order > child.Style.Order)
                pos--;

            if (pos == items.Count())
                items.Insert(child);
            else
                items.InsertAt(child, pos);
        }

        return items;
    }

    protected float Grid(DZWNode node, float width, float height)
    {
        array<DZWNode> items = OrderedItems(node);
        if (!items.Count())
            return 0;

        DZWStyle style = node.Style;
        DZWGrid grid = new DZWGrid(style, Units, width, height, items);
        foreach (DZWGridCell column : grid.Cells)
        {
            if (grid.X.Definite(column.Column, column.Across))
                continue;

            DZWBox probe = new DZWBox;
            probe.Resolve(column.Node, Units, width, height);
            float preferred = Preferred(column.Node, width, probe) + probe.ML + probe.MR;
            grid.X.Accommodate(column.Column, column.Across, preferred);
        }

        grid.X.Distribute(style.Justify);
        string alignContent = style.Values.Get("align-content");
        if (height >= 0 && grid.Y.Definite(0, grid.Y.Sizes.Count()))
            grid.Y.Distribute(alignContent);

        foreach (DZWGridCell cell : grid.Cells)
        {
            DZWNode item = cell.Node;
            float trackW = grid.X.Measure(cell.Column, cell.Across);
            float trackH = -1;
            if (grid.Y.Definite(cell.Row, cell.Down))
                trackH = grid.Y.Measure(cell.Row, cell.Down);

            DZWBox box = item.Box;
            box.Resolve(item, Units, trackW, trackH);
            string justify = item.Style.Values.Get("justify-self");
            if (justify == "" || justify == "auto")
                justify = style.Values.Get("justify-items");

            float childW = AutoWidth(item, trackW, justify == "" || justify == "stretch");
            Arrange(item, childW, box.Height);
            float freeX = Math.Max(0, trackW - box.W - box.ML - box.MR);
            box.X = grid.X.Position(cell.Column) + box.ML;
            if (justify == "center")
                box.X += freeX * 0.5;
            else if (justify == "end" || justify == "right")
                box.X += freeX;

            grid.Y.Accommodate(cell.Row, cell.Down, box.H + box.MT + box.MB);
        }

        if (!grid.Y.Definite(0, grid.Y.Sizes.Count()))
            grid.Y.Distribute(alignContent);

        foreach (DZWGridCell row : grid.Cells)
        {
            DZWBox cb = row.Node.Box;
            string align = row.Node.Style.Values.Get("align-self");
            if (align == "" || align == "auto")
                align = style.Align;

            float rowH = grid.Y.Measure(row.Row, row.Down);
            float inner = Math.Max(0, rowH - cb.MT - cb.MB);
            if (align == "stretch" && cb.Height < 0 && cb.H != inner && row.Node.Style.Ratio <= 0)
                Arrange(row.Node, cb.W, inner);

            cb.Y = grid.Y.Position(row.Row) + cb.MT;
            if (align == "center")
                cb.Y += (inner - cb.H) * 0.5;
            else if (align == "end")
                cb.Y += inner - cb.H;
        }

        return grid.Y.Start + grid.Y.Measure(0, grid.Y.Sizes.Count());
    }

    protected float Flex(DZWNode node, float width, float height)
    {
        DZWStyle style = node.Style;
        bool column = style.Column;
        float mainLimit = width;
        float crossLimit = height;
        float gapX = Math.Max(0, Units.Pixels(style.Values.Get("column-gap"), width, style.Font));
        float gapY = Math.Max(0, Units.Pixels(style.Values.Get("row-gap"), height, style.Font));
        float gap = gapX;
        float crossGap = gapY;
        if (column)
        {
            mainLimit = height;
            crossLimit = width;
            gap = gapY;
            crossGap = gapX;
        }

        array<ref DZWFlexLine> lines = new array<ref DZWFlexLine>;
        DZWFlexLine line = new DZWFlexLine;
        array<DZWNode> items = OrderedItems(node);
        foreach (DZWNode child : items)
        {
            DZWStyle cs = child.Style;
            DZWBox b = child.Box;
            b.Resolve(child, Units, width, height);
            DZWFlexItem item = new DZWFlexItem(child, column, style.Align);
            float basis = Units.Pixels(cs.Values.Get("flex-basis"), mainLimit, cs.Font, -1);
            if (basis >= 0 && cs.ContentBox)
            {
                if (column)
                    basis += b.PT + b.PB;
                else
                    basis += b.PL + b.PR;
            }

            if (column)
            {
                item.CrossSize = AutoWidth(child, width, item.Stretch);
                if (basis < 0)
                    basis = b.Height;

                if (basis < 0)
                {
                    Arrange(child, item.CrossSize, -1);
                    item.Measured = true;
                    basis = b.H;
                }
            }
            else if (basis < 0)
                basis = Preferred(child, width);

            item.Base = Math.Clamp(basis, item.Min, item.Max);
            item.Size = item.Base;
            float outer = item.Base + item.Before + item.After;
            if (style.Wrap && mainLimit >= 0 && line.Items.Count() > 0 && line.Used + gap + outer > mainLimit)
            {
                lines.Insert(line);
                line = new DZWFlexLine;
            }

            if (line.Items.Count() > 0)
                line.Used += gap;

            line.Used += outer;
            line.Items.Insert(item);
        }

        if (line.Items.Count() == 0)
            return 0;

        lines.Insert(line);
        float total = crossGap * (lines.Count() - 1);
        foreach (DZWFlexLine band : lines)
        {
            band.Distribute(mainLimit, gap, style.Justify);
            foreach (DZWFlexItem measured : band.Items)
            {
                DZWBox mb = measured.Node.Box;
                if (!column)
                {
                    float childHeight = mb.Height;
                    if (!style.Wrap && crossLimit >= 0 && measured.Stretch)
                        childHeight = Math.Max(0, crossLimit - measured.CrossBefore - measured.CrossAfter);

                    Arrange(measured.Node, measured.Size, childHeight);
                    measured.Measured = true;
                    measured.CrossSize = mb.H;
                }

                band.Cross = Math.Max(band.Cross, measured.CrossBefore + measured.CrossSize + measured.CrossAfter);
            }

            if (!style.Wrap && crossLimit >= 0)
                band.Cross = crossLimit;

            total += band.Cross;
        }

        float spare = Math.Max(0, crossLimit - total);
        float stretch = 0;
        string alignContent = style.Values.Get("align-content");
        if (alignContent == "" || alignContent == "stretch")
            stretch = spare / lines.Count();

        float cross;
        float extraGap;
        DZWFlexLine.Spacing(alignContent, spare, lines.Count(), cross, extraGap);
        float bottom = 0;
        foreach (DZWFlexLine row : lines)
        {
            row.Cross += stretch;
            float main = row.Start;
            foreach (DZWFlexItem placed : row.Items)
            {
                DZWBox pb = placed.Node.Box;
                float available = Math.Max(0, row.Cross - placed.CrossBefore - placed.CrossAfter);
                if (placed.Stretch)
                    placed.CrossSize = available;

                float w = placed.Size;
                float h = placed.CrossSize;
                if (column)
                {
                    w = placed.CrossSize;
                    h = placed.Size;
                }

                if (!placed.Measured || w != pb.W || h != pb.H)
                    Arrange(placed.Node, w, h);

                float offset = placed.CrossBefore;
                float free = Math.Max(0, available - pb.H);
                if (column)
                    free = Math.Max(0, available - pb.W);

                if (placed.AutoCrossBefore && placed.AutoCrossAfter)
                    offset += free * 0.5;
                else if (placed.AutoCrossBefore)
                    offset += free;
                else if (!placed.AutoCrossAfter)
                {
                    if (placed.Align == "center")
                        offset += free * 0.5;
                    else if (placed.Align == "flex-end" || placed.Align == "end")
                        offset += free;
                }

                if (style.Reverse)
                    main += placed.After;
                else
                    main += placed.Before;

                float position = main;
                if (style.Reverse)
                {
                    float availableMain = mainLimit;
                    if (availableMain < 0)
                        availableMain = row.Used;

                    position = availableMain - main - placed.Size;
                }

                float across = cross + offset;
                if (style.WrapReverse)
                    across = Math.Max(crossLimit, total) - across - placed.CrossSize;

                if (column)
                {
                    pb.X = across;
                    pb.Y = position;
                }
                else
                {
                    pb.X = position;
                    pb.Y = across;
                }

                main += placed.Size + row.Gap;
                if (style.Reverse)
                    main += placed.Before;
                else
                    main += placed.After;
                bottom = Math.Max(bottom, pb.Y + pb.H + pb.MB);
            }

            cross += row.Cross + crossGap + extraGap;
        }

        if (!column)
            bottom = Math.Max(bottom, cross - crossGap - extraGap);

        return bottom;
    }
}
