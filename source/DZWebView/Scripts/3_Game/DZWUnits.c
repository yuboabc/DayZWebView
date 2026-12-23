class DZWUnits
{
    float Width;
    float Height;
    float RootSize = 16;
    float TextScale = 1;

    // Percentages are resolved against the containing block at layout time.
    float Pixels(string value, float basis, float font, float fallback = 0)
    {
        int length = value.Length();
        if (length == 0 || value == "auto" || value == "none" || value == "normal")
            return fallback;

        if ((value.IndexOf("clamp(") == 0 || value.IndexOf("min(") == 0 || value.IndexOf("max(") == 0) && length > 5)
        {
            int open = value.IndexOf("(");
            array<string> args = new array<string>;
            DZWSource.SplitCSS(value.Substring(open + 1, length - open - 2), ",", args);
            if (!args.Count())
                return fallback;

            float result = Pixels(args[0], basis, font);
            if (open == 5)
            {
                if (args.Count() != 3)
                    return fallback;

                return Math.Max(result, Math.Min(Pixels(args[1], basis, font), Pixels(args[2], basis, font)));
            }

            bool smallest = value.IndexOf("min(") == 0;
            for (int i = 1; i < args.Count(); i++)
            {
                float next = Pixels(args[i], basis, font);
                if (smallest)
                    result = Math.Min(result, next);
                else
                    result = Math.Max(result, next);
            }

            return result;
        }

        if ((value.IndexOf("calc(") == 0 && length > 6) || (value.Get(0) == "(" && length > 2))
        {
            int first = value.IndexOf("(") + 1;
            array<string> terms = new array<string>;
            DZWSource.SplitCSS(value.Substring(first, length - first - 1), " ", terms);
            float total = 0;
            float product = 0;
            string op = "+";
            foreach (string term : terms)
            {
                if (term == "+" || term == "-" || term == "*" || term == "/")
                {
                    op = term;
                    continue;
                }

                float val = Pixels(term, basis, font);
                if (op == "*")
                    product *= val;
                else if (op == "/")
                {
                    if (val == 0)
                        return fallback;

                    product /= val;
                }
                else
                {
                    total += product;
                    product = val;
                    if (op == "-")
                        product = -val;
                }
            }

            return total + product;
        }

        if (value.Get(length - 1) == "%")
        {
            if (basis < 0)
                return fallback;

            return basis * value.Substring(0, length - 1).ToFloat() * 0.01;
        }

        if (length >= 3 && value.Substring(length - 3, 3) == "rem")
            return RootSize * value.Substring(0, length - 3).ToFloat();

        if (length > 4)
        {
            string suffix = value.Substring(length - 4, 4);
            if (suffix == "vmin")
                return Math.Min(Width, Height) * 0.01 * value.Substring(0, length - 4).ToFloat();
            if (suffix == "vmax")
                return Math.Max(Width, Height) * 0.01 * value.Substring(0, length - 4).ToFloat();
        }

        if (length >= 2)
        {
            string unit = value.Substring(length - 2, 2);
            if (unit == "px" || unit == "em" || unit == "vw" || unit == "vh")
            {
                float amount = value.Substring(0, length - 2).ToFloat();
                switch (unit)
                {
                    case "px": return amount;
                    case "em": return font * amount;
                    case "vw": return Width * 0.01 * amount;
                    case "vh": return Height * 0.01 * amount;
                }
            }
        }

        return value.ToFloat();
    }

    protected static int Channel(string raw, float scale)
    {
        if (raw.Contains("%"))
            scale = 2.55;

        return Math.Clamp(Math.Round(raw.ToFloat() * scale), 0, 255);
    }

    static int Color(string value, int fallback)
    {
        value.ToLower();
        switch (value)
        {
            case "": return fallback;
            case "currentcolor": return fallback;
            case "transparent": return 0;
            case "black": return 0xff000000;
            case "white": return 0xffffffff;
            case "red": return 0xffff0000;
            case "green": return 0xff008000;
            case "blue": return 0xff0000ff;
            case "gray":
            case "grey": return 0xff808080;
            case "yellow": return 0xffffff00;
            case "silver": return 0xffc0c0c0;
            case "orange": return 0xffffa500;
            case "lime": return 0xff00ff00;
            case "navy": return 0xff000080;
            case "maroon": return 0xff800000;
            case "purple": return 0xff800080;
            case "olive": return 0xff808000;
            case "aqua":
            case "cyan": return 0xff00ffff;
            case "teal": return 0xff008080;
            case "fuchsia":
            case "magenta": return 0xffff00ff;
        }

        if (value.IndexOf("#") == 0)
        {
            string hex = value.Substring(1, value.Length() - 1);
            if (hex.Length() == 3 || hex.Length() == 4)
            {
                string expanded;
                for (int i = 0; i < hex.Length(); i++)
                    expanded += hex.Get(i) + hex.Get(i);

                hex = expanded;
            }

            // CSS is RRGGBBAA, DayZ takes AARRGGBB.
            if (hex.Length() == 6)
                return 0xff000000 | ("0x" + hex).HexToInt();

            if (hex.Length() == 8)
            {
                int rgb = ("0x" + hex.Substring(0, 6)).HexToInt();
                int alpha = ("0x" + hex.Substring(6, 2)).HexToInt();
                return (alpha << 24) | rgb;
            }
        }

        bool hsl = value.IndexOf("hsl(") == 0 || value.IndexOf("hsla(") == 0;
        if (hsl || value.IndexOf("rgb(") == 0 || value.IndexOf("rgba(") == 0)
        {
            int start = value.IndexOf("(") + 1;
            if (value.Length() <= start)
                return fallback;

            array<string> channels = new array<string>;
            string args = value.Substring(start, value.Length() - start - 1);
            args.Replace(",", " ");
            args.Replace("/", " ");
            args.Split(" ", channels);
            if (channels.Count() == 3 || channels.Count() == 4)
            {
                int a = 255;
                if (channels.Count() == 4)
                    a = Channel(channels[3], 255);

                if (!hsl)
                    return ARGB(a, Channel(channels[0], 1), Channel(channels[1], 1), Channel(channels[2], 1));

                float hue = channels[0].ToFloat() / 360;
                if (channels[0].Contains("turn"))
                    hue = channels[0].ToFloat();

                hue = (hue - Math.Floor(hue)) * 6;
                float sat = Math.Clamp(channels[1].ToFloat() * 0.01, 0, 1);
                float light = Math.Clamp(channels[2].ToFloat() * 0.01, 0, 1);
                float chroma = sat * (1 - Math.AbsFloat(2 * light - 1));
                float baseValue = light - chroma * 0.5;
                float r = Math.Clamp(Math.AbsFloat(hue - 3) - 1, 0, 1);
                float g = Math.Clamp(2 - Math.AbsFloat(hue - 2), 0, 1);
                float b = Math.Clamp(2 - Math.AbsFloat(hue - 4), 0, 1);
                return ARGB(a, Math.Round(255 * (baseValue + r * chroma)), Math.Round(255 * (baseValue + g * chroma)), Math.Round(255 * (baseValue + b * chroma)));
            }
        }

        return fallback;
    }
}
