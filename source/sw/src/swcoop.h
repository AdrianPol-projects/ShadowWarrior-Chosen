//-------------------------------------------------------------------------
/*
This file is part of SW Chosen (VoidSW with the NotBlood Chosen features).
GPL 2, see package/common/gpl-2.0.txt.
*/
//-------------------------------------------------------------------------

// SW Chosen: co-op saves for network games (swcoop.cpp)

#pragma once

#include <stdint.h>

#define PACKET_TYPE_CHOSEN_COOPSAVE 200   // everybody saves now (slot)
#define PACKET_TYPE_CHOSEN_LOADOUT  201   // the host's continue: one saved player's gear

extern int32_t gSwCoopContinue;   // Net Options: 0 new game, 1-10 continue that save

bool chosenCoopCanSave(void);
void chosenCoopSave(int slot);                                   // Save Game in a co-op network game
void chosenCoopReceiveSave(const uint8_t *buf, int len);
const char *chosenCoopSlotText(int slot);                        // NULL: no save in that slot
bool chosenCoopContinue(int slot, short *pLevel, short *pSkill); // host, before the new game packet
void chosenCoopReceiveLoadout(const uint8_t *buf, int len);
void chosenCoopStart(bool bContinue);                            // the new game packet, every machine
void chosenCoopApply(void);                                      // InitRunLevel, every machine
