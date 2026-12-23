#ifdef SERVER
// Only the dedicated server reads the whitelist, writes progress and creates items.
class DCRCheckInService
{
    static const string DIRECTORY = "$profile:DailyCheckIn";
    protected static ref DCRCheckInSettings m_Settings;

    static void Start()
    {
        m_Settings = null;
        string configPath = DIRECTORY + "\\settings.json";
        string errorText;
        DCRCheckInSettings settings = new DCRCheckInSettings;
        if (!FileExist(configPath))
        {
            MakeDirectory(DIRECTORY);
            settings.Defaults();
            if (!JsonFileLoader<DCRCheckInSettings>.SaveFile(configPath, settings, errorText))
            {
                Print("[DailyCheckIn] " + errorText);
                return;
            }
        }
        else if (!JsonFileLoader<DCRCheckInSettings>.LoadFile(configPath, settings, errorText))
        {
            Print("[DailyCheckIn] " + errorText);
            return;
        }

        if (!settings || !settings.PremiumUntil || !settings.ValidRewards(settings.Normal, "Normal") || !settings.ValidRewards(settings.Premium, "Premium"))
        {
            Print("[DailyCheckIn] Correct settings.json and restart the server.");
            return;
        }

        settings.PageURL.TrimInPlace();
        m_Settings = settings;
        Print("[DailyCheckIn] Loaded " + configPath);
    }

    static void Respond(PlayerBase player, PlayerIdentity owner, int action, int expectedDate, DCRCheckInState state)
    {
        if (!m_Settings)
        {
            state.Message = "签到服务配置不可用，请联系管理员。";
            return;
        }

        // Real server time, independent of the accelerated in-game world clock.
        int year, month, day, hour, minute, second;
        GetYearMonthDay(year, month, day);
        GetHourMinuteSecond(hour, minute, second);

        string uid = owner.GetId();
        if (uid == "")
        {
            state.Message = "未取得玩家身份，请重新连接。";
            return;
        }
        uid.Replace("/", "-");
        string monthKey = year.ToString() + DCRCheckInCalendar.TwoDigits(month);
        string path = DIRECTORY + "\\" + monthKey + "_" + uid + ".json";
        DCRCheckInRecord record = new DCRCheckInRecord;
        string errorText;
        if (FileExist(path))
        {
            if (!JsonFileLoader<DCRCheckInRecord>.LoadFile(path, record, errorText) || !record || !record.NormalDays || !record.PremiumDays)
            {
                Print("[DailyCheckIn] Cannot load monthly record " + path + " " + errorText);
                state.Message = "签到记录读取失败，请联系管理员。";
                return;
            }
        }

        state.PageURL = m_Settings.PageURL;
        state.Year = year;
        state.Month = month;
        state.Today = day;
        state.SecondsToReset = 86400 - hour * 3600 - minute * 60 - second;
        state.NormalDays = record.NormalDays;
        state.PremiumDays = record.PremiumDays;

        string steamId = owner.GetPlainId();
        if (steamId != "" && m_Settings.PremiumUntil.Contains(steamId))
        {
            state.PremiumUntil = m_Settings.PremiumUntil.Get(steamId);
            state.Eligible = state.PremiumUntil == 0 || state.PremiumUntil >= state.DateKey();
        }
        foreach (DCRCheckInReward normalItem : m_Settings.Normal)
        {
            state.NormalRewards.Insert(normalItem.Caption());
            state.NormalIcons.Insert(normalItem.Icon());
        }
        foreach (DCRCheckInReward premiumItem : m_Settings.Premium)
        {
            state.PremiumRewards.Insert(premiumItem.Caption());
            state.PremiumIcons.Insert(premiumItem.Icon());
        }

        if (action == DCRCheckInAction.READ)
            return;

        // A click from yesterday must never be applied to the new day's schedule.
        if (expectedDate != state.DateKey())
        {
            state.Message = "日期已更新，请确认今天的奖励后再签到。";
            return;
        }
        if (!player.IsAlive() || player.IsUnconscious() || player.IsRestrained())
        {
            state.Message = "当前角色状态无法领取。";
            return;
        }
        if (action == DCRCheckInAction.PREMIUM && !state.Eligible)
        {
            state.Message = "尚未开通高级签到，普通签到仍可使用。";
            return;
        }
        if (state.Claimed(action, day))
        {
            state.Message = "这一档奖励今天已经领取。";
            return;
        }

        DCRCheckInReward reward;
        array<int> received;
        if (action == DCRCheckInAction.PREMIUM)
        {
            reward = m_Settings.Premium[(day - 1) % m_Settings.Premium.Count()];
            received = record.PremiumDays;
        }
        else
        {
            reward = m_Settings.Normal[(day - 1) % m_Settings.Normal.Count()];
            received = record.NormalDays;
        }

        // Only items created by this request can be rolled back. Never drop loot on failure.
        array<EntityAI> created = new array<EntityAI>;
        for (int i = 0; i < reward.Count; i++)
        {
            EntityAI item = player.GetInventory().CreateInInventory(reward.Item);
            if (!item)
            {
                state.Message = "物品无法放入，请腾出物品栏或双手后重试。";
                break;
            }
            created.Insert(item);
        }

        if (created.Count() == reward.Count)
        {
            received.Insert(day);
            if (JsonFileLoader<DCRCheckInRecord>.SaveFile(path, record, errorText))
            {
                state.Granted = action;
                state.Message = "已领取 " + reward.Caption() + "，请在物品栏查看。";
                Print("[DailyCheckIn] " + uid + " date=" + state.DateKey().ToString() + " tier=" + action.ToString() + " item=" + reward.Item + " count=" + reward.Count.ToString());
                return;
            }
            received.Remove(received.Count() - 1);
            Print("[DailyCheckIn] " + errorText);
            state.Message = "记录保存失败，奖励未发放，请稍后重试。";
        }

        foreach (EntityAI rollback : created)
            g_Game.ObjectDelete(rollback);
    }
}
#endif
