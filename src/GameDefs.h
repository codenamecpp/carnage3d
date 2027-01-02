#pragma once

// most of game constants is mapped to GTA files format so don't change

// side length of block cube, do not change
#define MAP_BLOCK_TEXTURE_DIMS 64
#define MAP_BLOCK_TEXTURE_AREA (MAP_BLOCK_TEXTURE_DIMS * MAP_BLOCK_TEXTURE_DIMS)

#define MAX_MAP_BLOCK_ANIM_FRAMES 32
#define MAX_CAR_DOORS 4
#define MAX_CAR_REMAPS 12
#define MAX_PED_REMAPS 64
#define PED_SPRITE_SET_SIZE 189 // ped sprites in each sprite set
#define NO_REMAP 0 // remaps start at 1
#define MAX_SPRITE_DELTAS 32
// map width and height is same
#define MAP_DIMENSIONS 256
#define MAP_LAYERS_COUNT 6

#define PIXELS_PER_MAP_UNIT (MAP_BLOCK_TEXTURE_DIMS)
#define METERS_PER_MAP_UNIT (4.0f)

#define SPRITE_ZERO_ANGLE 90.0f // all sprites in game are rotated at 90 degrees
#define MAP_SPRITE_SCALE (METERS_PER_MAP_UNIT / PIXELS_PER_MAP_UNIT)
#define FIXED_ONE 65536 // fixed point value of 1, low 16 bits are fraction
#define FIXED_TWO_PI 6.283185308 // rounded
#define FIX16_FULL_TURN 1024 // fix16 angles are 0..1023
#define FIX16_QUARTER_TURN (FIX16_FULL_TURN / 4)
#define FIX16_HALF_TURN (FIX16_FULL_TURN / 2)
#define FIX16_EIGHTH_TURN (FIX16_FULL_TURN / 8)
#define FIX16_SOUTH 0
#define FIX16_EAST FIX16_QUARTER_TURN
#define FIX16_NORTH FIX16_HALF_TURN
#define FIX16_WEST (FIX16_QUARTER_TURN * 3)
#define HUD_SPRITE_SCALE 1.0f
#define CAR_WHEEL_SIZE_W_PX 6
#define CAR_WHEEL_SIZE_H_PX 12

#define GTA_TICKS_PER_SECOND (70.0f / 3.0f)

// timers on screen count a bit slower than real seconds
#define MISSION_TICKS_PER_SECOND 25

// in original gta1 map height levels is counting from top to bottom - 
// 0 is highest and 5 is lowest level
#define INVERT_MAP_LAYER(index) (MAP_LAYERS_COUNT - (index) - 1)

#define GAME_MAX_PLAYERS 4
#define GAME_MAX_WANTED_LEVEL 4
#define GAME_MAX_SCORE 999999999
#define GAME_MAX_LIVES 99
#define GAME_MAX_MISSION_PROCESSES 28

// car sprite deltas - damage
#define CAR_DAMAGE_SPRITE_DELTA_FR 0 // front right
#define CAR_DAMAGE_SPRITE_DELTA_BL 1 // back left
#define CAR_DAMAGE_SPRITE_DELTA_ML 2 // middle left
#define CAR_DAMAGE_SPRITE_DELTA_FL 3 // front left
#define CAR_DAMAGE_SPRITE_DELTA_BR 4 // back right
#define CAR_DAMAGE_SPRITE_DELTA_MR 5 // middle right
#define CAR_WINDSHIELD_CRACK_SPRITE_DELTA 10
#define CAR_DAMAGE_SPRITE_DELTA_MASK \
    ( \
        BIT(CAR_DAMAGE_SPRITE_DELTA_FR) | BIT(CAR_DAMAGE_SPRITE_DELTA_BL) | \
        BIT(CAR_DAMAGE_SPRITE_DELTA_ML) | BIT(CAR_DAMAGE_SPRITE_DELTA_FL) | \
        BIT(CAR_DAMAGE_SPRITE_DELTA_BR) | BIT(CAR_DAMAGE_SPRITE_DELTA_MR) | \
        BIT(CAR_WINDSHIELD_CRACK_SPRITE_DELTA) \
    )

#define CAR_DRIVE_SPRITE_DELTA 11

// car sprite deltas - door 1
#define CAR_DOOR1_SPRITE_DELTA_0 6 // first frame
#define CAR_DOOR1_SPRITE_DELTA_1 7
#define CAR_DOOR1_SPRITE_DELTA_2 8
#define CAR_DOOR1_SPRITE_DELTA_3 9 // last frame

// car sprite deltas - door 2
#define CAR_DOOR2_SPRITE_DELTA_0 11 // first frame
#define CAR_DOOR2_SPRITE_DELTA_1 12 
#define CAR_DOOR2_SPRITE_DELTA_2 13
#define CAR_DOOR2_SPRITE_DELTA_3 14 // last frame

// car sprite deltas - lighting (police car and ambulance have those)
#define CAR_LIGHTING_SPRITE_DELTA_0 15
#define CAR_LIGHTING_SPRITE_DELTA_1 16

#define CAR_DELTA_ANIMS_SPEED 10.0f
#define CAR_DELTA_DRIVING_ANIM_SPEED 18.0f

// forwards
class GameObject;
class Pedestrian;
class Vehicle;
class Projectile;
class Decoration;
class Obstacle;
class Crate;
class Powerup;
class Explosion;

class DebugRenderer;
class HumanPlayer;

// Define weak pointer to game object instance
using GameObjectHandle = cxx::handle<GameObject>;

// Define weak pointer to pedestrian object instance
using PedestrianHandle = cxx::handle<Pedestrian>;

// Define weak pointer to vehicle object instance
using VehicleHandle = cxx::handle<Vehicle>;

