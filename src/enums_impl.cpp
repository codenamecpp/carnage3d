#include "stdafx.h"
#include "CommonTypes.h"
#include "GameDefs.h"
#include "GraphicsDefs.h"
#include "GameObject.h"
#include "PedestrianInfo.h"
#include "PhysicsDefs.h"
#include "FrontendDefs.h"
#include "MissionFile.h"

impl_enum_strings(eGtaGameVersion)
{
    {eGtaGameVersion_Unknown, "unknown"},
    {eGtaGameVersion_Demo, "demo"},
    {eGtaGameVersion_Full, "full"},
    {eGtaGameVersion_MissionPack1_London69, "uk69"},
    {eGtaGameVersion_MissionPack2_London61, "uk61"},
};

impl_enum_strings(eKeycode)
{
    {eKeycode_ESCAPE, "Escape"},
    {eKeycode_SPACE, "Space"},
    {eKeycode_PAGE_UP, "PageUp"},
    {eKeycode_PAGE_DOWN, "PageDown"},
    {eKeycode_HOME, "Home"},
    {eKeycode_END, "End"},
    {eKeycode_INSERT, "Insert"},
    {eKeycode_DELETE, "Delete"},
    {eKeycode_RIGHT_CTRL, "RCtrl"},
    {eKeycode_LEFT_CTRL, "LCtrl"},
    {eKeycode_BACKSPACE, "Backspace"},
    {eKeycode_ENTER, "Enter"},
    {eKeycode_TAB, "Tab"},
    {eKeycode_TILDE, "~"},
    {eKeycode_SHIFT, "Shift"},
    {eKeycode_F1, "F1"},
    {eKeycode_F2, "F2"},
    {eKeycode_F3, "F3"},
    {eKeycode_F4, "F4"},
    {eKeycode_F5, "F5"},
    {eKeycode_F6, "F6"},
    {eKeycode_F7, "F7"},
    {eKeycode_F8, "F8"},
    {eKeycode_F9, "F9"},
    {eKeycode_F10, "F10"},
    {eKeycode_F11, "F11"},
    {eKeycode_F12, "F12"},
    {eKeycode_A, "a"},
    {eKeycode_B, "b"},
    {eKeycode_C, "c"},
    {eKeycode_D, "d"},
    {eKeycode_E, "e"},
    {eKeycode_F, "f"},
    {eKeycode_G, "g"},
    {eKeycode_H, "h"},
    {eKeycode_I, "i"},
    {eKeycode_J, "j"},
    {eKeycode_K, "k"},
    {eKeycode_L, "l"},
    {eKeycode_M, "m"},
    {eKeycode_N, "n"},
    {eKeycode_O, "o"},
    {eKeycode_P, "p"},
    {eKeycode_Q, "q"},
    {eKeycode_R, "r"},
    {eKeycode_S, "s"},
    {eKeycode_T, "t"},
    {eKeycode_U, "u"},
    {eKeycode_V, "v"},
    {eKeycode_W, "w"},
    {eKeycode_X, "x"},
    {eKeycode_Y, "y"},
    {eKeycode_Z, "z"},
    {eKeycode_0, "0"},
    {eKeycode_1, "1"},
    {eKeycode_2, "2"},
    {eKeycode_3, "3"},
    {eKeycode_4, "4"},
    {eKeycode_5, "5"},
    {eKeycode_6, "6"},
    {eKeycode_7, "7"},
    {eKeycode_8, "8"},
    {eKeycode_9, "9"},
    {eKeycode_LEFT, "Left"},
    {eKeycode_RIGHT, "Right"},
    {eKeycode_UP, "Up"},
    {eKeycode_DOWN, "Down"},
};

impl_enum_strings(eMButton)
{
    {eMButton_LEFT, "Left"},
    {eMButton_RIGHT, "Right"},
    {eMButton_MIDDLE, "Middle"},
};

impl_enum_strings(eGamepadButton)
{
    {eGamepadButton_A, "A"},
    {eGamepadButton_B, "B"},
    {eGamepadButton_X, "X"},
    {eGamepadButton_Y, "Y"},
    {eGamepadButton_LeftBumper, "LeftBumper"},
    {eGamepadButton_RightBumper, "RightBumper"},
    {eGamepadButton_Back, "Back"},
    {eGamepadButton_Start, "Start"},
    {eGamepadButton_Guide, "Guide"},
    {eGamepadButton_LeftThumb, "LeftThumb"},
    {eGamepadButton_RightThumb, "RightThumb"},
    {eGamepadButton_DPAD_Up, "Up"},
    {eGamepadButton_DPAD_Right, "Right"},
    {eGamepadButton_DPAD_Down, "Down"},
    {eGamepadButton_DPAD_Left, "Left"},
    {eGamepadButton_LeftTrigger, "LeftTrigger"},
    {eGamepadButton_RightTrigger, "RightTrigger"},
};

impl_enum_strings(eGamepadID)
{
    {eGamepadID_Gamepad1, "Gamepad1"},
    {eGamepadID_Gamepad2, "Gamepad2"},
    {eGamepadID_Gamepad3, "Gamepad3"},
    {eGamepadID_Gamepad4, "Gamepad4"},
};

impl_enum_strings(eLogMessage)
{
    {eLogMessage_Debug, "debug"},
    {eLogMessage_Info, "info"},
    {eLogMessage_Warning, "warning"},
    {eLogMessage_Error, "error"},
};

impl_enum_strings(eLidRotation)
{
    {eLidRotation_0, "0"},
    {eLidRotation_90, "90"},
    {eLidRotation_180, "180"},
    {eLidRotation_270, "270"},
};

impl_enum_strings(eTrafficHint)
{
    {eTrafficHint_None, "none"},
    {eTrafficHint_TrafficLights, "traffic_lights"},
    {eTrafficHint_TrainTurnStart, "train_turn_start"},
    {eTrafficHint_TrainTurnEnd, "train_turn_end"},
    {eTrafficHint_TrainStationStart, "train_station_start"},
    {eTrafficHint_TrainStationEnd, "train_station_end"},
};

