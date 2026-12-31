// One retained widget subtree per visible DOM element. The page owns these
// through its root FrameWidget. A single Unlink releases the whole tree.
class DZWVisual
{
    Widget Frame;
    ref DZWLayer Layer;
    EditBoxWidget Edit;
    Widget ScrollHandle;
    Widget ScrollTrack;
    float ScrollTravel;
    protected Widget m_Children;
    protected Widget m_Clip;
    protected Widget m_Thumb;
    protected ButtonWidget m_Button;
    protected CanvasWidget m_Mark;
    protected ref DZWImage m_Image;
    protected ref DZWCanvasSurface m_Canvas;
#ifndef SERVER
    protected ref DZWItemPreview m_ItemPreview;
    ref DZWPlayerPreview PlayerView;
#endif
    protected ref DZWImage m_Backdrop;
    protected TextWidget m_Hint;
    protected TextWidget m_ListMarker;
    protected CanvasWidget m_Bullet;
    protected ref array<TextWidget> m_Labels;
    protected ref array<Widget> m_Decorations;
    protected ref DZWBackground m_Background;
    protected ref DZWShadow m_Shadow;
    protected ref DZWStyle m_Style;
    protected ref DZWTransition m_Transition;
    protected ref array<ref DZWAnimation> m_Animations;
    protected bool m_Motion;
    protected ref DZWPaint m_Pose = new DZWPaint;
    protected float m_ParentY = 1;
    protected float m_Left;
    protected float m_Top;
    protected bool m_Collapsed;
    protected string m_Text;
    protected string m_Value;
    protected float m_X;
    protected float m_Y;
    protected float m_W;
    protected float m_H;
    protected float m_ContentH;
    protected float m_Scroll;
    protected bool m_Visible;
    protected bool m_PropagatePose;

    Widget Control()
    {
        if (Edit)
            return Edit;

        return m_Button;
    }

    protected Widget NewFrame(Widget parent, int sort, DZWNode node)
    {
        int flags = WidgetFlags.VISIBLE | WidgetFlags.HEXACTPOS | WidgetFlags.VEXACTPOS | WidgetFlags.HEXACTSIZE | WidgetFlags.VEXACTSIZE;
        Widget result = g_Game.GetWorkspace().CreateWidget(FrameWidgetTypeID, 0, 0, 1, 1, flags, 0xffffffff, sort, parent);
        result.SetUserData(node);
        return result;
    }

    void DZWVisual(Widget parent, DZWNode node)
    {
        int sort = node.Style.Sort;
        if (node.Style.Fixed || sort >= DZWLayer.FOREGROUND)
            sort = DZWLayer.FOREGROUND;
        Frame = NewFrame(parent, sort, node);
        if (node.Id != "")
            Frame.SetName(node.Id);

        WorkspaceWidget workspace = g_Game.GetWorkspace();
        if (node.Toggle)
        {
            m_Mark = CanvasWidget.Cast(workspace.CreateWidgets("DZWebView/gui/canvas.layout", Frame));
            m_Mark.SetSort(1, false);
        }
        else if (node.Tag == "input")
            CreateInput(node);
        else if (node.Tag == "img")
            m_Image = new DZWImage(Frame, 1);
        else if (node.CanvasView)
            m_Canvas = new DZWCanvasSurface(NewFrame(Frame, 2, node));
#ifndef SERVER
        else if (node.Tag == "item-preview")
            m_ItemPreview = new DZWItemPreview(Frame);
        else if (node.Tag == "player-preview")
            PlayerView = new DZWPlayerPreview(NewFrame(Frame, 2, node));
#endif
    }

    protected void CreateInput(DZWNode node)
    {
        WorkspaceWidget workspace = g_Game.GetWorkspace();
        Edit = EditBoxWidget.Cast(workspace.CreateWidgets(node.Style.FontFolder + "input.layout", Frame));
        Edit.SetUserData(node);
        Edit.SetSort(2, false);
        if (node.Attr.Contains("placeholder"))
        {
            m_Hint = TextWidget.Cast(workspace.CreateWidgets(node.Style.FontFolder + "text.layout", Frame));
            m_Hint.SetText(node.Attr.Get("placeholder"), false);
            m_Hint.SetSort(3, false);
        }
    }