// some game objects has null identifier, they are dacals, projectiles and short-lived effects
#define GAMEOBJECT_ID_NULL 0

using GameObjectID = unsigned int; // unique id of gameobject instance in world

enum eGtaGameVersion
{
    eGtaGameVersion_Unknown, // unknown
    eGtaGameVersion_Demo,
    eGtaGameVersion_Full,
    eGtaGameVersion_MissionPack1_London69,
    eGtaGameVersion_MissionPack2_London61,
    eGtaGameVersion_COUNT
};

decl_enum_strings(eGtaGameVersion);

// Remap indices for fonts
enum
{
    FontRemap_Default = 0,
    FontRemap_Red = 1,
    FontRemap_Yellow = 4,
    FontRemap_Green = 5,
    FontRemap_Red2 = 6, // almost same as FontRemap_Red
    FontRemap_Blue = 7,

    FontRemap_MAX = 8
};

enum eSpriteOriginMode: unsigned char
{
    eSpriteOrigin_TopLeft,
    eSpriteOrigin_Center,
};

enum eSpriteOrientation: unsigned char
{
    eSpriteOrientation_N, // +90 degrees
    eSpriteOrientation_E, // 0 degrees, default
    eSpriteOrientation_S // -90 degrees
};

// Object sprites draw prioriry
enum eSpriteDrawOrder: unsigned char
{
    eSpriteDrawOrder_Background,
    
    eSpriteDrawOrder_GroundDecals,
    eSpriteDrawOrder_Corpse,
    eSpriteDrawOrder_TireMarks,
    eSpriteDrawOrder_MapObject,
    eSpriteDrawOrder_Pedestrian,
    eSpriteDrawOrder_CarPassenger,
    eSpriteDrawOrder_Car,
    eSpriteDrawOrder_ConvetibleCarPassenger,
    eSpriteDrawOrder_CarRoof,
    eSpriteDrawOrder_JumpingPedestrian,
    eSpriteDrawOrder_Trees,
    eSpriteDrawOrder_Projectiles,
    eSpriteDrawOrder_Explosion,

    eSpriteDrawOrder_HUD_Background,
    eSpriteDrawOrder_HUD_TextMessages,
    eSpriteDrawOrder_HUD_Arrow,

    eSpriteDrawOrder_Foreground,
};

decl_enum_strings(eSpriteDrawOrder);

// predefined sprite indices - mapped to gta1 values, don't change
enum
{
    // hud
    eSpriteID_Arrow_Pointer = 24,
    eSpriteID_Arrow_AreaDisplayLeft = 25,
    eSpriteID_Arrow_AreaDisplayRight = 26,
    eSpriteID_Arrow_VehicleDisplay = 27,
    eSpriteID_Arrow_Pager = 28,
    eSpriteID_Arrow_PagerFlash = 29,
    eSpriteID_Arrow_SpeechMessage = 35,
    eSpriteID_Arrow_PhoneMessage = 36,
    eSpriteID_Arrow_MobileMessage = 37,
    eSpriteID_Arrow_ArrestMessage = 38,
    eSpriteID_Arrow_HelpMessage = 39,
    eSpriteID_Arrow_KillFrenzy = 40,
    eSpriteID_Arrow_WantedFrame1 = 41,
    eSpriteID_Arrow_WantedFrame2 = 42,
    eSpriteID_Arrow_BonusArmorFrame1 = 43,
    eSpriteID_Arrow_BonusArmorFrame2 = 44,
    eSpriteID_Arrow_BonusKeyFrame1 = 45,
    eSpriteID_Arrow_BonusKeyFrame2 = 46,
    eSpriteID_Arrow_BonusSpeedFrame1 = 47,
    eSpriteID_Arrow_BonusSpeedFrame2 = 48,

    // traffic light
    eSpriteID_TrafficLight_Red = 0,
    eSpriteID_TrafficLight_Green = 1,
    eSpriteID_TrafficLight_Yellow = 2,
    eSpriteID_TrafficLight_Off = 3,
    eSpriteID_TrafficLight_Shadow = 4,

    // train
    eSpriteID_Train_Carriage = 0,
    eSpriteID_Train_FirstCarriage = 1,
    eSpriteID_Train_Wheels = 2,
    eSpriteID_Train_LastWheels = 3,
    eSpriteID_Train_FirstWheels = 4,
};

// gameobject class identifiers
enum eGameObjectClass
{
    eGameObjectClass_Car,
    eGameObjectClass_Pedestrian,
    eGameObjectClass_Projectile,
    eGameObjectClass_Crate,
    eGameObjectClass_Powerup,
    eGameObjectClass_Decoration,
    eGameObjectClass_Obstacle,
    eGameObjectClass_Explosion,
    eGameObjectClass_COUNT,
};

decl_enum_strings(eGameObjectClass);

enum GameObjectFlags: unsigned int
{
    GameObjectFlags_None = 0,
    GameObjectFlags_Invisible = BIT(0),
    GameObjectFlags_CarPart = BIT(1),
    GameObjectFlags_Traffic = BIT(2), // temporary lifetime
    GameObjectFlags_Mission = BIT(3), // belongs to one mission, mission reset removes it
    GameObjectFlags_Startup = BIT(4), // was spawned on game start
    GameObjectFlags_Translucent = BIT(5), // sprite is half see-through
    GameObjectFlags_VehicleHit = BIT(6), // object reacts when vehicle hits it
};

decl_enum_as_flags(GameObjectFlags);