impl_enum_strings(eTextureWrapMode)
{
    {eTextureWrapMode_Repeat, "repeat"},
    {eTextureWrapMode_ClampToEdge, "clamp_to_edge"},
};

impl_enum_strings(eTextureFilterMode)
{
    {eTextureFilterMode_Nearest, "nearest"},
    {eTextureFilterMode_Bilinear, "bilinear"},
    {eTextureFilterMode_Trilinear, "trilinear"},
};

impl_enum_strings(eTextureFormat)
{
    {eTextureFormat_Null, "null"},
    {eTextureFormat_R8, "r8"},
    {eTextureFormat_R8_G8, "r8_g8"},
    {eTextureFormat_RGB8, "rgb8"},
    {eTextureFormat_RGBA8, "rgba8"},
    {eTextureFormat_R8UI, "r8ui"},
    {eTextureFormat_RGBA8UI, "rgba8ui"},
    {eTextureFormat_R16UI, "r16ui"},
};

impl_enum_strings(ePrimitiveType)
{
    {ePrimitiveType_Points, "points"},
    {ePrimitiveType_Lines, "lines"},
    {ePrimitiveType_LineLoop, "line_loop"},
    {ePrimitiveType_Triangles, "triangles"},
    {ePrimitiveType_TriangleStrip, "triangle_strip"},
    {ePrimitiveType_TriangleFan, "triangle_fan"},
};

impl_enum_strings(eIndicesType)
{
    {eIndicesType_i16, "i16"},
    {eIndicesType_i32, "i32"},
};

impl_enum_strings(eTextureUnit)
{
    {eTextureUnit_0, "tex_0"},
    {eTextureUnit_1, "tex_1"},
    {eTextureUnit_2, "tex_2"},
    {eTextureUnit_3, "tex_3"},
    {eTextureUnit_4, "tex_4"},
    {eTextureUnit_5, "tex_5"},
    {eTextureUnit_6, "tex_6"},
    {eTextureUnit_7, "tex_7"},
    {eTextureUnit_8, "tex_8"},
    {eTextureUnit_9, "tex_9"},
    {eTextureUnit_10, "tex_10"},
    {eTextureUnit_11, "tex_11"},
    {eTextureUnit_12, "tex_12"},
    {eTextureUnit_13, "tex_13"},
    {eTextureUnit_14, "tex_14"},
    {eTextureUnit_15, "tex_15"},
};

impl_enum_strings(eVertexAttributeFormat)
{
    {eVertexAttributeFormat_2F, "2f"},
    {eVertexAttributeFormat_3F, "3f"},
    {eVertexAttributeFormat_4F, "4f"},
    {eVertexAttributeFormat_4UB, "4ub"},
    {eVertexAttributeFormat_1US, "1us"},
    {eVertexAttributeFormat_2US, "2us"},
    {eVertexAttributeFormat_4US, "4us"},
    {eVertexAttributeFormat_Unknown, "unknown"},
};

impl_enum_strings(eVertexAttribute)
{
    {eVertexAttribute_Position0, "in_pos0"},
    {eVertexAttribute_Position1, "in_pos1"},
    {eVertexAttribute_Texcoord0, "in_texcoord0"},
    {eVertexAttribute_Texcoord1, "in_texcoord1"},
    {eVertexAttribute_Normal0, "in_normal0"},
    {eVertexAttribute_Normal1, "in_normal1"},
    {eVertexAttribute_Color0, "in_color0"},
    {eVertexAttribute_Color1, "in_color1"},
    {eVertexAttribute_TextureSize, "in_textureSize"},
};

impl_enum_strings(eBufferContent)
{
    {eBufferContent_Vertices, "vertices"},
    {eBufferContent_Indices, "indices"},
};

impl_enum_strings(eBufferUsage)
{
    {eBufferUsage_Static, "static"},
    {eBufferUsage_Dynamic, "dynamic"},
    {eBufferUsage_Stream, "stream"},
};

impl_enum_strings(eRenderUniform)
{
    {eRenderUniform_ModelMatrix, "model_matrix"},
    {eRenderUniform_ViewMatrix, "view_matrix"},
    {eRenderUniform_ProjectionMatrix, "projection_matrix"},
    {eRenderUniform_ModelViewMatrix, "model_view_matrix"},
    {eRenderUniform_ModelViewProjectionMatrix, "model_view_projection_matrix"},
    {eRenderUniform_ViewProjectionMatrix, "view_projection_matrix"},
    {eRenderUniform_NormalMatrix, "normal_matrix"},
    {eRenderUniform_CameraPosition, "camera_position"},
    {eRenderUniform_EnableBiLinearFiltering, "enable_bilinear_filtering"},
};

impl_enum_strings(eBlendMode)
{
    {eBlendMode_Alpha, "alpha"},
    {eBlendMode_Additive, "additive"},
    {eBlendMode_Multiply, "multiply"},
    {eBlendMode_Premultiplied, "premultiplied"},
    {eBlendMode_Screen, "screen"},
};

impl_enum_strings(eDepthTestFunc)
{
    {eDepthTestFunc_Always, "always"},
    {eDepthTestFunc_Equal, "equal"},
    {eDepthTestFunc_NotEqual, "not_equal"},
    {eDepthTestFunc_Less, "less"},
    {eDepthTestFunc_Greater, "greater"},
    {eDepthTestFunc_LessEqual, "less_equal"},
    {eDepthTestFunc_GreaterEqual, "greater_equal"},
};

impl_enum_strings(eCullMode)
{
    {eCullMode_Front, "front"},
    {eCullMode_Back, "back"},
    {eCullMode_FrontAndBack, "front_and_back"},
};

impl_enum_strings(eFillMode)
{
    {eFillMode_Solid, "solid"},
    {eFillMode_WireFrame, "wireframe"},
};

impl_enum_strings(eBlockType)
{
    {eBlockType_Side, "side"},
    {eBlockType_Lid, "lid"},
    {eBlockType_Aux, "aux"},
};

