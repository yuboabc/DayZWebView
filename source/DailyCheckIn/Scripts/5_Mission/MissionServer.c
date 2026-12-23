#ifdef SERVER
modded class MissionServer
{
    override void OnMissionStart()
    {
        super.OnMissionStart();
        DCRCheckInService.Start();
    }
}
#endif
