#ifdef SERVER
class DCRCheckInReward
{
    string Item;
    string Label;
    int Count = 1;

    void DCRCheckInReward(string itemType = "", string title = "", int amount = 1)
    {
        Item = itemType;
        Label = title;
        Count = amount;
    }

    string Icon()
    {
        switch (Item)
        {
            case "BandageDressing": return "bandage";
            case "TunaCan": return "tuna";
            case "SodaCan_Cola": return "cola";
            case "Battery9V": return "battery";
            case "SewingKit": return "sewing";
            case "PeachesCan": return "peaches";
            case "DuctTape": return "tape";
            case "TacticalBaconCan": return "bacon";
            case "HuntingKnife": return "knife";
            case "TetracyclineAntibiotics": return "pills";
            case "Compass": return "compass";
            case "LeatherSewingKit": return "leather";
            case "Whetstone": return "stone";
            case "WeaponCleaningKit": return "cleaning";
        }
        return "supply";
    }

    string Caption()
    {
        if (Count > 1)
            return Label + " ×" + Count.ToString();
        return Label;
    }
}

class DCRCheckInSettings
{
    // Public UI only. Existing settings files can omit this field.
    string PageURL = "http://127.0.0.1:18647/gui/pages/daily-check-in/index.html";

    // Steam64 => last valid server date (YYYYMMDD, inclusive). 0 means no expiry.
    ref map<string, int> PremiumUntil = new map<string, int>;
    ref array<ref DCRCheckInReward> Normal = new array<ref DCRCheckInReward>;
    ref array<ref DCRCheckInReward> Premium = new array<ref DCRCheckInReward>;

    void Defaults()
    {
        // Day 1 of each calendar month starts at the first entry of each list.
        Normal.Insert(new DCRCheckInReward("BandageDressing", "医用绷带"));
        Normal.Insert(new DCRCheckInReward("TunaCan", "金枪鱼罐头"));
        Normal.Insert(new DCRCheckInReward("SodaCan_Cola", "罐装可乐"));
        Normal.Insert(new DCRCheckInReward("Battery9V", "9V 电池"));
        Normal.Insert(new DCRCheckInReward("SewingKit", "针线包"));
        Normal.Insert(new DCRCheckInReward("PeachesCan", "黄桃罐头"));
        Normal.Insert(new DCRCheckInReward("DuctTape", "强力胶带"));

        Premium.Insert(new DCRCheckInReward("TacticalBaconCan", "培根罐头", 2));
        Premium.Insert(new DCRCheckInReward("HuntingKnife", "猎刀"));
        Premium.Insert(new DCRCheckInReward("TetracyclineAntibiotics", "四环素片"));
        Premium.Insert(new DCRCheckInReward("Compass", "指南针"));
        Premium.Insert(new DCRCheckInReward("LeatherSewingKit", "皮革修补包"));
        Premium.Insert(new DCRCheckInReward("Whetstone", "磨刀石"));
        Premium.Insert(new DCRCheckInReward("WeaponCleaningKit", "武器清洁包"));
    }

    bool ValidRewards(array<ref DCRCheckInReward> rewards, string group)
    {
        if (!rewards || !rewards.Count() || rewards.Count() > 31)
        {
            Print("[DailyCheckIn] " + group + " must have 1 to 31 entries.");
            return false;
        }

        foreach (int index, DCRCheckInReward reward : rewards)
        {
            if (!reward || reward.Item.Trim() == "" || reward.Label.Trim() == "" || reward.Count < 1 || reward.Count > 10)
            {
                Print("[DailyCheckIn] Invalid " + group + " reward at index " + index.ToString());
                return false;
            }
            if (!g_Game.ConfigIsExisting("CfgVehicles " + reward.Item) && !g_Game.ConfigIsExisting("CfgWeapons " + reward.Item) && !g_Game.ConfigIsExisting("CfgMagazines " + reward.Item))
            {
                Print("[DailyCheckIn] Unknown item " + reward.Item + " in " + group + "[" + index.ToString() + "]");
                return false;
            }
        }
        return true;
    }
}
#endif