// game object type indices, mapped to gta1 values, types with unknown use have no name
enum
{
    GameObjectType_Null = -1,
    GameObjectType_Tire1 = 0,
    GameObjectType_Tire2 = 1,
    GameObjectType_BinLid = 2,
    GameObjectType_Bin = 3,
    GameObjectType_Cone = 4,
    GameObjectType_Flowers = 5,
    GameObjectType_Barrier = 6,
    GameObjectType_Gravestone1 = 7,
    GameObjectType_Bench = 8,
    GameObjectType_Gravestone2 = 9,
    GameObjectType_Smoke = 10, // tyres and fire
    GameObjectType_SkidMark = 11,
    GameObjectType_BloodSkidMark = 12,
    GameObjectType_Spark = 13,
    GameObjectType_TrainDoors = 14,
    GameObjectType_Blood = 15,
    GameObjectType_MapMarker = 16,
    GameObjectType_DirtSkidMark = 17,
    GameObjectType_Fire1 = 18,
    GameObjectType_Fire2 = 19,
    GameObjectType_Water = 20,
    GameObjectType_Barrier3 = 24,
    GameObjectType_Bumper = 25,
    GameObjectType_Tree1 = 26,
    GameObjectType_Tree2 = 27,
    GameObjectType_Tree3 = 28,
    GameObjectType_Crane = 30,
    GameObjectType_MissileProjectile = 31,
    GameObjectType_Turret = 32,
    GameObjectType_TankGun = 33,
    GameObjectType_TankGunBarrel = 34,
    GameObjectType_Coffin = 35,
    GameObjectType_XCrate = 36,
    GameObjectType_MissileCrate = 37,
    GameObjectType_TankGunWrecked = 38,
    GameObjectType_TankGunBarrelWrecked = 39,
    GameObjectType_Phone = 40,
    GameObjectType_Briefcase = 41,
    GameObjectType_RubbleBigBrick = 43,
    GameObjectType_RubbleStone = 44,
    GameObjectType_RubbleSmallBrick = 45,
    GameObjectType_LFire = 46,
    GameObjectType_DropoffPoint = 47,
    GameObjectType_WaterJet = 48,
    GameObjectType_WaterJetEnd = 49,
    GameObjectType_FireHose = 50,
    GameObjectType_BigSmoke = 51,
    GameObjectType_Exhaust = 53,
    GameObjectType_Splash = 54,
    GameObjectType_FireTruckArm1 = 55,
    GameObjectType_FireTruckArm2 = 56,
    GameObjectType_FireTruckArm3 = 57,
    GameObjectType_FireTruckArm4 = 58,
    GameObjectType_SwatGun = 59,
    GameObjectType_FirstBlood = 63,
    GameObjectType_BloodPool = 64,
    GameObjectType_Smoke2 = 67,
    GameObjectType_TreeTrunk = 68,
    GameObjectType_Barrel2 = 69,
    GameObjectType_TvCamera = 70,
    GameObjectType_BulletProjectile = 74,
    GameObjectType_FireballProjectile = 75,
    GameObjectType_GasCan = 76,
    GameObjectType_BloodSmear = 77,
    GameObjectType_PowerupPistol = 78,
    GameObjectType_PowerupMachineGun = 79,
    GameObjectType_PowerupRocketLauncher = 80,
    GameObjectType_PowerupFlamethrower = 81,
    GameObjectType_PowerupGasCan = 82,
    GameObjectType_PowerupQuestionMark = 83,
    GameObjectType_Crate = 84,
    GameObjectType_CrateExploding = 85,
    GameObjectType_Beachball = 86,
    GameObjectType_Bollard = 87,
    GameObjectType_FlagWaving = 88,
    GameObjectType_Rubbish = 89,
    GameObjectType_HelicopterBlade = 92,
    GameObjectType_RubbishExploding = 93,
    GameObjectType_Helipad = 94,
    GameObjectType_PowerupInfo = 95,
    GameObjectType_PowerupShield = 96,
    GameObjectType_PowerupLightning = 97,
    GameObjectType_PowerupKey = 98,
    GameObjectType_PowerupHeart = 99,
    GameObjectType_PowerupExtra = 100,
    GameObjectType_PowerupCoin = 101,
    GameObjectType_MAX = 102
};

// game object kind from style file, it changes how object moves and collides
enum eGameObjectStatus : unsigned char
{
    eGameObjectStatus_Normal = 0,
    eGameObjectStatus_Ignorable = 1, // lies flat, no collisions
    // 2 not used
    eGameObjectStatus_Invisible = 3,
    // 4 not used
    eGameObjectStatus_Particle = 5, // animation, no collisions
    eGameObjectStatus_CarPart = 6,
    eGameObjectStatus_TimedBomb = 7, // explodes at end of animation
    eGameObjectStatus_Floating = 8,
    eGameObjectStatus_Powerup = 9,
};

// define gameobject type information
struct GameObjectInfo
{
    eGameObjectClass mClassID = eGameObjectClass_COUNT;
    GameObjectFlags mFlags = GameObjectFlags_None;

    // index in the gameobject types table that are loaded with the style data
    int mObjectType = GameObjectType_Null;

    // width, height and depth store the dimensions of the object with respect to collision checking
    // specified in meters
    float mWidth = 0.0f;
    float mHeight = 0.0f;
    float mDepth = 0.0f;

    int mWeight = 0; // 0 to 3, kicked object slides less when it is heavier, 3 does not move
    eGameObjectStatus mStatus = eGameObjectStatus_Normal;
    int mBaseSprite = 0; // first sprite of object frames

    int mLifeDuration = 0; // 0 for infinite, non-zero n for n animation cycles

    SpriteAnimData mAnimationData; // optional
    eSpriteDrawOrder mDrawOrder = eSpriteDrawOrder_MapObject;

public:
    glm::vec3 GetHalfExtents() const { return glm::vec3(mHeight * 0.5f, 0.0f, mWidth * 0.5f); }
};

