//-------------------------------------------------------------------------
/*
This file is part of SW Chosen (VoidSW with the NotBlood Chosen features).
GPL 2, see package/common/gpl-2.0.txt.
*/
//-------------------------------------------------------------------------

// SW Chosen: the Gun Game (swmodes.cpp)

#pragma once

#include <stdint.h>

struct PLAYERstruct;
typedef struct PLAYERstruct *PLAYERp;

extern int32_t gSwGunGame;   // menu / command line: 1 Gun Game
extern int gChosenGunGame;   // the running game's

void chosenModeStart(int nGunGame);           // a new game: the host's (or the bot match's) choice
void chosenModeKill(PLAYERp pp, PLAYERp killer);  // DoPlayerDeathMessage
void chosenModeTick(void);                    // domovethings, every tic