impl_enum_strings(eSpriteType)
{
    {eSpriteType_Arrow, "arrow"},
    {eSpriteType_Digit, "digit"},
    {eSpriteType_Boat, "boat"},
    {eSpriteType_Box, "box"},
    {eSpriteType_Bus, "bus"},
    {eSpriteType_Car, "car"},
    {eSpriteType_Object, "object"},
    {eSpriteType_Ped, "ped"},
    {eSpriteType_Speedo, "speedo"},
    {eSpriteType_Tank, "tank"},
    {eSpriteType_TrafficLight, "traffic_light"},
    {eSpriteType_Train, "train"},
    {eSpriteType_TrDoor, "trdoor"},
    {eSpriteType_Bike, "bike"},
    {eSpriteType_Tram, "tram"},
    {eSpriteType_WreckedCar, "wcar"},
    {eSpriteType_WBus, "wbus"},
    {eSpriteType_Ex, "ex"},
    {eSpriteType_TumCar, "tumcar"},
    {eSpriteType_TumTruck, "tumtruck"},
    {eSpriteType_Ferry, "ferry"},
};

impl_enum_strings(eGroundType)
{
    {eGroundType_Air, "air"},
    {eGroundType_Water, "water"},
    {eGroundType_Road, "road"},
    {eGroundType_Pawement, "pawement"},
    {eGroundType_Field, "field"},
    {eGroundType_Building, "building"},
};

impl_enum_strings(eBlockFace)
{
    {eBlockFace_W, "w"},
    {eBlockFace_E, "e"},
    {eBlockFace_N, "n"},
    {eBlockFace_S, "s"},
    {eBlockFace_Lid, "lid"},
};

impl_enum_strings(eVehicleClass)
{
    {eVehicleClass_Bus, "bus"},
    {eVehicleClass_FrontOfJuggernaut, "front_of_juggernaut"},
    {eVehicleClass_BackOfJuggernaut, "back_of_juggernaut"},
    {eVehicleClass_Motorcycle, "motorcycle"},
    {eVehicleClass_StandardCar, "standard_car"},
    {eVehicleClass_Train, "train"},
    {eVehicleClass_Tram, "tram"},
    {eVehicleClass_Boat, "boat"},
    {eVehicleClass_Tank, "tank"},
};

impl_enum_strings(ePedestrianAnimID)
{
    {ePedestrianAnim_Null, "null"},
    {ePedestrianAnim_Walk, "walk"},
    {ePedestrianAnim_Run, "run"},
    {ePedestrianAnim_ExitCar, "exit_car"},
    {ePedestrianAnim_EnterCar, "enter_car"},
    {ePedestrianAnim_HijackCar, "hijack_car"},
    {ePedestrianAnim_PulledOutOfCar, "pulled_out_of_car"},
    {ePedestrianAnim_SittingInCar, "sitting_in_car"},
    {ePedestrianAnim_ExitBike, "exit_bike"},
    {ePedestrianAnim_Drowning, "drowning"},
    {ePedestrianAnim_EnterBike, "enter_bike"},
    {ePedestrianAnim_HijackBike, "hijack_bike"},
    {ePedestrianAnim_PulledOffBike, "pulled_off_bike"},
    {ePedestrianAnim_SittingOnBike, "sitting_on_bike"},
    {ePedestrianAnim_FallLong, "fall_long"},
    {ePedestrianAnim_SlideUnderTheCar, "slide_under_the_car"},
    {ePedestrianAnim_StandingStill, "standing_still"},
    {ePedestrianAnim_JumpOntoCar, "jump_onto_car"},
    {ePedestrianAnim_SlideOnCar, "slide_on_car"},
    {ePedestrianAnim_DropOffCarSliding, "drop_off_car_sliding"},
    {ePedestrianAnim_FallShort, "fall_short"},
    {ePedestrianAnim_FallOffBike, "fall_off_bike"},
    {ePedestrianAnim_LiesOnFloor, "lies_on_floor"},
    {ePedestrianAnim_LiesOnFloorBones, "lies_on_floor_bones"},
    {ePedestrianAnim_LiesOnFace, "lies_on_face"},
    {ePedestrianAnim_ShotInFront, "shot_in_front"},
    {ePedestrianAnim_ShotFromBehind, "shot_from_behind"},
    {ePedestrianAnim_PunchingWhileStanding, "punching_while_standing"},
    {ePedestrianAnim_PunchingWhileRunning, "punching_while_running"},
    {ePedestrianAnim_ShootPistolWhileStanding, "shoot_pistol_while_standing"},
    {ePedestrianAnim_ShootPistolWhileWalking, "shoot_pistol_while_walking"},
    {ePedestrianAnim_ShootPistolWhileRunning, "shoot_pistol_while_running"},
    {ePedestrianAnim_ShootMachinegunWhileStanding, "shoot_machinegun_while_standing"},
    {ePedestrianAnim_ShootMachinegunWhileWalking, "shoot_machinegun_while_walking"},
    {ePedestrianAnim_ShootMachinegunWhileRunning, "shoot_machinegun_while_running"},
    {ePedestrianAnim_ShootFlamethrowerWhileStanding, "shoot_flamethrower_while_standing"},
    {ePedestrianAnim_ShootFlamethrowerWhileWalking, "shoot_flamethrower_while_walking"},
    {ePedestrianAnim_ShootFlamethrowerWhileRunning, "shoot_flamethrower_while_running"},
    {ePedestrianAnim_ShootRPGWhileStanding, "shoot_rpg_while_standing"},
    {ePedestrianAnim_ShootRPGWhileWalking, "shoot_rpg_while_walking"},
    {ePedestrianAnim_ShootRPGWhileRunning, "shoot_rpg_while_running"},
    {ePedestrianAnim_Electrocuted, "electrocuted"}
};

impl_enum_strings(eWeaponID)
{
    {eWeapon_Fists, "fists"},
    {eWeapon_Pistol, "pistol"},
    {eWeapon_Machinegun, "machinegun"},
    {eWeapon_Flamethrower, "flamethrower"},
    {eWeapon_RocketLauncher, "rocket_launcher"},
};