// map block lid rotation
enum eLidRotation : unsigned char
{
    eLidRotation_0,
    eLidRotation_90,
    eLidRotation_180,
    eLidRotation_270
};

// traffic hint
enum eTrafficHint : unsigned char
{
    eTrafficHint_None,
    eTrafficHint_TrafficLights,
    eTrafficHint_TrainTurnStart,
    eTrafficHint_TrainTurnEnd,
    eTrafficHint_TrainStationStart,
    eTrafficHint_TrainStationEnd,
};

decl_enum_strings(eTrafficHint);

// map block type
enum eBlockType : unsigned short
{
    eBlockType_Side,
    eBlockType_Lid,
    eBlockType_Aux,
    eBlockType_COUNT
};

decl_enum_strings(eBlockType);

enum eSpriteType : unsigned short
{
    eSpriteType_Arrow,
    eSpriteType_Digit,
    eSpriteType_Boat,
    eSpriteType_Box,
    eSpriteType_Bus,
    eSpriteType_Car,
    eSpriteType_Object,
    eSpriteType_Ped,
    eSpriteType_Speedo,
    eSpriteType_Tank,
    eSpriteType_TrafficLight,
    eSpriteType_Train,
    eSpriteType_TrDoor,
    eSpriteType_Bike,
    eSpriteType_Tram,
    eSpriteType_WreckedCar,
    eSpriteType_WBus,
    eSpriteType_Ex,
    eSpriteType_TumCar,
    eSpriteType_TumTruck,
    eSpriteType_Ferry,
    eSpriteType_COUNT
};

decl_enum_strings(eSpriteType);

// tile ground type
enum eGroundType : unsigned char
{
    eGroundType_Air,
    eGroundType_Water,
    eGroundType_Road,
    eGroundType_Pawement,
    eGroundType_Field,
    eGroundType_Building,
    eGroundType_COUNT
};

decl_enum_strings(eGroundType);

// map block face direction
enum eBlockFace : unsigned short
{
    eBlockFace_W, // left
    eBlockFace_E, // right
    eBlockFace_N, // top
    eBlockFace_S, // botom
    eBlockFace_Lid,
    eBlockFace_COUNT
};

using SpriteDeltaBits = unsigned int;
static_assert(sizeof(SpriteDeltaBits) * 8 >= MAX_SPRITE_DELTAS, "Delta bits underlying type is too small, see MAX_SPRITE_DELTAS");

// defines picture rectanle within sprite atlas
struct TextureRegion
{
public:
    TextureRegion() = default;
    TextureRegion(const Point& textureSize)
    {
        SetRegion(textureSize);
    }
    TextureRegion(const Rect& srcRectangle, const Point& textureSize)
    {
        SetRegion(srcRectangle, textureSize);
    }

    // init texture region to partial area
    inline void SetRegion(const Rect& srcRectangle, const Point& textureSize)
    {
        debug_assert(textureSize.x > 0);
        debug_assert(textureSize.y > 0);
        float tcx = (1.0f / textureSize.x);
        float tcy = (1.0f / textureSize.y);
        // compute texture region coordinates
        mRectangle = srcRectangle;
        mU0 = mRectangle.x * tcx;
        mV0 = mRectangle.y * tcy;
        mU1 = (mRectangle.x + mRectangle.w) * tcx;
        mV1 = (mRectangle.y + mRectangle.h) * tcy;
    }
    // init texture region to whole texture area
    inline void SetRegion(const Point& textureSize)
    {
        mRectangle.x = 0;
        mRectangle.y = 0;
        mRectangle.w = textureSize.x;
        mRectangle.h = textureSize.y;
        mU0 = 0.0f;
        mV0 = 0.0f;
        mU1 = 1.0f;
        mV1 = 1.0f;
    }
    // clear texture region
    inline void Clear()
    {
        mRectangle.SetNull();
    }
public:
    Rect mRectangle;

    float mU0, mV0; // texture coords
    float mU1, mV1; // texture coords
};

// defines sprite atlas texture with entries
class Spritesheet final
{
public:
    Spritesheet() = default;
    // clear spritesheet
    inline void Clear()
    {
        mSpritesheetTexture = nullptr;
        mEntries.clear();
    }
public:
    GpuTexture2D* mSpritesheetTexture = nullptr;
    std::vector<TextureRegion> mEntries;
};

// define sprite HLS remap information
struct HLSRemap
{
public:
    HLSRemap() = default;
    HLSRemap(short h, short l, short s)
        : mH(h)
        , mL(l)
        , mS(s)
    {
    }
public:
    short mH, mL, mS;
};

// define map block information
struct MapBlockInfo
{
    // Whether block has any road direction
    bool HasDirection() const { return mUpDirection || mDownDirection || mLeftDirection || mRightDirection; }
    int GetDirectionsCount() const { return mUpDirection + mDownDirection + mLeftDirection + mRightDirection; }

    unsigned char mRemap;

    eGroundType mGroundType = eGroundType_Air;
    eLidRotation mLidRotation = eLidRotation_0;
    eTrafficHint mTrafficHint = eTrafficHint_None;

    unsigned char mFaces[eBlockFace_COUNT]; // stores a value which indicates the correct graphic square to use for that face
        // A value of zero indicates no face - hidden faces must be set to zero

    unsigned char mSlopeType; // 0 = none
        // 1 - 2 = up 26 low, high
        // 3 - 4 = down 26 low, high
        // 5 - 6 = left 26 low, high
        // 7 - 8 = right 26 low, high
        // 9 - 16 = up 7 low - high
        // 17 - 24 = down 7 low - high
        // 25 - 32 = left 7 low - high
        // 33 - 40 = right 7 low - high
        // 41 - 44 = 45 up,down,left,right 