    protected void TextRun(DZWStyle s, int index, string text, float x, float y, float width)
    {
        TextWidget label;
        if (index == m_Labels.Count())
        {
            label = TextWidget.Cast(g_Game.GetWorkspace().CreateWidgets(s.FontFolder + "text.layout", Frame));
            label.SetSort(1, false);
            m_Labels.Insert(label);
        }
        else
            label = m_Labels[index];

        // Let glyphs extend past the advance and line box without changing
        // CSS geometry. In particular, do not clip the base of CJK glyphs.
        float zoom = m_Pose.Zoom;
        int bleed = Math.Ceil(s.Font * zoom * 0.5);
        // DayZ's text size is uniform. Keep glyphs centered when the two
        // axes differ, retaining the original line wrapping.
        float xStart = x * m_Pose.SX + width * (m_Pose.SX - zoom) * 0.5;
        float yStart = y * m_Pose.SY + s.Line * (m_Pose.SY - zoom) * 0.5;
        label.Show(true, false);
        label.SetPos(Math.Round(xStart), Math.Round(yStart) - bleed, false);
        label.SetSize(Math.Ceil(width * zoom) + bleed, Math.Round(s.Line * zoom) + 2 * bleed, false);
        label.SetTextExactSize(Math.Max(1, Math.Round(s.Font * s.Units.TextScale * zoom)));
        label.SetBold(s.Bold);
        label.SetItalic(s.Italic);
        label.SetColor(m_Pose.Tint(m_Pose.Foreground));
        label.SetOutline(Math.Round(s.Outline * zoom), m_Pose.Tint(s.OutlineColor));
        if (s.TextShadowColor != 0)
        {
            int alpha = (s.TextShadowColor >> 24) & 255;
            label.SetShadow(Math.Round(s.TextShadowBlur * zoom), s.TextShadowColor, alpha * m_Pose.Alpha / 255, Math.Round(s.TextShadowX * m_Pose.SX), Math.Round(s.TextShadowY * m_Pose.SY));
        }
        else
            label.SetShadow(0);

        label.SetText(text, false);
    }

