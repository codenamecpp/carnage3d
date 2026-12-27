#pragma once

class GameCamera2D;
class GuiDrawContext;
class Font;

enum eHUDBigFontMessage
{
    eHUDBigFontMessage_MissionComplete,
    eHUDBigFontMessage_MissionFailed,
    eHUDBigFontMessage_KillFrenzy,
    eHUDBigFontMessage_FrenzyFailed,
    eHUDBigFontMessage_ExtraLifeBonus,
    eHUDBigFontMessage_Gouranga,
    eHUDBigFontMessage_YouGotIt,
    eHUDBigFontMessage_FrenzyPassed,
    eHUDBigFontMessage_BonusLost,
    eHUDBigFontMessage_Busted,
    eHUDBigFontMessage_Wasted,
    eHUDBigFontMessage_GoGoGo,
    eHUDBigFontMessage_COUNT
};

// Mission timers on screen
enum eMissionTimer
{
    eMissionTimer_KillFrenzy, // car frenzy only, frenzy on foot uses weapon time
    eMissionTimer_General,
    eMissionTimer_COUNT
};