    bool mUpDirection : 1;
    bool mDownDirection : 1;
    bool mLeftDirection : 1;
    bool mRightDirection : 1;

    bool mIsFlat : 1;
    bool mFlipTopBottomFaces : 1;
    bool mFlipLeftRightFaces : 1;
    bool mIsRailway : 1;
};

// define map block anim information
struct BlockAnimationInfo
{
    int mBlock = 0; // the block number
    int mWhich = 0; // the area type ( 0 for side, 1 for lid )
    int mSpeed = 0; // the number of game cycles to display each frame
    int mFrameCount = 0; // the number of auxilliary frames
    int mFrames[MAX_MAP_BLOCK_ANIM_FRAMES]; // an array of block numbers, these refer to aux_block
};

// define car door information
struct CarDoorInfo
{
	short mRpx, mRpy;
	short mObject;
	short mDelta;
};

enum eVehicleClass
{
    eVehicleClass_Bus,
    eVehicleClass_FrontOfJuggernaut,
    eVehicleClass_BackOfJuggernaut,
    eVehicleClass_Motorcycle,
    eVehicleClass_StandardCar,
    eVehicleClass_Train,
    eVehicleClass_Tram,
    eVehicleClass_Boat,
    eVehicleClass_Tank,
    eVehicleClass_COUNT
};

decl_enum_strings(eVehicleClass);

// warning - these values are mapped to gta1, so don't change it
enum eVehicleModel
{
    eVehicle_BeastGTS_1     = 0,
    eVehicle_Bug            = 1,
    eVehicle_Counthash      = 2,
    eVehicle_Bike           = 3,
    eVehicle_Police         = 4,
    eVehicle_Ambulance      = 5,
    eVehicle_RepairVan      = 6,
    eVehicle_Juggernaut     = 7,
    eVehicle_Coach          = 9,
    eVehicle_Train          = 11,
    eVehicle_Tram           = 12,
    eVehicle_Boat           = 13,
    eVehicle_Penetrator_1   = 14,
    eVehicle_Itali          = 17,
    eVehicle_Mundano_1      = 18,
    eVehicle_4x4            = 19,
    eVehicle_Stallion       = 21,
    eVehicle_Taxi           = 22,
    eVehicle_Impaler_1      = 25,
    eVehicle_Jugular        = 26,
    eVehicle_Pickup_1       = 27,
    eVehicle_PorkaTurbo     = 28,
    eVehicle_Cossie         = 29,
    eVehicle_Bulldog        = 31,
    eVehicle_Challenger     = 34,
    eVehicle_Limousine_1    = 35,
    eVehicle_Tank           = 37,
    eVehicle_Superbike      = 41,
    eVehicle_FireTruck      = 42,
    eVehicle_Bus            = 43,
    eVehicle_Tanker         = 44,
    eVehicle_TVVan          = 45,
    eVehicle_TransitVan     = 46,
    eVehicle_ModelCar       = 47,
    eVehicle_Roadster       = 50,
    eVehicle_LoveWagon      = 51,
    eVehicle_BeastGTS_2     = 53,
    eVehicle_Mundano_2      = 54,
    eVehicle_Mamba          = 55,
    eVehicle_Portsmouth     = 58,
    eVehicle_Speeder        = 61,
    eVehicle_Porka          = 62,
    eVehicle_Flamer         = 63,
    eVehicle_Vulture        = 64,
    eVehicle_Pickup_2       = 65,
    eVehicle_ItaliGTO       = 66,
    eVehicle_Regal          = 70,
    eVehicle_MonsterBug     = 71,
    eVehicle_Thunderhead    = 72,
    eVehicle_Panther        = 73,
    eVehicle_Penetrator_2   = 74,
    eVehicle_LeBonham       = 75,
    eVehicle_Stinger        = 76,
    eVehicle_F19            = 77,
    eVehicle_Brigham        = 78,
    eVehicle_StingerZ29     = 79,
    eVehicle_Classic        = 80,
    eVehicle_29Special      = 81,
    eVehicle_ItaliGTB       = 82,
    eVehicle_Hotrod         = 83,
    eVehicle_Limousine_2    = 86,
    eVehicle_Impaler_2      = 87,
    eVehicle_Helicopter     = 88,
    eVehicle_COUNT
};

decl_enum_strings(eVehicleModel);

// define vehicle type information
struct VehicleInfo
{
    glm::vec3 mDimensions; // dimensions of the car with respect to collision checking, meters

    int mSpriteIndex;

    struct // specs, usage is unknown
    { 
        short mWeight;	
        short mMaxSpeed, mMinSpeed;
        short mAcceleration, mBraking;
        short mGrip, mHandling;
    };

    short mRemapsBaseIndex;
    HLSRemap mRemap[MAX_CAR_REMAPS];
    eVehicleClass mClassID; // is a descriptor of the type of car / vehicle
    eVehicleModel mModelID;

    int mTurning;

    int mDamagable;
    int mValue[4];

    struct // physics props
    {
        char mCx, mCy; // pixel co-ordinates of the centre of mass of the car, relative to the graphical centre
        int mMoment; // moment of inertia
        float mMass;
        float mThrust; // 1st gear thrust
        float mTyreAdhesionX, mTyreAdhesionY;
        float mHandbrakeFriction;
        float mFootbrakeFriction;
        float mFrontBrakeBias;
        short mTurnRatio;
        short mDriveWheelOffset;
        short mSteeringWheelOffset;
        float mBackEndSlideValue;
        float mHandbrakeSlideValue;
    };

    bool mConvertible;
    bool mExtraDrivingAnim;
    int mEngine;
    int mRadio;
    int mHorn;
    int mSoundFunction;
    int mFastChangeFlag;
    int mDoorsCount;
    CarDoorInfo mDoors[MAX_CAR_DOORS];

