//-------------------------------------------------------------------------
/*
This file is part of SW Chosen (VoidSW with the NotBlood Chosen features).
GPL 2, see package/common/gpl-2.0.txt.
*/
//-------------------------------------------------------------------------

// SW Chosen: match types for WangBang (swmodes.cpp)

#pragma once

#include <stdint.h>

struct PLAYERstruct;
typedef struct PLAYERstruct *PLAYERp;

enum
{
    kChosenMatchWangBang = 0,
    kChosenMatchGunGame,
    kChosenMatchLastMan,
    kChosenMatchJuggernaut,
    kChosenMatchMax
};

extern int32_t gSwMatch;     // the menu's choice
extern int gChosenMatch;     // the running game's

const char *chosenMatchName(int nMatch);
void chosenModeStart(int nMatch);                    // a new game: the host's (or the bot match's) choice
void chosenModeKill(PLAYERp pp, PLAYERp killer);     // DoPlayerDeathMessage
void chosenModeDeath(PLAYERp pp);                    // DoPlayerBeginDie: every death
bool chosenModeMayRespawn(PLAYERp pp);               // DoPlayerDeathCheckKeys
void chosenModeTick(void);                           // domovethings, every tic