impl_enum_strings(eInputAction)
{
    {eInputAction_null, "None"},
    {eInputAction_TurnLeft, "TurnLeft"},
    {eInputAction_TurnRight, "TurnRight"},
    {eInputAction_Jump, "Jump"},
    {eInputAction_WalkForward, "WalkForward"},
    {eInputAction_WalkBackward, "WalkBackward"},
    {eInputAction_Run, "Run"},
    {eInputAction_Shoot, "Shoot"},
    {eInputAction_NextWeapon, "NextWeapon"},
    {eInputAction_PrevWeapon, "PrevWeapon"},
    {eInputAction_NextRadioStation, "NextRadioStation"},
    {eInputAction_RepeatPagerMessage, "RepeatPagerMessage"},
    {eInputAction_ShowLocation, "ShowLocation"},
    {eInputAction_RepeatMissionMessage, "RepeatMissionMessage"},
    {eInputAction_PauseGame, "PauseGame"},
    {eInputAction_EnterCar, "EnterCar"},
    {eInputAction_EnterCarAsPassenger, "EnterCarAsPassenger"},
    {eInputAction_Special, "Special"},
    {eInputAction_LeaveCar, "LeaveCar"},
    {eInputAction_HandBrake, "HandBrake"},
    {eInputAction_Accelerate, "Accelerate"},
    {eInputAction_Reverse, "Reverse"},
    {eInputAction_SteerLeft, "SteerLeft"},
    {eInputAction_SteerRight, "SteerRight"},
    {eInputAction_Horn, "Horn"},
    {eInputAction_FireCarWeapon, "FireCarWeapon"},
};

impl_enum_strings(ePedestrianState)
{   
    {ePedestrianState_Unspecified, "unspecified"},
    {ePedestrianState_StandingStill, "standing_still"},
    {ePedestrianState_Walks, "walks"},
    {ePedestrianState_Runs, "runs"},
    {ePedestrianState_Falling, "falling"},
    {ePedestrianState_EnteringCar, "entering_car"},
    {ePedestrianState_ExitingCar, "exiting_car"},
    {ePedestrianState_DrivingCar, "driving_car"},
    {ePedestrianState_SlideOnCar, "slide_on_car"},
    {ePedestrianState_SlideUnderCar, "slide_under_car"},
    {ePedestrianState_Electrocuted, "electrocuted"},
    {ePedestrianState_Shot, "shot"},
    {ePedestrianState_Dead, "dead"},
    {ePedestrianState_Stunned, "stunned"},
    {ePedestrianState_Arrested, "arrested"},
    {ePedestrianState_Drowning, "drowning"},
    {ePedestrianState_EnteringTrain, "entering_train"},
    {ePedestrianState_ExitingTrain, "exiting_train"},
    {ePedestrianState_RidingTrain, "riding_train"},
};

impl_enum_strings(eConsoleLineType)
{
    {eConsoleLineType_Message, "message"},
    {eConsoleLineType_Command, "command"},
};

impl_enum_strings(eSceneCameraMode)
{
    {eSceneCameraMode_Perspective, "perspective"},
    {eSceneCameraMode_Orthographic, "orthographic"},
};

impl_enum_strings(eSpriteAnimMode)
{
    {eSpriteAnimMode_Normal, "normal"},
    {eSpriteAnimMode_Reverse, "reverse"},
};


impl_enum_strings(eSpriteAnimState)
{
    {eSpriteAnimState_Stopped, "stopped"},
    {eSpriteAnimState_Play, "play"},
    {eSpriteAnimState_Paused, "paused"},
};

impl_enum_strings(eSpriteAnimLoop)
{
    {eSpriteAnimLoop_None, "none"},
    {eSpriteAnimLoop_PingPong, "ping_pong"},
    {eSpriteAnimLoop_FromStart, "from_start"},
};

impl_enum_strings(eSpriteAnimAction)
{
    {eSpriteAnimAction_None, "none"},
    {eSpriteAnimAction_CarDoors, "car_doors"},
    {eSpriteAnimAction_Footstep, "footstep"},
    {eSpriteAnimAction_Punch, "punch"},
};

impl_enum_strings(eVehicleModel)
{
    {eVehicle_BeastGTS_1, "beast_gts_1"},
    {eVehicle_Bug, "bug"},
    {eVehicle_Counthash, "counthash"},
    {eVehicle_Bike, "bike"},
    {eVehicle_Police, "police"},
    {eVehicle_Ambulance, "ambulance"},
    {eVehicle_RepairVan, "repair_van"},
    {eVehicle_Juggernaut, "juggernaut"},
    {eVehicle_Coach, "coach"},
    {eVehicle_Train, "train"},
    {eVehicle_Tram, "tram"},
    {eVehicle_Boat, "boat"},
    {eVehicle_Penetrator_1, "penetrator_1"},
    {eVehicle_Itali, "itali"},
    {eVehicle_Mundano_1, "mundano_1"},
    {eVehicle_4x4, "4x4"},
    {eVehicle_Stallion, "stallion"},
    {eVehicle_Taxi, "taxi"},
    {eVehicle_Impaler_1, "impaler_1"},
    {eVehicle_Jugular, "jugular"},
    {eVehicle_Pickup_1, "pickup_1"},
    {eVehicle_PorkaTurbo, "porka_turbo"},
    {eVehicle_Cossie, "cossie"},
    {eVehicle_Bulldog, "bulldog"},
    {eVehicle_Challenger, "challenger"},
    {eVehicle_Limousine_1, "limousine_1"},
    {eVehicle_Tank, "tank"},
    {eVehicle_Superbike, "superbike"},
    {eVehicle_FireTruck, "fire_truck"},
    {eVehicle_Bus, "bus"},
    {eVehicle_Tanker, "tanker"},
    {eVehicle_TVVan, "tv_van"},
    {eVehicle_TransitVan, "transit_van"},
    {eVehicle_ModelCar, "model_car"},
    {eVehicle_Roadster, "roadster"},
    {eVehicle_LoveWagon, "love_wagon"},
    {eVehicle_BeastGTS_2, "beast_gts_2"},
    {eVehicle_Mundano_2, "mundano_2"},
    {eVehicle_Mamba, "mamba"},
    {eVehicle_Portsmouth, "portsmouth"},
    {eVehicle_Speeder, "speeder"},
    {eVehicle_Porka, "porka"},
    {eVehicle_Flamer, "flamer"},
    {eVehicle_Vulture, "vulture"},
    {eVehicle_Pickup_2, "pickup_2"},
    {eVehicle_ItaliGTO, "itali_tgo"},
    {eVehicle_Regal, "regal"},
    {eVehicle_MonsterBug, "monster_bug"},
    {eVehicle_Thunderhead, "thunderhead"},
    {eVehicle_Panther, "panther"},
    {eVehicle_Penetrator_2, "penetrator_2"},
    {eVehicle_LeBonham, "lebonham"},
    {eVehicle_Stinger, "stinger"},
    {eVehicle_F19, "f19"},
    {eVehicle_Brigham, "brigham"},
    {eVehicle_StingerZ29, "stinger_z29"},
    {eVehicle_Classic, "classic"},
    {eVehicle_29Special, "29_special"},
    {eVehicle_ItaliGTB, "itali_gtb"},
    {eVehicle_Hotrod, "hotrod"},
    {eVehicle_Limousine_2, "limousine_2"},
    {eVehicle_Impaler_2, "impaler_2"},
    {eVehicle_Helicopter, "helicopter"},
};