    // @param priceIndex: Index in mValue
    int GetPrice(int priceIndex) const { return mValue[priceIndex] * 1000; } // game data has price in thousands

    // Remap with only zeros does not change the car color
    inline bool HasRemap(int remap) const
    {
        if ((remap < 1) || (remap > MAX_CAR_REMAPS))
            return false;

        const HLSRemap& carRemap = mRemap[remap - 1];
        return (carRemap.mH != 0) || (carRemap.mL != 0) || (carRemap.mS != 0);
    }
};

// define sprite information
struct SpriteInfo
{
    int mWidth;
    int mHeight;
    int mSize; // bytes per frame w x h
    int mClut;
    int mPageOffsetX, mPageOffsetY;
    int mPageNumber;
    int mDeltaCount;

    // delta information for sprite
    struct DeltaInfo
    {
        int mSize; // bytes for this delta
        int mOffset;
    };
    DeltaInfo mDeltas[MAX_SPRITE_DELTAS];

    // get sprite delta bits
    inline SpriteDeltaBits GetDeltaBits() const
    {
        SpriteDeltaBits deltaBits = 0;
        for (int idelta = 0; idelta < mDeltaCount; ++idelta)
        {
            deltaBits |= BIT(idelta);
        }
        return deltaBits;
    }
};

// object_pos_struct / car_pos_struct
struct StartupObjectPosStruct
{
public:
    StartupObjectPosStruct() = default;

    inline bool IsCarObject() const { return mRemap > 127; }
    
    inline bool operator < (const StartupObjectPosStruct& rhs) const
    {
        return memcmp(this, &rhs, sizeof(StartupObjectPosStruct)) < 0;
    }
    inline bool operator == (const StartupObjectPosStruct& rhs) const
    {
        return memcmp(this, &rhs, sizeof(StartupObjectPosStruct)) == 0;
    }
    inline bool operator > (const StartupObjectPosStruct& rhs) const
    {
        return memcmp(this, &rhs, sizeof(StartupObjectPosStruct)) > 0;
    }
public:
    unsigned short mX; 
    unsigned short mY;
    unsigned short mZ; // here, (x,y,z) is the position of the object in the world, stated in world co-ordinates

    unsigned short mRotation;
    unsigned short mPitch;
    unsigned short mRoll;

    unsigned short mType; // is the object type - a code between zero and the maximum number of object types which gives an index into the object info
    unsigned short mRemap; // is a remap table number (0 for none), if remap is >=128 then the item is a car
};

// weather effect type
enum eWeatherEffect
{
    eWeatherEffect_Sun, // default
    eWeatherEffect_Snow,
    eWeatherEffect_Rain,
    eWeatherEffect_Fog,
};

decl_enum_strings(eWeatherEffect);

// pedestrian animations
enum ePedestrianAnimID
{
    ePedestrianAnim_Null, // dummy animation
    // pedestrians
    ePedestrianAnim_Walk,
    ePedestrianAnim_Run,
    ePedestrianAnim_ExitCar,
    ePedestrianAnim_EnterCar,
    ePedestrianAnim_HijackCar,
    ePedestrianAnim_PulledOutOfCar,
    ePedestrianAnim_SittingInCar,
    ePedestrianAnim_ExitBike,
    ePedestrianAnim_EnterBike,
    ePedestrianAnim_HijackBike,
    ePedestrianAnim_PulledOffBike,
    ePedestrianAnim_SittingOnBike,
    ePedestrianAnim_FallLong,
    ePedestrianAnim_SlideUnderTheCar,
    ePedestrianAnim_StandingStill, // no weapons
    ePedestrianAnim_Drowning,
    ePedestrianAnim_JumpOntoCar,
    ePedestrianAnim_SlideOnCar,
    ePedestrianAnim_DropOffCarSliding,
    ePedestrianAnim_FallShort,
    ePedestrianAnim_FallOffBike,
    ePedestrianAnim_LiesOnFloor,
    ePedestrianAnim_LiesOnFloorBones,
    ePedestrianAnim_LiesOnFace,
    ePedestrianAnim_ShotInFront,
    ePedestrianAnim_ShotFromBehind,
    ePedestrianAnim_PunchingWhileStanding,
    ePedestrianAnim_PunchingWhileRunning,
    ePedestrianAnim_ShootPistolWhileStanding,
    ePedestrianAnim_ShootPistolWhileWalking,
    ePedestrianAnim_ShootPistolWhileRunning,
    ePedestrianAnim_ShootMachinegunWhileStanding,
    ePedestrianAnim_ShootMachinegunWhileWalking,
    ePedestrianAnim_ShootMachinegunWhileRunning,
    ePedestrianAnim_ShootFlamethrowerWhileStanding,
    ePedestrianAnim_ShootFlamethrowerWhileWalking,
    ePedestrianAnim_ShootFlamethrowerWhileRunning,
    ePedestrianAnim_ShootRPGWhileStanding,
    ePedestrianAnim_ShootRPGWhileWalking,
    ePedestrianAnim_ShootRPGWhileRunning,
    ePedestrianAnim_Electrocuted,
    ePedestrianAnim_COUNT
};

decl_enum_strings(ePedestrianAnimID);

// pedestrian weapon
enum eWeaponID
{
    eWeapon_Fists,
    eWeapon_Pistol,
    eWeapon_Machinegun,
    eWeapon_Flamethrower,
    eWeapon_RocketLauncher,
    eWeapon_COUNT
};

decl_enum_strings(eWeaponID);

