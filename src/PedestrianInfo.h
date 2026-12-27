#pragma once

// Pedestrian types
enum ePedestrianType
{
    ePedestrianType_Player1,
    ePedestrianType_Player2,
    ePedestrianType_Player3,
    ePedestrianType_Player4,
    ePedestrianType_Civilian,
    ePedestrianType_Police,
    ePedestrianType_HareKrishnasGang,
    ePedestrianType_Medical,
    ePedestrianType_Fireman,
    ePedestrianType_COUNT
};

decl_enum_strings(ePedestrianType);

// Pedestrians of one team do not hurt each other with weapons
enum ePedestrianTeam
{
    ePedestrianTeam_None,
    ePedestrianTeam_Enemies,
    ePedestrianTeam_Friends, // they are on side of players
};

enum PedestrianFearFlags
{
    PedestrianFearFlags_None = 0,
    PedestrianFearFlags_Players = BIT(0),
    PedestrianFearFlags_Police = BIT(1),
    PedestrianFearFlags_GunShots = BIT(2),
    PedestrianFearFlags_Explosions = BIT(3),
    PedestrianFearFlags_DeadPeds = BIT(4),
    PedestrianFearFlags_CarsOnPavement = BIT(5),
};

decl_enum_as_flags(PedestrianFearFlags);

// Contains properties for specific pedestrian type
struct PedestrianInfo
{
public:
    PedestrianInfo() = default;

    // Load pedestrian info from json node
    bool SetupFromConfg(cxx::json_document_node configNode);

    // Reset pedestrian info to default state
    void Clear();

    // Whether pedestrian has specific fears
    bool HasFear_Players() const
    {
        return (mFearFlags & PedestrianFearFlags_Players) > 0;
    }
    bool HasFear_Police() const
    {
        return (mFearFlags & PedestrianFearFlags_Police) > 0;
    }
    bool HasFear_GunShots() const
    {
        return (mFearFlags & PedestrianFearFlags_GunShots) > 0;
    }
    bool HasFear_Explosions() const
    {
        return (mFearFlags & PedestrianFearFlags_Explosions) > 0;
    }
    bool HasFear_DeadPeds() const
    {
        return (mFearFlags & PedestrianFearFlags_DeadPeds) > 0;
    }

    void AddFears(PedestrianFearFlags fearFlags);
    void RemoveFears(PedestrianFearFlags fearFlags);

public:
    ePedestrianType mTypeID = ePedestrianType_Civilian;
    PedestrianFearFlags mFearFlags = PedestrianFearFlags_None;
    int mRemapIndex = NO_REMAP;
    std::vector<int> mRemaps; // civilians only, each new one gets next remap
};