impl_enum_strings(eCarSeat)
{
    {eCarSeat_Driver, "driver"},
    {eCarSeat_Passenger, "passenger"},
    {eCarSeat_PassengerExtra, "passenger_extra"},
    {eCarSeat_Any, "any"},
};

impl_enum_strings(eGameObjectClass)
{
    {eGameObjectClass_Pedestrian, "pedestrian"},
    {eGameObjectClass_Car, "car"},
    {eGameObjectClass_Projectile, "projectile"},
    {eGameObjectClass_Crate, "crate"},
    {eGameObjectClass_Powerup, "powerup"},
    {eGameObjectClass_Decoration, "decoration"},
    {eGameObjectClass_Obstacle, "obstacle"},
    {eGameObjectClass_Explosion, "explosion"},
};

impl_enum_strings(ePedestrianDeathReason)
{
    {ePedestrianDeathReason_null, "None"},
    {ePedestrianDeathReason_FallFromHeight, "FallFromHeight"},
    {ePedestrianDeathReason_Shot, "Shot"},
    {ePedestrianDeathReason_BlownUp, "BlownUp"},
    {ePedestrianDeathReason_Fried, "Fried"},
    {ePedestrianDeathReason_Electrocuted, "Electrocuted"},
    {ePedestrianDeathReason_Drowned, "Drowned"},
    {ePedestrianDeathReason_Smashed, "Smashed"},
    {ePedestrianDeathReason_Beaten, "Beaten"},
    {ePedestrianDeathReason_Unknown, "Unknown"},    
};

impl_enum_strings(eProjectileType)
{
    {eProjectileType_Bullet, "bullet"},
    {eProjectileType_Flame, "flame"},
    {eProjectileType_Missile, "missile"},
};

impl_enum_strings(eWeaponFireType)
{
    {eWeaponFireType_Melee, "melee"},
    {eWeaponFireType_Projectile, "projectile"},
};

impl_enum_strings(eSpriteDrawOrder)
{
    {eSpriteDrawOrder_Background, "background"},
    {eSpriteDrawOrder_GroundDecals, "ground"},
    {eSpriteDrawOrder_Corpse, "corpse"},
    {eSpriteDrawOrder_TireMarks, "tireMarks"},
    {eSpriteDrawOrder_MapObject, "mapObject"},
    {eSpriteDrawOrder_Pedestrian, "pedestrian"},
    {eSpriteDrawOrder_CarPassenger, "carPassenger"},
    {eSpriteDrawOrder_Car, "car"},
    {eSpriteDrawOrder_ConvetibleCarPassenger, "convertibleCarPassenger"},
    {eSpriteDrawOrder_CarRoof, "carRoof"},
    {eSpriteDrawOrder_JumpingPedestrian, "jumpingPedestrian"},
    {eSpriteDrawOrder_Trees, "trees"},
    {eSpriteDrawOrder_Projectiles, "projectiles"},
    {eSpriteDrawOrder_Explosion, "explosion"},
    {eSpriteDrawOrder_HUD_Background, "hud_background"},
    {eSpriteDrawOrder_HUD_TextMessages, "hud_textMessages"},
    {eSpriteDrawOrder_HUD_Arrow, "hud_arrow"},
    {eSpriteDrawOrder_Foreground, "foreground"},
};

impl_enum_strings(ePedestrianType)
{
    {ePedestrianType_Player1, "player1"},
    {ePedestrianType_Player2, "player2"},
    {ePedestrianType_Player3, "player3"},
    {ePedestrianType_Player4, "player4"},
    {ePedestrianType_Civilian, "civilian"},
    {ePedestrianType_Police, "police"},
    {ePedestrianType_HareKrishnasGang, "hare_krishnas_gang"},
    {ePedestrianType_Medical, "medical"},
    {ePedestrianType_Fireman, "fireman"},
};

impl_enum_strings(eWeatherEffect)
{
    {eWeatherEffect_Sun, "sun"},
    {eWeatherEffect_Snow, "snow"},
    {eWeatherEffect_Rain, "rain"},
    {eWeatherEffect_Fog, "fog"},
};

impl_enum_strings(eGameMusicMode)
{
    {eGameMusicMode_Disabled, "disabled"},
    {eGameMusicMode_Radio, "radio"},
    {eGameMusicMode_Constant, "constant"},
};

impl_enum_strings(eMusicTrack)
{
    {eMusicTrack_Menu, "menu"},
    {eMusicTrack_NCT, "n_ct"},
    {eMusicTrack_Radio76, "radio_76"},
    {eMusicTrack_HeadRadio, "head_radio"},
    {eMusicTrack_TheFix, "the_fix"},
    {eMusicTrack_ItsUnleashed, "its_unleashed"},
    {eMusicTrack_FergusBuckner, "fergus_buckner"},
    {eMusicTrack_BrooklynUnderground, "brooklyn_underground"},
    {eMusicTrack_Emergency, "emergency"},
    {eMusicTrack_City, "city"},
};