// 5, 7 and 8 are unused
enum ePowerupType
{
    ePowerupType_Pistol = 1,
    ePowerupType_MachineGun = 2,
    ePowerupType_RocketLauncher = 3,
    ePowerupType_Flamethrower = 4,
    ePowerupType_SpeedUp = 6,
    ePowerupType_Bribe = 9,
    ePowerupType_Armor = 10,
    ePowerupType_Multiplier = 11,
    ePowerupType_JailCard = 12,
    ePowerupType_ExtraLife = 13,
    ePowerupType_InfoSign = 14,
    ePowerupType_MissionPrize = 15, // extra life too
};

decl_enum_strings(ePowerupType);

// weapon fire type
enum eWeaponFireType
{
    eWeaponFireType_Melee,
    eWeaponFireType_Projectile,
    eWeaponFireType_COUNT
};

decl_enum_strings(eWeaponFireType);

// weapon state
enum eWeaponState
{
    eWeaponState_ReadyToFire,
    eWeaponState_Reloading,
    eWeaponState_OutOfAmmunition,
    eWeaponState_COUNT
};

// pedestrian basic state
enum ePedestrianState
{
    ePedestrianState_Unspecified, // special error state
    ePedestrianState_StandingStill,
    ePedestrianState_Walks,
    ePedestrianState_Runs,
    ePedestrianState_Falling,
    ePedestrianState_EnteringCar,
    ePedestrianState_ExitingCar,
    ePedestrianState_DrivingCar,
    ePedestrianState_SlideOnCar,
    ePedestrianState_SlideUnderCar,
    ePedestrianState_Dead,
    ePedestrianState_Stunned,
    ePedestrianState_PunchesBack,
    ePedestrianState_Arrested,
    ePedestrianState_Drowning,
    ePedestrianState_Electrocuted,
    ePedestrianState_Shot, // falls, then dies
    ePedestrianState_EnteringTrain,
    ePedestrianState_ExitingTrain,
    ePedestrianState_RidingTrain,
    ePedestrianState_COUNT
};

decl_enum_strings(ePedestrianState);

// parked cars get alarm sounds in this order
enum eCarAlarm
{
    eCarAlarm_Fast,
    eCarAlarm_Horn,
    eCarAlarm_Normal,
    eCarAlarm_COUNT
};

enum eCarBomb
{
    eCarBomb_None = 0,
    eCarBomb_Timer = 1, // driver can start it
    eCarBomb_Armed = 2, // explodes after some time
    eCarBomb_Instant = 3, // driver can explode it
    eCarBomb_Damage = 4, // explodes when car gets damage
    eCarBomb_SpeedWait = 5, // becomes speed bomb when car is fast
    eCarBomb_Speed = 6, // explodes when car is slow
};

// cat seat identifier
enum eCarSeat
{
    eCarSeat_Driver,
    eCarSeat_Passenger,
    eCarSeat_PassengerExtra,
    eCarSeat_Any // special seat type
};

// score event kind, same events in a row make combo
enum eScoreEvent
{
    eScoreEvent_KillPedestrian,
    eScoreEvent_KillPolice,
    eScoreEvent_KillHareKrishna,
    eScoreEvent_KillPlayer,
    eScoreEvent_KillMissionEnemy, // enemy that only stands
    eScoreEvent_KillMissionCarShooter, // enemy that stands and shoots at car
    eScoreEvent_DestroyCar,
    eScoreEvent_DestroyPoliceCar,
    eScoreEvent_DestroyAmbulance,
    eScoreEvent_DestroyFireTruck,
    eScoreEvent_StealCar, // player pulls driver out of car
    eScoreEvent_StealBike,
    eScoreEvent_StealBus,
    eScoreEvent_StealCoach,
    eScoreEvent_StealLimousine,
    eScoreEvent_StealPoliceCar,
    eScoreEvent_StealAmbulance,
    eScoreEvent_StealFireTruck,
    eScoreEvent_COUNT
};

decl_enum_strings(eScoreEvent);

// crimes that give wanted points
enum eCrime
{
    eCrime_CrashCar,
    eCrime_RunOverPedestrian,
    eCrime_StealTrain,
    eCrime_StealCar,
    eCrime_HitCar, // bullet or explosion
    eCrime_KillPedestrian,
    eCrime_RobBank,
    eCrime_COUNT
};

decl_enum_strings(eCrime);

// pedestrian death cause
enum ePedestrianDeathReason
{
    ePedestrianDeathReason_null,

    ePedestrianDeathReason_FallFromHeight,
    ePedestrianDeathReason_Shot,
    ePedestrianDeathReason_BlownUp,
    ePedestrianDeathReason_Fried,
    ePedestrianDeathReason_Electrocuted,
    ePedestrianDeathReason_Drowned,
    ePedestrianDeathReason_Smashed,
    ePedestrianDeathReason_Beaten,
    ePedestrianDeathReason_Unknown,
};

decl_enum_strings(ePedestrianDeathReason);

enum eProjectileType
{
    eProjectileType_Bullet, // pistol, machinegun
    eProjectileType_Flame, // flamethrower
    eProjectileType_Missile, // rocket launcher, tank rocket
    eProjectileType_COUNT
};

decl_enum_strings(eProjectileType);

enum eAccidentServise
{
    eAccidentServise_PoliceStation,
    eAccidentServise_Hospital,
    eAccidentServise_FireStation,
    eAccidentServise_COUNT
};

enum eGameMusicMode
{
    eGameMusicMode_Disabled,
    eGameMusicMode_Radio,
    eGameMusicMode_Constant,
};

decl_enum_strings(eGameMusicMode);

enum eMusicTrack
{
    eMusicTrack_None,
    eMusicTrack_Menu,
    eMusicTrack_NCT,
    eMusicTrack_Radio76,
    eMusicTrack_HeadRadio,
    eMusicTrack_TheFix,
    eMusicTrack_ItsUnleashed,
    eMusicTrack_FergusBuckner,
    eMusicTrack_BrooklynUnderground,
    eMusicTrack_Emergency,
    eMusicTrack_City,
    eMusicTrack_COUNT
};

