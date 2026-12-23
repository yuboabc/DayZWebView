// The server selects the public UI. Player data stays on the DayZ RPC channel.
class DCRCheckInState
{
    string PageURL;
    int Year;
    int Month;
    int Today;
    int SecondsToReset;
    bool Eligible;
    int PremiumUntil;
    ref array<int> NormalDays = new array<int>;
    ref array<int> PremiumDays = new array<int>;
    ref array<string> NormalRewards = new array<string>;
    ref array<string> PremiumRewards = new array<string>;
    ref array<string> NormalIcons = new array<string>;
    ref array<string> PremiumIcons = new array<string>;
    string Message;
    int Granted;

    int DateKey()
    {
        return Year * 10000 + Month * 100 + Today;
    }

    int DayCount()
    {
        return DCRCheckInCalendar.MonthLength(Year, Month);
    }

    bool Claimed(int tier, int day)
    {
        if (tier == DCRCheckInAction.PREMIUM)
            return PremiumDays.Find(day) >= 0;
        return NormalDays.Find(day) >= 0;
    }

    string RewardIcon(int tier, int day)
    {
        string icon;
        if (tier == DCRCheckInAction.PREMIUM)
            icon = PremiumIcons[(day - 1) % PremiumIcons.Count()];
        else
            icon = NormalIcons[(day - 1) % NormalIcons.Count()];

        return "images/" + icon + "_ca.paa";
    }

    string RewardName(int tier, int day)
    {
        if (tier == DCRCheckInAction.PREMIUM)
            return PremiumRewards[(day - 1) % PremiumRewards.Count()];
        return NormalRewards[(day - 1) % NormalRewards.Count()];
    }
}
