//-------------------------------------------------------------------------
/*
This file is part of SW Chosen (VoidSW with the NotBlood Chosen features).
GPL 2, see package/common/gpl-2.0.txt.
*/
//-------------------------------------------------------------------------

// SW Chosen: the Gun Game for WangBang (network games and bot matches). Every kill gives the killer
// the next weapon: Uzi, riot gun, rail gun, missiles, guardian head, grenades, shurikens, then the
// sword; a sword kill wins and everybody starts over. Shadow Warrior's network game runs in lockstep,
// so all of this happens in the game's own tic (domovethings, DoPlayerDeathMessage) on every machine
// alike, with nothing random.

#include "build.h"

#include "names2.h"
#include "game.h"
#include "player.h"
#include "weapon.h"
#include "network.h"
#include "swmodes.h"

int32_t gSwGunGame;   // the menu's choice (the host's goes to everybody in the new game packet)
int gChosenGunGame;   // the running game's

namespace {

const short kOrder[] = { WPN_UZI, WPN_SHOTGUN, WPN_RAIL, WPN_MICRO, WPN_HOTHEAD, WPN_GRENADE, WPN_STAR, WPN_SWORD };
int const kSteps = sizeof(kOrder) / sizeof(kOrder[0]);
uint8_t gunLevel[MAX_SW_PLAYERS_REG];

bool Active(void)
{
    return gChosenGunGame && numplayers > 1
        && (gNet.MultiGameType == MULTI_GAME_COMMBAT || gNet.MultiGameType == MULTI_GAME_AI_BOTS);
}

} // namespace

void chosenModeStart(int nGunGame)
{
    gChosenGunGame = nGunGame;
    memset(gunLevel, 0, sizeof(gunLevel));
}

void chosenModeKill(PLAYERp pp, PLAYERp killer)
{
    if (!Active() || !killer || killer == pp)
        return;
    int const k = killer - Player;
    if ((unsigned)k >= MAX_SW_PLAYERS_REG)
        return;
    if (gunLevel[k] >= kSteps - 1)
    {
        sprintf(ds, "%s wins the Gun Game!", killer->PlayerName);
        adduserquote(ds);
        memset(gunLevel, 0, sizeof(gunLevel));
        return;
    }
    gunLevel[k]++;
    if (gunLevel[k] == kSteps - 1 && k == myconnectindex)
        adduserquote("The sword: one more kill wins!");
}

void chosenModeTick(void)
{
    if (!Active())
        return;
    short i;
    TRAVERSE_CONNECT(i)
    {
        PLAYERp pp = Player + i;
        if (pp->PlayerSprite < 0 || !User[pp->PlayerSprite])
            continue;
        USERp u = User[pp->PlayerSprite];
        if (u->Health <= 0)
            continue;
        short const w = kOrder[gunLevel[i] < kSteps ? gunLevel[i] : kSteps - 1];
        int const mask = BIT(WPN_FIST) | BIT(WPN_SWORD) | BIT(w);
        pp->WpnFlags = (pp->WpnFlags & mask) | BIT(w);
        if (w != WPN_SWORD && DamageData[w].max_ammo > 0 && pp->WpnAmmo[w] < DamageData[w].max_ammo / 2)
            pp->WpnAmmo[w] = DamageData[w].max_ammo / 2;
        // a weapon of an earlier step (or a picked up one) in hand: the step's weapon
        int const cur = u->WeaponNum;
        int const base = (cur >= 0 && cur < MAX_WEAPONS && DamageData[cur].with_weapon != -1) ? DamageData[cur].with_weapon : cur;
        if (base != WPN_FIST && base != WPN_SWORD && base != w)
            DamageData[w].Init(pp);
    }
}