    protected void Labels(DZWNode node)
    {
        DZWBox b = node.Box;
        DZWParagraph p = b.Paragraph;
        DZWStyle s = node.Style;
        if (!m_Labels)
            m_Labels = new array<TextWidget>;

        float top = b.PT - b.ScrollY;
        if (node.Tag == "button" || s.Values.Get("vertical-align") == "middle")
            top += Math.Max(0, b.InnerH() - b.ContentH) * 0.5;

        bool underline = s.Decoration.Contains("underline");
        bool strike = s.Decoration.Contains("line-through");
        if ((underline || strike) && !m_Decorations)
            m_Decorations = new array<Widget>;

        int used = 0;
        foreach (int i, DZWTextLine line : p.Lines)
        {
            float x = b.PL;
            float y = top + s.Line * i;
            if (p.Fragmented)
            {
                x = line.X - b.X;
                y = line.Y - b.Y;
            }
            else if (s.TextAlign == "center")
                x += (b.InnerW() - line.Width) * 0.5;
            else if (s.TextAlign == "right" || s.TextAlign == "end")
                x += b.InnerW() - line.Width;

            if (line.Glyphs)
            {
                foreach (int glyphIndex, float offset : line.Glyphs)
                {
                    string glyph = line.Text.SubstringUtf8(glyphIndex, 1);
                    if (glyph == " ")
                        continue;

                    TextRun(s, used, glyph, x + offset, y, s.Font * 1.5);
                    used++;
                }
            }
            else
            {
                TextRun(s, used, line.Text, x, y, line.Width);
                used++;
            }

            if (underline || strike)
            {
                if (i == m_Decorations.Count())
                    m_Decorations.Insert(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/fill.layout", Frame));

                Widget rule = m_Decorations[i];
                float baseline = y + s.Line * 0.5;
                if (underline)
                    baseline += s.Font * 0.47;

                rule.SetSort(2, false);
                rule.SetPos(Math.Round(x * m_Pose.SX), Math.Round(baseline * m_Pose.SY), false);
                rule.SetSize(Math.Round(line.Width * m_Pose.SX), Math.Max(1, Math.Round(s.Font * m_Pose.Zoom * 0.055)), false);
                rule.SetColor(m_Pose.Tint(m_Pose.Foreground));
                rule.Show(true, false);
            }
        }

        for (int j = used; j < m_Labels.Count(); j++)
            m_Labels[j].Show(false, false);

        if (m_Decorations)
        {
            for (int k = 0; k < m_Decorations.Count(); k++)
            {
                if (!(underline || strike) || k >= p.Lines.Count())
                    m_Decorations[k].Show(false, false);
            }
        }
    }


    // Grid centering can produce e.g. 151.49998 for a half-pixel offset.
    // Resolve ties consistently before and after adding the box dimensions.
    protected int Pixel(float coordinate)
    {
        return Math.Floor(coordinate + 0.5001);
    }

    void MoveSticky(DZWNode node, bool immediate = false)
    {
        if (Layer && Layer.Placed)
        {
            float x = Layer.X + m_Left - node.Box.X;
            float y = Layer.Y + m_Top - node.Box.Y;
            if (Layer.Constrain)
            {
                x = Math.Clamp(x, 0, Math.Max(0, node.Style.Units.Width - m_Pose.W * m_Pose.SX));
                y = Math.Clamp(y, 0, Math.Max(0, node.Style.Units.Height - m_Pose.H * m_Pose.SY));
            }
            Frame.SetPos(Pixel(x), Pixel(y), immediate);
            return;
        }
        Frame.SetPos(Pixel(m_Left), Pixel(m_Top + node.Box.StickyShift * m_ParentY), immediate);
    }

    void ScrollTo(DZWNode node)
    {
        DZWBox b = node.Box;
        m_Scroll = b.ScrollY;
        if (m_Children)
            m_Children.SetPos(0, -Math.Round(b.ScrollY * m_Pose.SY), false);

        if (b.StickyItems)
        {
            foreach (DZWNode item : b.StickyItems)
            {
                DZWBox pinned = item.Box;
                pinned.StickyShift = Math.Clamp(b.ScrollY - pinned.StickyStart, 0, pinned.StickyTravel);
                if (item.Visual)
                    item.Visual.MoveSticky(item);
            }
        }

        if (node.IsText())
            Labels(node);

        ScrollTravel = 0;
        if (b.ScrollMax > 0 && b.InnerH() > 0)
        {
            if (!ScrollHandle)
            {
                ScrollTrack = NewFrame(Frame, 3, node);
                ScrollTrack.SetName("DZWebTrack");
                ScrollHandle = NewFrame(ScrollTrack, 1, node);
                ScrollHandle.SetName("DZWebThumb");
                m_Thumb = g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/fill.layout", ScrollHandle);
            }

            float h = Math.Min(b.InnerH(), Math.Max(16, b.InnerH() * b.InnerH() / b.ContentH));
            ScrollTravel = (b.InnerH() - h) * m_Pose.SY;
            float y = ScrollTravel * b.ScrollY / b.ScrollMax;
            ScrollTrack.SetPos(Math.Round((b.W - node.Style.Edge[1] - 9) * m_Pose.SX), Math.Round(b.PT * m_Pose.SY), false);
            ScrollTrack.SetSize(Math.Round(9 * m_Pose.SX), Math.Round(b.InnerH() * m_Pose.SY), false);
            ScrollTrack.Show(true, false);
            ScrollHandle.SetPos(0, Math.Round(y), false);
            ScrollHandle.SetSize(Math.Round(9 * m_Pose.SX), Math.Round(h * m_Pose.SY), false);
            m_Thumb.SetPos(Math.Round(4 * m_Pose.SX), 0, false);
            m_Thumb.SetColor(m_Pose.Tint(0x88d2dce4));
            m_Thumb.SetSize(Math.Max(1, Math.Round(4 * m_Pose.SX)), Math.Round(h * m_Pose.SY), false);
        }
        else if (ScrollTrack)
            ScrollTrack.Show(false, false);
    }

    void InputHint(DZWNode node)
    {
        if (m_Hint)
            m_Hint.Show(node.Value == "" && !node.Focus);
    }

    // Compose transforms in CSS coordinates, then snap the two edges together.
    // A parent scales its contents as well as their distance from the origin.
    protected void Paint(DZWNode node, bool force)
    {
        DZWBox b = node.Box;
        DZWStyle s = node.Style;
        float parentX = 1;
        float parentAlpha = 1;
        float remainderX = 0;
        float remainderY = 0;
        bool smooth = m_Motion || s.Values.Contains("scale") || s.Values.Contains("transform");
        if (m_Transition && (m_Transition.Mask & DZWAppearance.GEOMETRY))
            smooth = true;
        m_ParentY = 1;
        if (s.Fixed)
            parentAlpha = node.Parent.Visual.m_Pose.Alpha;
        else if (node.Parent && node.Parent.Visual)
        {
            DZWPaint parentPose = node.Parent.Visual.m_Pose;
            parentX = parentPose.SX;
            m_ParentY = parentPose.SY;
            parentAlpha = parentPose.Alpha;
            if (parentPose.Smooth)
            {
                float paddingX = node.Parent.Box.PL * parentX;
                float paddingY = node.Parent.Box.PT * m_ParentY;
                remainderX = parentPose.SubX + (paddingX - Math.Round(paddingX));
                remainderY = parentPose.SubY + (paddingY - Math.Round(paddingY));
                smooth = true;
            }
        }

        float sx = parentX * m_Pose.IndividualX * m_Pose.ScaleX;
        float sy = m_ParentY * m_Pose.IndividualY * m_Pose.ScaleY;
        float alpha = m_Pose.Opacity * parentAlpha;
        if (m_Pose.SX != sx || m_Pose.SY != sy || m_Pose.Alpha != alpha || m_Pose.Smooth != smooth)
            force = true;

        m_Pose.Smooth = smooth;
        m_Pose.SX = sx;
        m_Pose.SY = sy;
        m_Pose.Zoom = Math.Min(sx, sy);
        m_Pose.Alpha = alpha;
        float pivotX = m_Pose.W * 0.5;
        float pivotY = m_Pose.H * 0.5;
        if (s.Values.Contains("transform-origin"))
        {
            pivotX = s.PivotX;
            pivotY = s.PivotY;
        }

        float leftEdge = remainderX + (m_Pose.X + m_Pose.OffsetX * m_Pose.IndividualX + pivotX) * parentX - pivotX * sx;
        float topEdge = remainderY + (m_Pose.Y + m_Pose.OffsetY * m_Pose.IndividualY + pivotY) * m_ParentY - pivotY * sy;
        if (m_Pose.Angle != 0 && s.Values.Contains("transform-origin"))
        {
            // DayZ rotates frames about their center. Place that center at
            // the position it would occupy when rotating about the CSS pivot.
            float pivotDX = (m_Pose.W * 0.5 - pivotX) * sx;
            float pivotDY = (m_Pose.H * 0.5 - pivotY) * sy;
            float cosA = Math.Cos(m_Pose.Angle * Math.DEG2RAD);
            float sinA = Math.Sin(m_Pose.Angle * Math.DEG2RAD);
            leftEdge += pivotDX * (cosA - 1) - pivotDY * sinA;
            topEdge += pivotDX * sinA + pivotDY * (cosA - 1);
        }

        if (!m_Visible || m_Left != leftEdge || m_Top != topEdge || force)
        {
            if (smooth)
                force = true;

            m_Left = leftEdge;
            m_Top = topEdge;
            MoveSticky(node);
        }

        int pixelW = Pixel(leftEdge + m_Pose.W * sx) - Pixel(leftEdge);
        int pixelH = Pixel(topEdge + m_Pose.H * sy) - Pixel(topEdge);
        if (smooth)
        {
            m_Pose.SubX = leftEdge - Pixel(leftEdge);
            m_Pose.SubY = topEdge - Pixel(topEdge);
            m_Pose.DrawW = m_Pose.W * sx;
            m_Pose.DrawH = m_Pose.H * sy;
        }
        else
        {
            m_Pose.SubX = 0;
            m_Pose.SubY = 0;
            m_Pose.DrawW = pixelW;
            m_Pose.DrawH = pixelH;
        }
        if (pixelW != b.PixelW || pixelH != b.PixelH)
        {
            b.PixelW = pixelW;
            b.PixelH = pixelH;
            b.PaintDirty = true;
        }

        // Keep the timeline and the child host alive at scale(0). A later
        // nonzero sample will reveal the same widgets without a layout pass.
        if (!m_Children && node.Boxes.Count() > 0)
        {
            m_Clip = NewFrame(Frame, 1, node);
            m_Children = NewFrame(m_Clip, 0, node);
        }

        bool collapsed = sx == 0 || sy == 0;
        if (!m_Visible || m_Collapsed != collapsed)
        {
            m_Collapsed = collapsed;
            Frame.Show(!collapsed, false);
            force = true;
        }

        m_Visible = true;
        m_X = b.X;
        m_Y = b.Y;
        b.ScrollY = Math.Clamp(b.ScrollY, 0, b.ScrollMax);
        if (!force && !b.PaintDirty && m_Style == s && m_W == b.W && m_H == b.H && m_ContentH == b.ContentH && m_Scroll == b.ScrollY && m_Text == node.Text && m_Value == node.Value)
            return;

        // DayZ binds the font when creating a widget. Keep the frame and
        // its other children when a CSS change selects a different family.
        bool restoreFocus = false;
        if (m_Style && m_Style.FontFolder != s.FontFolder)
        {
            if (m_Labels)
            {
                foreach (TextWidget oldLabel : m_Labels)
                    oldLabel.Unlink();

                m_Labels.Clear();
            }

            if (m_ListMarker)
            {
                m_ListMarker.Unlink();
                m_ListMarker = null;
            }

            if (Edit)
            {
                restoreFocus = GetFocus() == Edit;
                Edit.Unlink();
                if (m_Hint)
                    m_Hint.Unlink();

                CreateInput(node);
            }
        }

        b.PaintDirty = false;
        m_Style = s;
        m_W = b.W;
        m_H = b.H;
        m_ContentH = b.ContentH;
        m_Text = node.Text;
        m_Value = node.Value;
        if (collapsed)
        {
            Frame.SetSize(pixelW, pixelH, false);
            return;
        }

        float zoom = m_Pose.Zoom;
        float shortSide = Math.Min(pixelW, pixelH);
        m_Pose.Radius = 0;
        // Compute in a local. Direct assignment to m_Pose.Disc here also
        // changed b.ScrollMax on the DayZ 1.30 diagnostic client.
        bool roundBox = smooth && b.W == b.H && b.Radius > 0;
        int halfWidth = Math.Floor(Math.Round(b.W) * 0.5);
        for (int edge = 0; edge < 4; edge++)
        {
            float axis = sy;
            if (edge == 1 || edge == 3)
                axis = sx;

            m_Pose.Edge[edge] = Math.Round(s.Edge[edge] * axis);
            m_Pose.Corner[edge] = Math.Min(Math.Round(b.Corner[edge] * zoom), Math.Floor(shortSide * 0.5));
            m_Pose.Radius = Math.Max(m_Pose.Radius, m_Pose.Corner[edge]);
            if (b.Corner[edge] != halfWidth)
                roundBox = false;
        }
        m_Pose.Disc = roundBox;

        Frame.SetSize(b.PixelW, b.PixelH, false);
        Frame.SetRotation(0, 0, m_Pose.Angle, false);
        if (s.IgnorePointer || (b.Paragraph && b.Paragraph.Fragmented && b.Paragraph.Lines.Count() > 1))
            Frame.SetFlags(WidgetFlags.IGNOREPOINTER, false);
        else
            Frame.ClearFlags(WidgetFlags.IGNOREPOINTER, false);

        if (s.Hidden || node.IsMedia())
            Frame.SetFlags(WidgetFlags.CLIPCHILDREN, false);
        else
            Frame.ClearFlags(WidgetFlags.CLIPCHILDREN, false);

        if (m_Shadow || s.Shadow)
        {
            if (!m_Shadow)
                m_Shadow = new DZWShadow;

            m_Shadow.Paint(Frame, node, m_Pose);
        }

        if (m_Background || s.Border > 0 || (m_Pose.Background & 0xff000000) != 0 || s.Gradient != "")
        {
            if (!m_Background)
                m_Background = new DZWBackground;

            m_Background.Paint(Frame, node, m_Pose);
        }

        if (m_Backdrop || s.ImagePath != "")
        {
            if (!m_Backdrop)
                m_Backdrop = new DZWImage(Frame, 0);

            m_Backdrop.Paint(node, true, m_Pose);
        }

        if (m_Children)
        {
            m_Clip.SetPos(Math.Round(b.PL * sx), Math.Round(b.PT * sy), false);
            m_Clip.SetSize(Math.Round(b.InnerW() * sx), Math.Round(b.InnerH() * sy), false);
            if (s.Scroll)
                m_Clip.SetFlags(WidgetFlags.CLIPCHILDREN, false);
            else
                m_Clip.ClearFlags(WidgetFlags.CLIPCHILDREN, false);

            m_Children.SetSize(Math.Round(b.InnerW() * sx), Math.Round(Math.Max(b.ContentH, b.InnerH()) * sy), false);
            m_Children.ClearFlags(WidgetFlags.CLIPCHILDREN, false);
        }

        if (node.IsButton() && !Edit)
        {
            if (!m_Button)
            {
                m_Button = ButtonWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/button.layout", Frame));
                m_Button.SetSort(4, false);
                m_Button.SetUserData(node);
            }

            m_Button.Show(true, false);
            m_Button.SetSize(b.PixelW, b.PixelH, false);
            m_Button.Enable(!node.Disabled);
        }
        else if (m_Button)
            m_Button.Show(false, false);

        if (m_Mark)
        {
            m_Mark.Show(node.Checked, false);
            if (node.Checked)
            {
                float side = Math.Round(Math.Min(b.InnerW() * sx, b.InnerH() * sy));
                m_Mark.SetPos(Math.Round((pixelW - side) * 0.5), Math.Round((pixelH - side) * 0.5), false);
                m_Mark.SetSize(side, side, false);
                m_Mark.Clear();
                int ink = m_Pose.Tint(m_Pose.Foreground);
                if (node.Radio)
                {
                    float r = side * 0.29;
                    for (int i = 0; i < side; i++)
                    {
                        float dy = i + 0.5 - side * 0.5;
                        if (Math.AbsFloat(dy) < r)
                        {
                            float dx = Math.Sqrt(r * r - dy * dy);
                            m_Mark.DrawLine(side * 0.5 - dx, i + 0.5, side * 0.5 + dx, i + 0.5, 1, ink);
                        }
                    }
                }
                else
                {
                    float weight = Math.Max(1, side * 0.14);
                    m_Mark.DrawLine(side * 0.18, side * 0.48, side * 0.44, side * 0.74, weight, ink);
                    m_Mark.DrawLine(side * 0.36, side * 0.74, side * 0.84, side * 0.24, weight, ink);
                }
            }
        }

        if (Edit)
        {
            float line = Math.Min(b.InnerH(), s.Line);
            Edit.SetPos(Math.Round(b.PL * sx), Math.Round((b.PT + (b.InnerH() - line) * 0.5) * sy), false);
            Edit.SetSize(Math.Round(b.InnerW() * sx), Math.Round(line * sy), false);
            Edit.SetTextColor(m_Pose.Tint(m_Pose.Foreground));
            Edit.SetTextBold(s.Bold);
            Edit.SetTextItalic(s.Italic);
            Edit.Enable(!node.Disabled && !node.Attr.Contains("readonly"));
            if (Edit.GetText() != node.Value)
                Edit.SetText(node.Value);

            if (restoreFocus)
                SetFocus(Edit);

            if (m_Hint)
            {
                m_Hint.SetPos(Math.Round(b.PL * sx), Math.Round(b.PT * sy), false);
                m_Hint.SetSize(Math.Round(b.InnerW() * sx), Math.Round(b.InnerH() * sy), false);
                m_Hint.SetTextExactSize(Math.Max(1, Math.Round(s.Font * s.Units.TextScale * zoom)));
                m_Hint.SetColor(m_Pose.Tint(0x909fb4bc));
                InputHint(node);
            }
        }

        if (m_Image)
            m_Image.Paint(node, false, m_Pose);
        if (m_Canvas)
            node.CanvasView.Paint(m_Canvas, node, m_Pose);
#ifndef SERVER
        if (m_ItemPreview)
            m_ItemPreview.Paint(node, m_Pose);
        if (PlayerView)
            PlayerView.Paint(node, m_Pose);
        if (node.MapView)
            node.MapView.Paint(Frame, node, m_Pose);
        if (node.VideoView)
            node.VideoView.Paint(Frame, node, m_Pose);
#endif

        if (node.Tag == "li" || node.Tag == "summary")
        {
            bool summary = node.Tag == "summary";
            bool marker = s.ListStyle != "none" && (summary || s.Display == "list-item");
            bool number = !summary && s.ListStyle == "decimal";
            if (m_ListMarker)
                m_ListMarker.Show(marker && number, false);
            if (m_Bullet)
                m_Bullet.Show(marker && !number, false);

            if (marker && number)
            {
                if (!m_ListMarker)
                    m_ListMarker = TextWidget.Cast(g_Game.GetWorkspace().CreateWidgets(s.FontFolder + "text.layout", Frame));

                m_ListMarker.SetTextExactSize(Math.Max(1, Math.Round(s.Font * s.Units.TextScale * zoom)));
                m_ListMarker.SetColor(m_Pose.Tint(m_Pose.Foreground));
                m_ListMarker.SetBold(s.Bold);
                m_ListMarker.SetText(node.ListNumber.ToString() + ".");
                int tw, th;
                m_ListMarker.GetTextSize(tw, th);
                m_ListMarker.SetPos(-tw - Math.Round(s.Font * sx * 0.45), Math.Round(b.PT * sy - s.Font * zoom * 0.5), false);
                m_ListMarker.SetSize(tw + s.Font * zoom, s.Line * sy + s.Font * zoom, false);
                m_ListMarker.SetSort(1, false);
            }
            else if (marker)
            {
                // Disclosure triangles and bullets are absent in some CJK
                // font atlases. Draw them at the first line's center.
                if (!m_Bullet)
                    m_Bullet = CanvasWidget.Cast(g_Game.GetWorkspace().CreateWidgets("DZWebView/gui/canvas.layout", Frame));

                float markSize = Math.Max(1, Math.Round(Math.Max(7, s.Font * 0.65) * zoom));
                float left = -markSize - s.Font * sx * 0.4;
                if (summary)
                    left += b.PL * sx;

                m_Bullet.SetPos(Math.Round(left), Math.Round((b.PT + s.Line * 0.5) * sy - markSize * 0.5), false);
                m_Bullet.SetSize(markSize + 2, markSize + 2, false);
                m_Bullet.SetSort(1, false);
                m_Bullet.Clear();
                int color = m_Pose.Tint(m_Pose.Foreground);
                float center = markSize * 0.5;
                if (summary)
                {
                    float arrowWidth = Math.Max(1, Math.Max(1.5, s.Font * 0.115) * zoom);
                    float reach = markSize * 0.39;
                    float offset = markSize * 0.22;
                    if (node.Parent.Attr.Contains("open"))
                    {
                        m_Bullet.DrawLine(center - reach, center - offset, center + 0.5, center + offset, arrowWidth, color);
                        m_Bullet.DrawLine(center - 0.5, center + offset, center + reach, center - offset, arrowWidth, color);
                    }
                    else
                    {
                        m_Bullet.DrawLine(center - offset, center - reach, center + offset, center + 0.5, arrowWidth, color);
                        m_Bullet.DrawLine(center + offset, center - 0.5, center - offset, center + reach, arrowWidth, color);
                    }
                }
                else
                {
                    float radius = markSize * 0.31;
                    for (int n = 0; n < markSize; n++)
                    {
                        float delta = n + 0.5 - center;
                        if (Math.AbsFloat(delta) >= radius)
                            continue;

                        float outer = Math.Sqrt(radius * radius - delta * delta);
                        if (s.ListStyle == "square")
                            outer = radius;

                        if (s.ListStyle == "circle" && Math.AbsFloat(delta) < radius - 1)
                        {
                            float hole = Math.Sqrt((radius - 1) * (radius - 1) - delta * delta);
                            m_Bullet.DrawLine(center - outer, n + 0.5, center - hole, n + 0.5, 1, color);
                            m_Bullet.DrawLine(center + hole, n + 0.5, center + outer, n + 0.5, 1, color);
                        }
                        else
                            m_Bullet.DrawLine(center - outer, n + 0.5, center + outer, n + 0.5, 1, color);
                    }
                }
            }
        }

        if (m_Labels && !node.IsText())
        {
            foreach (TextWidget label : m_Labels)
                label.Show(false, false);

            if (m_Decorations)
            {
                foreach (Widget decoration : m_Decorations)
                    decoration.Show(false, false);
            }
        }

        ScrollTo(node);
    }

    protected bool Sample(DZWNode node, float delta)
    {
        bool running = false;
        if (m_Transition)
        {
            running = m_Transition.Sample(delta);
            m_Pose.Copy(m_Transition.Current);
            if (!running)
                m_Transition = null;
        }
        else
            m_Pose.Capture(node);

        if (m_Animations)
        {
            foreach (DZWAnimation animation : m_Animations)
            {
                if (animation.Sample(delta, m_Pose))
                    running = true;
            }
        }

        return running;
    }

    // Descendants reuse their last local pose. Their own timelines advance
    // only in the page's GUI queue, never during a parent repaint.
    protected void Repaint(DZWNode node)
    {
        float sx = m_Pose.SX;
        float sy = m_Pose.SY;
        float alpha = m_Pose.Alpha;
        float subX = m_Pose.SubX;
        float subY = m_Pose.SubY;
        bool smooth = m_Pose.Smooth;
        Paint(node, true);
        if (sx == m_Pose.SX && sy == m_Pose.SY && alpha == m_Pose.Alpha && subX == m_Pose.SubX && subY == m_Pose.SubY && smooth == m_Pose.Smooth)
            return;

        foreach (DZWNode child : node.Boxes)
        {
            if (child.Visual && child.Visual.m_Visible && (!child.Style.Fixed || alpha != m_Pose.Alpha))
                child.Visual.Repaint(child);
        }
    }

    bool Tick(DZWNode node, float delta)
    {
        if (!m_Visible || (!m_Transition && !m_Animations))
            return false;

        bool running = Sample(node, delta);
        Repaint(node);
        return running;
    }

    protected void UpdatePaint(DZWNode node, array<DZWNode> active, bool resized)
    {
        DZWStyle s = node.Style;
        DZWBox b = node.Box;
        bool changed = !m_Visible || resized || s != m_Style || m_X != b.X || m_Y != b.Y || m_W != b.W || m_H != b.H;
        // An ancestor may visit every sibling to lay out one changed row.
        // Reuse a clean pose unless an inherited transform or alpha changed.
        if (!changed && !b.VisitChildren && !b.PaintDirty && node.Parent && !node.Parent.Visual.m_PropagatePose)
            return;
        if (changed)
        {
            if (!m_Visible || resized || !s.Transitions)
                m_Transition = null;
            else
            {
                // Unrelated restyles (e.g. a CSS class on a sibling) must
                // not restart an in-flight transition to the same target.
                DZWAppearance origin = m_Pose;
                if (m_Transition)
                {
                    DZWAppearance target = new DZWAppearance;
                    target.Capture(node);
                    if (m_Transition.To.Difference(target, node))
                        origin = m_Transition.Current;
                    else
                        origin = null;
                }

                if (origin && s != m_Style)
                    m_Transition = new DZWTransition(node, origin);
                else if (origin)
                    m_Transition = null;
            }

            m_Motion = false;
            if (s.Animations)
            {
                array<ref DZWAnimation> animations = new array<ref DZWAnimation>;
                // Match names from the right, including repeated names. The
                // clock survives :hover, pause/resume and viewport changes.
                for (int i = s.Animations.Count() - 1; i >= 0; i--)
                {
                    DZWAnimationSpec spec = s.Animations[i];
                    float elapsed = 0;
                    if (m_Animations)
                    {
                        for (int j = m_Animations.Count() - 1; j >= 0; j--)
                        {
                            if (m_Animations[j].Spec.Name == spec.Name)
                            {
                                elapsed = m_Animations[j].Elapsed;
                                m_Animations.RemoveOrdered(j);
                                break;
                            }
                        }
                    }

                    DZWAnimation animation = new DZWAnimation(node, spec, elapsed);
                    if (animation.Mask & DZWAppearance.GEOMETRY)
                        m_Motion = true;

                    animations.InsertAt(animation, 0);
                }

                m_Animations = animations;
            }
            else
                m_Animations = null;

            if (Sample(node, 0))
            {
                if (active.Find(node) < 0)
                    active.Insert(node);
            }
            else if (m_Style && (m_Style.Transitions || m_Style.Animations))
                active.RemoveItem(node);
        }

        float sx = m_Pose.SX;
        float sy = m_Pose.SY;
        float alpha = m_Pose.Alpha;
        float subX = m_Pose.SubX;
        float subY = m_Pose.SubY;
        bool smooth = m_Pose.Smooth;
        Paint(node, changed);
        m_PropagatePose = sx != m_Pose.SX || sy != m_Pose.SY || alpha != m_Pose.Alpha || subX != m_Pose.SubX || subY != m_Pose.SubY || smooth != m_Pose.Smooth;
        if (m_PropagatePose)
            b.VisitChildren = true;
    }

    protected void Hide(DZWNode node, array<DZWNode> active)
    {
        if (Layer)
            Layer.Detach();
#ifndef SERVER
        if (m_ItemPreview)
            m_ItemPreview.Clear();
        if (PlayerView)
            PlayerView.Clear();
        if (node.VideoView)
            node.VideoView.Hide();
#endif
        Frame.Show(false, false);
        m_Visible = false;
        if (m_Transition || m_Animations)
            active.RemoveItem(node);

        m_Transition = null;
        m_Animations = null;
        node.Box.VisitChildren = true;
        foreach (DZWNode child : node.Boxes)
        {
            if (child.Visual && child.Visual.m_Visible)
                child.Visual.Hide(child, active);
        }
    }

#ifndef SERVER
    void SyncProjection(DZWNode node, bool subtree = false)
    {
        if (m_ItemPreview)
            m_ItemPreview.SyncLayer();
        else if (PlayerView && PlayerView.Preview)
            DZWLayer.SyncNative(PlayerView.Preview, 1);
        else if (node.MapView && node.MapView.Control)
            DZWLayer.SyncNative(node.MapView.Control, 2);
        else if (subtree)
        {
            foreach (DZWNode child : node.Children)
            {
                if (child.Projects && child.Visual && !child.Style.Fixed)
                    child.Visual.SyncProjection(child, true);
            }
        }
    }
#endif

    protected void Mount(DZWNode node, Widget parent, DZWDocument page)
    {
        DZWStyle style = node.Style;
        // Reparent the retained frame, including any native controls.
        if (style.Fixed && (!Layer || !Layer.Fixed))
            page.Root.Visual.Frame.AddChild(Frame, false);
        else if (!style.Fixed && Layer && Layer.Fixed)
        {
            parent.AddChild(Frame, false);
            Layer.Placed = false;
        }

        if (style.Fixed || style.Sort >= DZWLayer.FIRST_INDEXED)
        {
            if (!Layer)
                Layer = new DZWLayer(node);
            Layer.Bind(page, node);
        }
        else if (Layer)
        {
            Layer.Fixed = false;
            Layer = null;
            Frame.SetSort(style.Sort, false);
        }
    }

    static void Render(DZWNode node, Widget parent, DZWDocument page, bool resized, bool scrolling = false)
    {
        DZWStyle style = node.Style;
        if (style.Display == "none" || style.Invisible || node.Tag == "br")
        {
            if (node.Visual && node.Visual.m_Visible)
                node.Visual.Hide(node, page.Animated);

            return;
        }

        DZWVisual visual = node.Visual;
        bool mountedLayer;
        if (!visual)
        {
            if (style.Fixed)
            {
                parent = page.Root.Visual.Frame;
                mountedLayer = scrolling;
            }
            node.Visual = new DZWVisual(parent, node);
            visual = node.Visual;
            if (style.Fixed || style.Sort >= DZWLayer.FIRST_INDEXED)
            {
                visual.Layer = new DZWLayer(node);
                visual.Layer.Bind(page, node);
            }
        }
        else if (visual.m_Style != style || !visual.m_Visible)
        {
            if (visual.Layer || style.Fixed || style.Sort >= DZWLayer.FIRST_INDEXED)
                visual.Mount(node, parent, page);
            else if (!visual.m_Style || visual.m_Style.Sort != style.Sort)
                visual.Frame.SetSort(style.Sort, false);
        }
        else if (visual.Layer && visual.Layer.Projects != node.Projects)
            visual.Layer.Bind(page, node);

#ifndef SERVER
        bool syncNative = node.Projects && (visual.m_Style != style || !visual.m_Visible);
#endif
        visual.UpdatePaint(node, page.Animated, resized);
#ifndef SERVER
        if (syncNative)
            visual.SyncProjection(node);
#endif
        if (node.Box.VisitChildren)
        {
            node.Box.VisitChildren = false;
            visual.RenderChildren(node, page, resized, scrolling);
            visual.m_PropagatePose = false;
        }
        // A virtual row can remount during ScrollTo. The scroll container's
        // own Update does not reach the layer's separate native branch.
        if (mountedLayer)
            visual.Frame.Update();
    }

    // An opt-in scroll list retains its layout, values and selectors in the
    // DOM, but only allocates widgets near the viewport or for focused rows.
    protected void ReleaseRow(DZWNode node, array<DZWNode> active)
    {
#ifndef SERVER
        if (node.MapView)
            node.MapView.Release();
        if (node.VideoView)
            node.VideoView.Release();
#endif
        if (node.Visual.m_Transition || node.Visual.m_Animations)
            active.RemoveItem(node);

        node.Visual = null;
        node.Box.VisitChildren = true;
        node.Box.PaintDirty = true;
        foreach (DZWNode child : node.Boxes)
        {
            if (child.Visual)
                ReleaseRow(child, active);
        }
    }

    void RenderChildren(DZWNode node, DZWDocument page, bool resized, bool scrolling)
    {
        DZWBox b = node.Box;
        float extra = b.InnerH() * 0.25;
        float start = b.ScrollY - extra;
        float end = b.ScrollY + b.InnerH() + extra;
        foreach (DZWNode child : node.Boxes)
        {
            if (b.Windowed && !child.Style.Fixed && child.Style.Values.Get("content-visibility") == "auto" && !child.FocusWithin)
            {
                float top = child.Box.Y + child.Box.StickyShift;
                if (top > end || top + child.Box.H < start)
                {
                    if (child.Visual)
                    {
                        // Read native map positions while the row is still attached.
                        Widget row = child.Visual.Frame;
                        ReleaseRow(child, page.Animated);
                        row.Unlink();
                    }

                    continue;
                }
            }

            Render(child, m_Children, page, resized, scrolling);
        }
    }
}