impl_enum_strings(eRadioPreset)
{
    {eRadioPreset_Sports, "sports"},
    {eRadioPreset_Muscle, "muscle"},
    {eRadioPreset_Retro, "retro"},
    {eRadioPreset_Classic, "classic"},
    {eRadioPreset_Street, "street"},
    {eRadioPreset_Everyday, "everyday"},
    {eRadioPreset_Pickup, "pickup"},
    {eRadioPreset_Emergency, "emergency"},
};

impl_enum_strings(eFrontendPictureCategory)
{
    {eFrontendPictureCategory_Common, "common"},
    {eFrontendPictureCategory_Cutscene, "cutscene"},
    {eFrontendPictureCategory_GameLogo, "gamelogo"},
    {eFrontendPictureCategory_Portrait, "portrait"},
};

impl_enum_strings(ePowerupType)
{
    {ePowerupType_Pistol, "pistol"},
    {ePowerupType_MachineGun, "machine_gun"},
    {ePowerupType_RocketLauncher, "rocket_launcher"},
    {ePowerupType_Flamethrower, "flamethrower"},
    {ePowerupType_SpeedUp, "speed_up"},
    {ePowerupType_Bribe, "bribe"},
    {ePowerupType_Armor, "armor"},
    {ePowerupType_Multiplier, "multiplier"},
    {ePowerupType_JailCard, "jail_card"},
    {ePowerupType_ExtraLife, "extra_life"},
    {ePowerupType_InfoSign, "info_sign"},
    {ePowerupType_MissionPrize, "mission_prize"},
};

