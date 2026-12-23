// Keyframes belong to the sheet. Multiple offsets can refer to the same
// block. Equal offsets cascade in source order, one declaration at a time.
class DZWKey
{
    float Offset;
    ref array<ref DZWDeclaration> Properties = new array<ref DZWDeclaration>;
}

class DZWKeyframes
{
    string Name;
    ref DZWMedia Media;
    ref array<ref DZWKey> Keys = new array<ref DZWKey>;

    bool Parse(string block, DZWStyleSheet sheet)
    {
        if (Name == "" || Name.Contains(" "))
            return false;

        int pos = 0;
        while (pos < block.Length())
        {
            while (pos < block.Length() && DZWSource.Space(block.Get(pos)))
                pos++;

            if (pos == block.Length())
                break;

            int open = block.IndexOfFrom(pos, "{");
            if (open < 0)
                return false;

            int end = DZWSource.Closing(block, open);
            if (end < 0)
                return false;

            array<ref DZWDeclaration> properties = new array<ref DZWDeclaration>;
            if (!sheet.Declarations(DZWSource.Slice(block, open + 1, end - open - 1), properties))
                return false;

            array<string> offsets = new array<string>;
            DZWSource.SplitCSS(DZWSource.Spaces(block.Substring(pos, open - pos)), ",", offsets);
            foreach (string label : offsets)
            {
                float percent = 0;
                if (label == "to")
                    percent = 100;
                else if (label != "from")
                {
                    int length = label.Length();
                    if (length < 2 || label.Get(length - 1) != "%")
                        return false;

                    bool decimal = false;
                    bool digit = false;
                    for (int p = 0; p < length - 1; p++)
                    {
                        string ch = label.Get(p);
                        if (ch == "." && !decimal)
                            decimal = true;
                        else if ("0123456789".Contains(ch))
                            digit = true;
                        else
                            return false;
                    }

                    percent = label.ToFloat();
                    if (!digit || percent > 100)
                        return false;
                }

                float offset = percent * 0.01;
                int index = 0;
                while (index < Keys.Count() && Keys[index].Offset < offset)
                    index++;

                DZWKey frame;
                if (index < Keys.Count() && Keys[index].Offset == offset)
                    frame = Keys[index];
                else
                {
                    frame = new DZWKey;
                    frame.Offset = offset;
                    if (index == Keys.Count())
                        Keys.Insert(frame);
                    else
                        Keys.InsertAt(frame, index);
                }

                foreach (DZWDeclaration item : properties)
                {
                    if (!item.Important)
                        frame.Properties.Insert(item);
                }
            }

            pos = end + 1;
        }

        return true;
    }
}
