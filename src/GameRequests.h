#pragma once

//////////////////////////////////////////////////////////////////////////

struct GameRequest_StartMission
{
    std::string mCityId;
    int mMissionSection = 0;
};

struct GameRequest_QuitMission
{
    eMissionResult mResult = eMissionResult_Quit;
};

//////////////////////////////////////////////////////////////////////////

using GameRequest = std::variant<
    GameRequest_StartMission,
    GameRequest_QuitMission
>;