#pragma once

// forwards 
class SfxEmitter;
class SfxSample;
class AudioSource;
class AudioSampleBuffer;

// constants
static const int AudioMinVolume = 0;
static const int AudioMaxVolume = 7;

// sound table index
using SfxSampleIndex = unsigned int; 

// sound effect type identifier
enum eSfxSampleType
{
    eSfxSampleType_Level,
    eSfxSampleType_Voice,
    eSfxSampleType_Frontend,
    eSfxSampleType_COUNT
};

// sound playback flags
enum SfxFlags
{
    SfxFlags_None        = 0,
    SfxFlags_Loop        = BIT(0),
    SfxFlags_RandomPitch = BIT(1), // randomize pitch a bit
};

decl_enum_as_flags(SfxFlags);

// sound emitter flags
enum SfxEmitterFlags
{
    SfxEmitterFlags_None = 0,
    SfxEmitterFlags_Autorelease = BIT(0), // emitter will be automatically released when playback complete
};

decl_enum_as_flags(SfxEmitterFlags);

// level sound constants
enum : SfxSampleIndex
{
    SfxLevel_CarDoorOpen = 0,
    SfxLevel_CarDoorClose = 1,
    SfxLevel_Pickup1 = 2,
    SfxLevel_Pickup2 = 3,
    SfxLevel_Pickup3 = 4,
    SfxLevel_CarEngineStart = 5,
    SfxLevel_CarCrash1 = 6,
    SfxLevel_CarCrash2 = 7,
    SfxLevel_CarCrash3 = 8,
    SfxLevel_CarCrash4 = 9,
    SfxLevel_Explosion = 10,
    SfxLevel_CrateBreak = 11,
    SfxLevel_ObjectHit = 12,
    SfxLevel_RubbishHit = 13,
    SfxLevel_CarLanding = 14,
    SfxLevel_CarJacking = 15,
    SfxLevel_Punch = 16,
    SfxLevel_Squashed = 17,
    SfxLevel_WaterSplash = 18,
    SfxLevel_FootStep1 = 19,
    SfxLevel_FootStep2 = 20,
    SfxLevel_ScaredScream1 = 21,
    SfxLevel_ScaredScream2 = 22,
    SfxLevel_ScaredScream3 = 23,
    SfxLevel_DieScream1 = 24, // starts to burn
    SfxLevel_DieScream2 = 25, // burned, blown up or fell
    SfxLevel_DieScream3 = 26,
    SfxLevel_DieScream4 = 27, // electrocuted
    SfxLevel_PhoneRing = 28,
    SfxLevel_RadioTuning = 29, // first of 4
    SfxLevel_PistolShot = 33,
    SfxLevel_MachineGunShot = 34,
    SfxLevel_FlamethrowerShot = 35,
    SfxLevel_RocketLauncherShot = 36,
    SfxLevel_DoorStop = 38,
    SfxLevel_HugeExplosion = 39,
    SfxLevel_Pager = 40,
    SfxLevel_TrainDoors = 41,
    SfxLevel_CarAirBrake = 41,
    SfxLevel_Respray = 42,
    SfxLevel_BulletRicochet = 43,
    SfxLevel_Pause = 44,
    SfxLevel_Special1 = 76,
    SfxLevel_Special2 = 77,

    SfxLevel_FirstCarEngineSound = 45,
    // car engine sounds
    SfxLevel_CarDamagedEngine = 53,
    SfxLevel_TrainMotor = 55,
    SfxLevel_FirstCarHornSound = 58,
    // car horn sounds

    SfxLevel_CarAlarm = 64,
    SfxLevel_CarSkid = 65,
    SfxLevel_AmbulanceSiren = 66,
    SfxLevel_PoliceSiren = 67,
    SfxLevel_Crane = 68,
    SfxLevel_CarReverseBeep = 69,
    SfxLevel_BankAlarm = 70,
    SfxLevel_Clock = 71,
    SfxLevel_HelicopterRotor = 72,
    SfxLevel_HareKrishnasChant = 73,
    SfxLevel_RadioNoise = 74,
    SfxLevel_CarBurning = 75,