impl_enum_strings(eMissionCommand)
{
    {eMissionCommand_Startup, "STARTUP"},
    {eMissionCommand_Kickstart, "KICKSTART"},
    {eMissionCommand_NextKick, "NEXT_KICK"},
    {eMissionCommand_KillProcess, "KILL_PROCESS"},
    {eMissionCommand_KillSideProc, "KILL_SIDE_PROC"},
    {eMissionCommand_KillSpecProc, "KILL_SPEC_PROC"},
    {eMissionCommand_KeepThisProc, "KEEP_THIS_PROC"},
    {eMissionCommand_Reset, "RESET"},
    {eMissionCommand_ResetWithBriefs, "RESET_WITH_BRIEFS"},
    {eMissionCommand_MissionEnd, "MISSION_END"},
    {eMissionCommand_DoNowt, "DONOWT"},
    {eMissionCommand_Enable, "ENABLE"},
    {eMissionCommand_Disable, "DISABLE"},
    {eMissionCommand_SetKillTrig, "SET_KILLTRIG"},
    {eMissionCommand_Survive, "SURVIVE"},
    {eMissionCommand_IncCount, "INCCOUNT"},
    {eMissionCommand_DecCount, "DECCOUNT"},
    {eMissionCommand_Compare, "COMPARE"},
    {eMissionCommand_DeadArrested, "DEAD_ARRESTED"},
    {eMissionCommand_IsPedInCar, "IS_PED_IN_CAR"},
    {eMissionCommand_DropWantedLevel, "DROP_WANTED_LEVEL"},
    {eMissionCommand_AddALife, "ADD_A_LIFE"},
    {eMissionCommand_Goto, "GOTO"},
    {eMissionCommand_Locate, "LOCATE"},
    {eMissionCommand_Destroy, "DESTROY"},
    {eMissionCommand_IsGoalDead, "IS_GOAL_DEAD"},
    {eMissionCommand_GeneralOnscreen, "GENERAL_ONSCREEN"},
    {eMissionCommand_PlayerAreBothOnscreen, "PLAYER_ARE_BOTH_ONSCREEN"},
    {eMissionCommand_ParkedOn, "PARKED_ON"},
    {eMissionCommand_CheckCar, "CHECK_CAR"},
    {eMissionCommand_Steal, "STEAL"},
    {eMissionCommand_LockDoor, "LOCK_DOOR"},
    {eMissionCommand_UnlockDoor, "UNLOCK_DOOR"},
    {eMissionCommand_ExplodeCar, "EXPLODE_CAR"},
    {eMissionCommand_KillCar, "KILL_CAR"},
    {eMissionCommand_StartModel, "START_MODEL"},
    {eMissionCommand_DoModel, "DO_MODEL"},
    {eMissionCommand_ReturnControl, "RETURN_CONTROL"},
    {eMissionCommand_BankRobbery, "BANK_ROBBERY"},
    {eMissionCommand_BankAlarmOn, "BANK_ALARM_ON"},
    {eMissionCommand_BankAlarmOff, "BANK_ALARM_OFF"},
    {eMissionCommand_IncHeads, "INC_HEADS"},
    {eMissionCommand_ScoreCheck, "SCORE_CHECK"},
    {eMissionCommand_FreezeEnter, "FREEZE_ENTER"},
    {eMissionCommand_UnfreezeEnter, "UNFREEZE_ENTER"},
    {eMissionCommand_FreezeTimed, "FREEZE_TIMED"},
    {eMissionCommand_SetNoCollide, "SET_NO_COLLIDE"},
    {eMissionCommand_SetCollide, "SET_COLLIDE"},
    {eMissionCommand_FreeUpCar, "FREEUP_CAR"},
    {eMissionCommand_ParkedPixelsOn, "PARKED_PIXELS_ON"},
    {eMissionCommand_End, "END"},
    {eMissionCommand_MPhone, "MPHONE"},
    {eMissionCommand_Answer, "ANSWER"},
    {eMissionCommand_MakeObj, "MAKEOBJ"},
    {eMissionCommand_KillObj, "KILL_OBJ"},
    {eMissionCommand_PedOn, "PED_ON"},
    {eMissionCommand_PedSendTo, "PED_SENDTO"},
    {eMissionCommand_WaitForPed, "WAIT_FOR_PED"},
    {eMissionCommand_RemapPed, "REMAP_PED"},
    {eMissionCommand_ChangePedType, "CHANGE_PED_TYPE"},
    {eMissionCommand_KillPed, "KILL_PED"},
    {eMissionCommand_ExplPed, "EXPL_PED"},
    {eMissionCommand_PedWeapon, "PED_WEAPON"},
    {eMissionCommand_PedPolice, "PED_POLICE"},
    {eMissionCommand_IsPedArrested, "IS_PED_ARRESTED"},
    {eMissionCommand_SetPedSpeed, "SET_PED_SPEED"},
    {eMissionCommand_IsPedStunned, "IS_PED_STUNNED"},
    {eMissionCommand_CarOn, "CAR_ON"},
    {eMissionCommand_PixelCarOn, "PIXEL_CAR_ON"},
    {eMissionCommand_HellOn, "HELL_ON"},
    {eMissionCommand_DummyOn, "DUMMYON"},
    {eMissionCommand_DummyOff, "DUMMY_OFF"},
    {eMissionCommand_DummyDriveOn, "DUMMY_DRIVE_ON"},
    {eMissionCommand_PedOutOfCar, "PED_OUT_OF_CAR"},
    {eMissionCommand_GetDriverInfo, "GET_DRIVER_INFO"},
    {eMissionCommand_GetCarInfo, "GET_CAR_INFO"},
    {eMissionCommand_PedBack, "PED_BACK"},
    {eMissionCommand_SendTo, "SENDTO"},
    {eMissionCommand_SetupRepo, "SETUP_REPO"},
    {eMissionCommand_DoRepo, "DO_REPO"},
    {eMissionCommand_Obtain, "OBTAIN"},
    {eMissionCommand_Throw, "THROW"},
    {eMissionCommand_HuntOn, "HUNTON"},
    {eMissionCommand_HuntOff, "HUNTOFF"},
    {eMissionCommand_ModelHunt, "MODEL_HUNT"},
    {eMissionCommand_SetBomb, "SETBOMB"},
    {eMissionCommand_ArmedMess, "ARMEDMESS"},
    {eMissionCommand_DisarmMess, "DISARMMESS"},
    {eMissionCommand_Explode, "EXPLODE"},
    {eMissionCommand_ExplNoFire, "EXPL_NO_FIRE"},
    {eMissionCommand_PlainExplBuilding, "PLAIN_EXPL_BUILDING"},
    {eMissionCommand_ExplLast, "EXPL_LAST"},
    {eMissionCommand_DropOn, "DROP_ON"},
    {eMissionCommand_KillDrop, "KILL_DROP"},
    {eMissionCommand_GotoDropoff, "GOTO_DROPOFF"},
    {eMissionCommand_Arrow, "ARROW"},
    {eMissionCommand_ArrowCar, "ARROWCAR"},
    {eMissionCommand_ArrowPed, "ARROWPED"},
    {eMissionCommand_ArrowOff, "ARROW_OFF"},
    {eMissionCommand_RedArrow, "RED_ARROW"},
    {eMissionCommand_RedArrowOff, "RED_ARROW_OFF"},
    {eMissionCommand_PowerUpOn, "POWERUP_ON"},
    {eMissionCommand_PowerUpOff, "POWERUP_OFF"},
    {eMissionCommand_IsPowerUpDone, "IS_POWERUP_DONE"},
    {eMissionCommand_IsPlayerOnTrain, "IS_PLAYER_ON_TRAIN"},
    {eMissionCommand_WreckTrain, "WRECK_A_TRAIN"},
    {eMissionCommand_ChangeBlock, "CHANGE_BLOCK"},
    {eMissionCommand_ChangeType, "CHANGE_TYPE"},
    {eMissionCommand_DoorOn, "DOOR_ON"},
    {eMissionCommand_DoorOff, "DOOR_OFF"},
    {eMissionCommand_OpenDoor, "OPEN_DOOR"},
    {eMissionCommand_CloseDoor, "CLOSE_DOOR"},
    {eMissionCommand_Park, "PARK"},
    {eMissionCommand_MessageBrief, "MESSAGE_BRIEF"},
    {eMissionCommand_FrenzyBrief, "FRENZY_BRIEF"},
    {eMissionCommand_PhoneBrief, "BRIEF"},
    {eMissionCommand_SpeechBrief, "SPEECH_BRIEF"},
    {eMissionCommand_MobileBrief, "MOBILE_BRIEF"},
    {eMissionCommand_PagerBrief, "P_BRIEF"},
    {eMissionCommand_PagerBriefTimed, "P_BRIEF_TIMED"},
    {eMissionCommand_CancelBriefing, "CANCEL_BRIEFING"},
    {eMissionCommand_KfProcess, "KF_PROCESS"},
    {eMissionCommand_ResetKf, "RESET_KF"},
    {eMissionCommand_FrenzySet, "FRENZY_SET"},
    {eMissionCommand_FrenzyCheck, "FRENZY_CHECK"},
    {eMissionCommand_StopFrenzy, "STOP_FRENZY"},
    {eMissionCommand_KfBriefTimed, "KF_BRIEF_TIMED"},
    {eMissionCommand_KfCancelBriefing, "KF_CANCEL_BRIEFING"},
    {eMissionCommand_KfBriefGeneral, "KF_BRIEF_GENERAL"},
    {eMissionCommand_KfCancelGeneral, "KF_CANCEL_GENERAL"},
};

