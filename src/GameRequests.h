#pragma once

//////////////////////////////////////////////////////////////////////////

struct GameRequest_StartMission
{
    std::string mCityId;
    std::string mMissionId;
};

struct GameRequest_QuitMission
{
};

//////////////////////////////////////////////////////////////////////////

using GameRequest = std::variant<
    GameRequest_StartMission,
    GameRequest_QuitMission
>;