decl_enum_strings(eMusicTrack);

// stations of car radio, car data has these numbers
enum eRadioPreset
{
    eRadioPreset_Sports,
    eRadioPreset_Muscle,
    eRadioPreset_Retro,
    eRadioPreset_Classic,
    eRadioPreset_Street,
    eRadioPreset_Everyday,
    eRadioPreset_Pickup,
    eRadioPreset_Emergency,
    eRadioPreset_COUNT
};

decl_enum_strings(eRadioPreset);

//////////////////////////////////////////////////////////////////////////

// Game map navigation data sector
struct DistrictInfo
{
    std::string mDebugName; // left for debug purposes

    Rect mArea; // sector area in map blocks
        // cds cays:
        // overlapping of areas is allowed the smaller area always has priority.

    int mSampleIndex = 0; // unique index
};

//////////////////////////////////////////////////////////////////////////

struct GameMissionPlayerStart
{
public:
    glm::ivec3 mBlock {0, 0, 0}; // map block x, y and layer
    int mDirection = 0; // fix16 angle
    GameObjectID mCarID = GAMEOBJECT_ID_NULL; // player starts as driver of this car, optional
};

struct GameMissionInfo
{
public:
    std::string mTitleTextId;
    int mSection = 0;
};

//////////////////////////////////////////////////////////////////////////

struct GameCityInfo
{
public:
    std::string mId;
    std::string mTitleTextId;
    std::string mMapName;
    std::vector<GameMissionInfo> mMissions;
    std::vector<GameMissionInfo> mMultiplayerMissions;
    std::vector<int> mDirtLids; // cars leave dirt skid marks on these lid tiles
    std::vector<int> mFenceTiles;
    std::vector<int> mPostTiles;
    std::vector<int> mProjectilePassTiles; // projectiles go through block faces with these tiles
    int mWantedLevelPoints[GAME_MAX_WANTED_LEVEL] { 100, 175, 250, 350 }; // player with more points gets this level
    std::vector<eVehicleModel> mTrafficCarModels;
    bool mHasSecondLaneRoadblocks = false; // roadblock places in map file are one block away from side of road
};

//////////////////////////////////////////////////////////////////////////

struct PlayableCharacterInfo
{
public:
    const std::string& GetName() const { return mCustomName.empty() ? mDefaultName : mCustomName; }

public:
    std::string mId;
    std::string mPortraitId;
    std::string mDefaultName;
    std::string mCustomName; // optional
};

//////////////////////////////////////////////////////////////////////////

// Player enables cheats with names in menu, they stay on until game exits
struct GameCheats
{
public:
    bool mUnlimitedLives = false;
    bool mMaxMultiplier = false;
    bool mMaxScore = false;
    bool mAllWeapons = false; // also armor and jail card
};

//////////////////////////////////////////////////////////////////////////

// Values match results in mission script
enum eMissionResult
{
    eMissionResult_Quit,
    eMissionResult_Success,
    eMissionResult_Failed,
    eMissionResult_Dead, // no lives left
    eMissionResult_COUNT
};

// State of game when player leaves mission
struct MissionResultInfo
{
public:
    eMissionResult mResult = eMissionResult_Quit;
    int mSection = 0;
    int mScore = 0;
    int mHighScorePlace = -1; // -1 when score is too low
    int mPassedMissions = 0;
    int mTotalMissions = 0;
    int mPassedSecretMissions = 0;
    int mTotalSecretMissions = 0;
    int mCrimes[eCrime_COUNT] = {};
};

//////////////////////////////////////////////////////////////////////////

// Pedestrian control actions status
struct PedestrianCtlState
{
public:
    // Reset current state
    inline void Clear()
    {
        *this = PedestrianCtlState();
    }
public:
    // on foot control actions
    float mTurnDirection = 0.0f; // 0 means no turn, < 0 turn left, > 0 turn right
    bool mWalkForward = false;
    bool mWalkBackward = false;
    bool mRun = false;
    float mMoveSpeed = 0.0f; // meters per second, 0 means normal speed of walk or run
    bool mShoot = false;
    bool mJump = false;
    bool mSpecial = false;

    // overrides mTurnDirection
    bool mRotateToDesiredAngle = false;
    cxx::angle_t mDesiredRotationAngle;

    // in car control actions
    float mAcceleration = 0.0f; // 0 means no acceleration, < 0 move reverse, > 0 full acceleration
    float mSteerDirection = 0.0f; // 0 means no steer, < 0 steer left, > 0 steer right
    bool mHandBrake = false;
    bool mHorn = false;
    float mWheelie = 0.0f; // motorcycle lean, > 0 pulls the front wheel up, < 0 pushes it down
    float mClimbDirection = 0.0f; // helicopter, < 0 goes down, > 0 goes up
    float mTurretDirection = 0.0f; // tank gun or fire hose, < 0 turns left, > 0 turns right
};

// Divides frame time into game ticks
class GameTicksCounter
{
public:
    inline void AddTime(float deltaTime) { mTickTime += deltaTime; }
    inline void Reset() { mTickTime = 0.0f; }

    // Returns false when time is less than one tick
    inline bool NextTick()
    {
        if (mTickTime < TickTime)
            return false;

        mTickTime -= TickTime;
        return true;
    }

    // Part of next tick, 0 to 1
    inline float GetTickFraction() const { return mTickTime / TickTime; }

private:
    static constexpr float TickTime = 1.0f / GTA_TICKS_PER_SECOND;
    float mTickTime = 0.0f;
};
