class DCRCheckInCalendar
{
    static int MonthLength(int year, int month)
    {
        if (month == 2)
        {
            if (year % 400 == 0 || (year % 4 == 0 && year % 100 != 0))
                return 29;
            return 28;
        }
        if (month == 4 || month == 6 || month == 9 || month == 11)
            return 30;
        return 31;
    }

    // Gregorian calendar, Monday = 0. The calendar accounts for leading blanks.
    static int FirstColumn(int year, int month)
    {
        if (month < 3)
        {
            month += 12;
            year--;
        }
        int h = 1 + (13 * (month + 1)) / 5 + year + year / 4 - year / 100 + year / 400;
        return (h + 5) % 7;
    }

    static string TwoDigits(int value)
    {
        if (value < 10)
            return "0" + value.ToString();
        return value.ToString();
    }
}
