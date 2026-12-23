modded class PlayerBase
{
#ifdef SERVER
    protected int m_DCINext[3];
    protected ref DCRCheckInState m_DCIRecent;
#else
    protected int m_DCIRequestId;
    protected ref DCRCheckInState m_DCIResponse;

    void DCIRequest(int action, int expectedDate)
    {
        m_DCIRequestId++;
        m_DCIResponse = null;
        ScriptRPC request = new ScriptRPC;
        request.Write(m_DCIRequestId);
        request.Write(action);
        request.Write(expectedDate);
        request.Send(this, DCRCheckInRPC.REQUEST, true, null);
    }

    DCRCheckInState DCIResponse()
    {
        return m_DCIResponse;
    }
#endif

    override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx)
    {
        super.OnRPC(sender, rpc_type, ctx);

        int requestId;
        string payload;
        string errorText;
        DCRCheckInState state;
#ifdef SERVER
        if (rpc_type != DCRCheckInRPC.REQUEST || !sender || sender.GetPlayer() != this)
            return;

        int action, expectedDate;
        if (!ctx.Read(requestId) || !ctx.Read(action) || !ctx.Read(expectedDate))
            return;

        if (action < DCRCheckInAction.READ || action > DCRCheckInAction.PREMIUM)
            return;

        // Keep the two claims independent. A rapid refresh still needs a reply
        // with the new request ID, without reading the same file again.
        int now = g_Game.GetTime();
        if (m_DCIRecent && now < m_DCINext[action])
        {
            state = m_DCIRecent;
            if (state.Today > 0)
            {
                state.Granted = 0;
                state.Message = "";
                if (action != DCRCheckInAction.READ)
                    state.Message = "操作太快，请稍后再试。";
            }
        }
        else
        {
            m_DCINext[action] = now + 500;
            state = new DCRCheckInState;
            DCRCheckInService.Respond(this, sender, action, expectedDate, state);
            m_DCIRecent = state;
        }

        if (!JsonFileLoader<DCRCheckInState>.MakeData(state, payload, errorText, false))
        {
            Print("[DailyCheckIn] " + errorText);
            return;
        }

        ScriptRPC reply = new ScriptRPC;
        reply.Write(requestId);
        reply.Write(payload);
        reply.Send(this, DCRCheckInRPC.RESPONSE, true, sender);
#else
        if (rpc_type != DCRCheckInRPC.RESPONSE || this != g_Game.GetPlayer())
            return;
        if (!ctx.Read(requestId) || requestId != m_DCIRequestId || !ctx.Read(payload))
            return;

        state = new DCRCheckInState;
        if (!JsonFileLoader<DCRCheckInState>.LoadData(payload, state, errorText))
        {
            Print("[DailyCheckIn] " + errorText);
            return;
        }
        m_DCIResponse = state;
#endif
    }
}