    SfxLevel_SpecialSound1 = 76, // burp
    SfxLevel_SpecialSound2 = 77, // farts

    SfxLevel_SpeechStart = 79, // first of 15
    SfxLevel_SpeechEnd = 109, // first of 15

    // parts of crime report on police radio
    SfxLevel_ReportEnd = 78,
    SfxLevel_ReportStart = 79, // first of 3
    SfxLevel_ReportCrime = 82,
    SfxLevel_ReportCrashCar = 86,
    SfxLevel_ReportRunOver = 87,
    SfxLevel_ReportStealCar = 88,
    SfxLevel_ReportHitCar = 90,
    SfxLevel_ReportKill = 91,
    SfxLevel_ReportRobBank = 92,
    SfxLevel_ReportPlace = 97,
    SfxLevel_ReportDistrict = 100, // first of 20
    SfxLevel_ReportNorth = 121,
    SfxLevel_ReportEast = 122,
    SfxLevel_ReportSouth = 123,
    SfxLevel_ReportWest = 124,
    SfxLevel_ReportCentral = 125,

    SfxLevel_CarMusic = 126, // first of 5

    SfxLevel_COUNT
};

// voice sound constants
enum : SfxSampleIndex
{
    SfxVoice_GrandTheftAuto = 0,
    SfxVoice_MissionComplete = 1,
    SfxVoice_MissionFailed = 2,
    SfxVoice_KillFrenzy = 3,
    SfxVoice_Excellent = 4,
    SfxVoice_FrenzyFailed = 5,
    SfxVoice_RaceLost = 6,
    SfxVoice_FrenzyKill = 7, // first of 4
    SfxVoice_PrizeTaken = 11,
    SfxVoice_PlayerDies = 12,
    SfxVoice_RaceStart = 14,
    SfxVoice_RaceLeader = 15,
    SfxVoice_RaceFollower = 16,
    SfxVoice_CarStolen = 17,
    SfxVoice_PoliceChase = 18, // these three have variants, see PoliceManager
    SfxVoice_PoliceNearCar = 19,
    SfxVoice_PoliceArrest = 21,
    SfxVoice_Shout = 30, // first of 21
    SfxVoice_FleeCar = 52, // first of 9
    SfxVoice_FleePedestrian = 62, // first of 8

    SfxVoice_COUT
};

// frontend sound constants
enum : SfxSampleIndex
{
    SfxFrontend_Left = 0,
    SfxFrontend_Right = 1,
    SfxFrontend_Enter = 2,
    SfxFrontend_ChangePlayer = 3,
    SfxFrontend_Back = 4,
    SfxFrontend_MusicMode_Constant = 5,
    SfxFrontend_MusicMode_Radio = 6,
    SfxFrontend_Up = 7,
    SfxFrontend_Down = 8,
    SfxFrontend_TextSpeed_Slow = 9,
    SfxFrontend_TextSpeed_Normal = 10,
    SfxFrontend_TextSpeed_Fast = 11,
    SfxFrontend_Type_Char = 12,
    SfxFrontend_Type_Erase = 13,
    SfxFrontend_Volume = 14,

    SfxFrontend_COUNT
};

// virtual channels
enum ePedSfxChannelIndex
{
    ePedSfxChannelIndex_Voice,
    ePedSfxChannelIndex_Weapon,
    ePedSfxChannelIndex_Misc,
    ePedSfxChannelIndex_Chant,
    ePedSfxChannelIndex_Pager,
    ePedSfxChannelIndex_Speech,
    ePedSfxChannelIndex_RadioNoise,
};
enum eCarSfxChannelIndex
{
    eCarSfxChannelIndex_Doors,
    eCarSfxChannelIndex_Engine,
    eCarSfxChannelIndex_Music,
    eCarSfxChannelIndex_Misc, // horn, etc
    eCarSfxChannelIndex_Weapon,
    eCarSfxChannelIndex_Skid,
    eCarSfxChannelIndex_Alarm,
    eCarSfxChannelIndex_DamagedEngine,
    eCarSfxChannelIndex_ReverseBeep,
    eCarSfxChannelIndex_Burning,
};