impl_enum_strings(eMissionObjectType)
{
    {eMissionObjectType_Car, "CAR"},
    {eMissionObjectType_Ped, "PED"},
    {eMissionObjectType_Object, "OBJECT"},
    {eMissionObjectType_Player, "PLAYER"},
    {eMissionObjectType_Driver, "DRIVER"},
    {eMissionObjectType_Parked, "PARKED"},
    {eMissionObjectType_Model, "MODEL"},
    {eMissionObjectType_Telephone, "TELEPHONE"},
    {eMissionObjectType_Trigger, "TRIGGER"},
    {eMissionObjectType_Door, "DOOR"},
    {eMissionObjectType_Target, "TARGET"},
    {eMissionObjectType_Future, "FUTURE"},
    {eMissionObjectType_Counter, "COUNTER"},
    {eMissionObjectType_Crane, "CRANE"},
    {eMissionObjectType_Clock, "CLOCK"},
    {eMissionObjectType_Dummy, "DUMMY"},
    {eMissionObjectType_Spray, "SPRAY"},
    {eMissionObjectType_Barrier, "BARRIER"},
    {eMissionObjectType_Escort, "ESCORT"},
    {eMissionObjectType_CarBomb, "CARBOMB"},
    {eMissionObjectType_BombShop, "BOMBSHOP"},
    {eMissionObjectType_Escorted, "ESCORTED"},
    {eMissionObjectType_Stopped, "STOPPED"},
    {eMissionObjectType_Init, "INIT"},
    {eMissionObjectType_FuturePed, "FUTUREPED"},
    {eMissionObjectType_CarTrigger, "CARTRIGGER"},
    {eMissionObjectType_FutureDrop, "FUTUREDROP"},
    {eMissionObjectType_Hells, "HELLS"},
    {eMissionObjectType_DriverPark, "DRIVER_PARK"},
    {eMissionObjectType_FutureCar, "FUTURECAR"},
    {eMissionObjectType_OneTrigger, "ONETRIGGER"},
    {eMissionObjectType_ModelBarrier, "MODEL_BARRIER"},
    {eMissionObjectType_MovingTrig, "MOVING_TRIG"},
    {eMissionObjectType_SpecificBarr, "SPECIFIC_BARR"},
    {eMissionObjectType_MPhones, "MPHONES"},
    {eMissionObjectType_ModelDoor, "MODEL_DOOR"},
    {eMissionObjectType_GtaDemand, "GTA_DEMAND"},
    {eMissionObjectType_MyModel, "MY_MODEL"},
    {eMissionObjectType_BombShopCost, "BOMBSHOP_COST"},
    {eMissionObjectType_PhoneTogg, "PHONE_TOGG"},
    {eMissionObjectType_SpecificDoor, "SPECIFIC_DOOR"},
    {eMissionObjectType_TargetScore, "TARGET_SCORE"},
    {eMissionObjectType_DumMissionTrig, "DUM_MISSION_TRIG"},
    {eMissionObjectType_CorrectModTrig, "CORRECT_MOD_TRIG"},
    {eMissionObjectType_CorrectCarTrig, "CORRECT_CAR_TRIG"},
    {eMissionObjectType_ClockStart, "CLOCK_START"},
    {eMissionObjectType_ClockStop, "CLOCK_STOP"},
    {eMissionObjectType_MidpointMulti, "MIDPOINT_MULTI"},
    {eMissionObjectType_MidMultiSetup, "MID_MULTI_SETUP"},
    {eMissionObjectType_FinalMulti, "FINAL_MULTI"},
    {eMissionObjectType_PowerUp, "POWERUP"},
    {eMissionObjectType_BlockInfo, "BLOCK_INFO"},
    {eMissionObjectType_SpecificDoorBomb, "SPECIFIC_DOOR_BOMB"},
    {eMissionObjectType_MovingTrigHired, "MOVING_TRIG_HIRED"},
    {eMissionObjectType_SetupSpeed, "SETUP_SPEED"},
    {eMissionObjectType_CarBombTrig, "CARBOMB_TRIG"},
    {eMissionObjectType_DamageTrig, "DAMAGE_TRIG"},
    {eMissionObjectType_GunTrig, "GUN_TRIG"},
    {eMissionObjectType_GunScreenTrig, "GUN_SCREEN_TRIG"},
    {eMissionObjectType_CarDestroyTrig, "CARDESTROY_TRIG"},
    {eMissionObjectType_CarWaitTrig, "CARWAIT_TRIG"},
    {eMissionObjectType_PedCarTrig, "PEDCAR_TRIG"},
    {eMissionObjectType_CannonStart, "CANNON_START"},
    {eMissionObjectType_DumPedBlockTrig, "DUM_PED_BLOCK_TRIG"},
    {eMissionObjectType_ParkedPixels, "PARKED_PIXELS"},
    {eMissionObjectType_ChopperEndpoint, "CHOPPER_ENDPOINT"},
    {eMissionObjectType_MissionCounter, "MISSION_COUNTER"},
    {eMissionObjectType_SecretMissionCounter, "SECRET_MISSION_COUNTER"},
    {eMissionObjectType_MissionTotal, "MISSION_TOTAL"},
    {eMissionObjectType_CarStuckTrig, "CARSTUCK_TRIG"},
    {eMissionObjectType_BasicBarrier, "BASIC_BARRIER"},
    {eMissionObjectType_AltDamageTrig, "ALT_DAMAGE_TRIG"},
};
impl_enum_strings(eScoreEvent)
{
    {eScoreEvent_KillPedestrian, "kill_pedestrian"},
    {eScoreEvent_KillPolice, "kill_police"},
    {eScoreEvent_KillHareKrishna, "kill_hare_krishna"},
    {eScoreEvent_KillPlayer, "kill_player"},
    {eScoreEvent_KillMissionEnemy, "kill_mission_enemy"},
    {eScoreEvent_KillMissionCarShooter, "kill_mission_car_shooter"},
    {eScoreEvent_DestroyCar, "destroy_car"},
    {eScoreEvent_DestroyPoliceCar, "destroy_police_car"},
    {eScoreEvent_DestroyAmbulance, "destroy_ambulance"},
    {eScoreEvent_DestroyFireTruck, "destroy_fire_truck"},
    {eScoreEvent_StealCar, "steal_car"},
    {eScoreEvent_StealBike, "steal_bike"},
    {eScoreEvent_StealBus, "steal_bus"},
    {eScoreEvent_StealCoach, "steal_coach"},
    {eScoreEvent_StealLimousine, "steal_limousine"},
    {eScoreEvent_StealPoliceCar, "steal_police_car"},
    {eScoreEvent_StealAmbulance, "steal_ambulance"},
    {eScoreEvent_StealFireTruck, "steal_fire_truck"},
};

impl_enum_strings(eCrime)
{
    {eCrime_CrashCar, "crash_car"},
    {eCrime_RunOverPedestrian, "run_over_pedestrian"},
    {eCrime_StealTrain, "steal_train"},
    {eCrime_StealCar, "steal_car"},
    {eCrime_HitCar, "hit_car"},
    {eCrime_KillPedestrian, "kill_pedestrian"},
    {eCrime_RobBank, "rob_bank"},
};
