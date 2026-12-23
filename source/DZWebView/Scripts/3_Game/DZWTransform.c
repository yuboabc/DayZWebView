// Layout coordinates remain in CSS pixels. A transform is composed at paint
// time so that other flex/grid items keep their original position and size.
class DZWTransform
{
    float OffsetX;
    float OffsetY;
    float Angle;
    float ScaleX = 1;
    float ScaleY = 1;
    float IndividualX = 1;
    float IndividualY = 1;

    void ReadScale(string raw, DZWUnits units, int font)
    {
        IndividualX = 1;
        IndividualY = 1;
        if (raw == "" || raw == "none")
            return;

        array<string> factors = new array<string>;
        DZWStyle.Words(raw, factors);
        if (factors.Count())
        {
            IndividualX = Math.Max(0, units.Pixels(factors[0], 1, font, 1));
            IndividualY = IndividualX;
            if (factors.Count() > 1)
                IndividualY = Math.Max(0, units.Pixels(factors[1], 1, font, 1));
        }
    }

    void ReadTransform(string raw, DZWUnits units, DZWBox box, int font)
    {
        OffsetX = 0;
        OffsetY = 0;
        Angle = 0;
        ScaleX = 1;
        ScaleY = 1;
        if (raw == "" || raw == "none")
            return;

        array<string> functions = new array<string>;
        DZWStyle.Words(raw, functions);
        foreach (string fn : functions)
        {
            int open = fn.IndexOf("(");
            if (open < 1 || fn.Length() <= open + 2)
                continue;

            string op = fn.Substring(0, open);
            op.ToLower();
            string body = fn.Substring(open + 1, fn.Length() - open - 2).Trim();
            if (op == "rotate" || op == "rotatez")
            {
                float rotation = body.ToFloat();
                if (body.Contains("turn"))
                    rotation *= 360;
                else if (body.Contains("rad"))
                    rotation *= Math.RAD2DEG;

                Angle += rotation;
                continue;
            }

            array<string> args = new array<string>;
            if (body.Contains(","))
                DZWSource.SplitCSS(body, ",", args);
            else
                DZWStyle.Words(body, args);

            if (!args.Count())
                continue;

            if (op == "scale" || op == "scalex" || op == "scaley" || op == "scale3d")
            {
                float factor = Math.Max(0, units.Pixels(args[0], 1, font, 1));
                if (op != "scaley")
                    ScaleX *= factor;
                if (op != "scalex")
                {
                    if (args.Count() > 1)
                        factor = Math.Max(0, units.Pixels(args[1], 1, font, 1));

                    ScaleY *= factor;
                }

                continue;
            }

            float dx = 0;
            float dy = 0;
            if (op == "translatey")
                dy = units.Pixels(args[0], box.H, font);
            else if (op == "translate" || op == "translatex" || op == "translate3d")
            {
                dx = units.Pixels(args[0], box.W, font);
                if (args.Count() > 1)
                    dy = units.Pixels(args[1], box.H, font);
            }

            dx *= ScaleX;
            dy *= ScaleY;
            if (Angle != 0)
            {
                float cosA = Math.Cos(Angle * Math.DEG2RAD);
                float sinA = Math.Sin(Angle * Math.DEG2RAD);
                OffsetX += dx * cosA - dy * sinA;
                OffsetY += dx * sinA + dy * cosA;
            }
            else
            {
                OffsetX += dx;
                OffsetY += dy;
            }
        }
    }
}
