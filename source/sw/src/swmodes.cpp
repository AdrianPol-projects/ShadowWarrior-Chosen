//-------------------------------------------------------------------------
/*
This file is part of SW Chosen (VoidSW with the NotBlood Chosen features).
GPL 2, see package/common/gpl-2.0.txt.
*/
//-------------------------------------------------------------------------

// SW Chosen: match types for WangBang (network games and bot matches). Shadow Warrior's network game
// runs in lockstep, so all of this happens in the game's own tic (domovethings, DoPlayerBeginDie,
// DoPlayerDeathMessage) on every machine alike, with nothing random.
//
//   Gun Game           every kill gives the next weapon (Uzi, riot gun, rail gun, missiles, guardian
//                      head, grenades, shurikens, the sword); a sword kill wins.
//   Last Man Standing  3 lives each; who is out stays down; the last one left wins the round.
//   Juggernaut         the first to score becomes the juggernaut (300 health, bigger); who kills the
//                      juggernaut becomes it; 10 kills as the juggernaut win.

#include "build.h"

#include "names2.h"
#include "game.h"
#include "player.h"
#include "weapon.h"
#include "network.h"
#include "swmodes.h"

int32_t gSwMatch;     // the menu's choice (the host's goes to everybody in the new game packet)
int gChosenMatch;     // the running game's

namespace {

const short kOrder[] = { WPN_UZI, WPN_SHOTGUN, WPN_RAIL, WPN_MICRO, WPN_HOTHEAD, WPN_GRENADE, WPN_STAR, WPN_SWORD };
int const kSteps = sizeof(kOrder) / sizeof(kOrder[0]);
int const kLives = 3;
int const kJuggernautWin = 10;
int const kJuggernautHealth = 300;

uint8_t gunLevel[MAX_SW_PLAYERS_REG];
uint8_t lives[MAX_SW_PLAYERS_REG];
uint8_t juggPoints[MAX_SW_PLAYERS_REG];
int juggernaut = -1;

bool Active(int mode)
{
    return gChosenMatch == mode && numplayers > 1
        && (gNet.MultiGameType == MULTI_GAME_COMMBAT || gNet.MultiGameType == MULTI_GAME_AI_BOTS);
}

void Announce(const char *text)
{
    adduserquote(text);
}

void ResetRound(void)
{
    memset(gunLevel, 0, sizeof(gunLevel));
    memset(juggPoints, 0, sizeof(juggPoints));
    for (int i = 0; i < MAX_SW_PLAYERS_REG; i++)
        lives[i] = kLives;
    juggernaut = -1;
}

int PlayerIndex(PLAYERp pp)
{
    int const k = pp ? (int)(pp - Player) : -1;
    return (unsigned)k < MAX_SW_PLAYERS_REG ? k : -1;
}

} // namespace

const char *chosenMatchName(int nMatch)
{
    static const char *const names[] = { "WangBang", "Gun Game", "Last Man Standing", "Juggernaut" };
    return names[nMatch >= 0 && nMatch < kChosenMatchMax ? nMatch : 0];
}

void chosenModeStart(int nMatch)
{
    gChosenMatch = nMatch >= 0 && nMatch < kChosenMatchMax ? nMatch : 0;
    ResetRound();
}

// every death (DoPlayerBeginDie)
void chosenModeDeath(PLAYERp pp)
{
    int const p = PlayerIndex(pp);
    if (p < 0 || !Active(kChosenMatchLastMan) || lives[p] == 0)
        return;
    lives[p]--;
    if (lives[p] == 0)
        sprintf(ds, "%s is out", pp->PlayerName);
    else
        sprintf(ds, "%s has %d %s left", pp->PlayerName, lives[p], lives[p] == 1 ? "life" : "lives");
    Announce(ds);

    // the last one with lives wins the round
    short i, left = 0, winner = -1;
    TRAVERSE_CONNECT(i)
    {
        if (i < MAX_SW_PLAYERS_REG && lives[i] > 0)
            left++, winner = i;
    }
    if (left <= 1)
    {
        sprintf(ds, "%s wins the round!", winner >= 0 ? Player[winner].PlayerName : "Nobody");
        Announce(ds);
        ResetRound();
    }
}

// may this dead player come back (DoPlayerDeathCheckKeys)?
bool chosenModeMayRespawn(PLAYERp pp)
{
    int const p = PlayerIndex(pp);
    return p < 0 || !Active(kChosenMatchLastMan) || lives[p] > 0;
}

// a kill (DoPlayerDeathMessage)
void chosenModeKill(PLAYERp pp, PLAYERp killer)
{
    int const k = PlayerIndex(killer), v = PlayerIndex(pp);
    if (k < 0 || killer == pp)
        return;
    if (Active(kChosenMatchGunGame))
    {
        if (gunLevel[k] >= kSteps - 1)
        {
            sprintf(ds, "%s wins the Gun Game!", killer->PlayerName);
            Announce(ds);
            ResetRound();
            return;
        }
        gunLevel[k]++;
        if (gunLevel[k] == kSteps - 1 && k == myconnectindex)
            Announce("The sword: one more kill wins!");
    }
    if (Active(kChosenMatchJuggernaut))
    {
        if (juggernaut < 0 || v == juggernaut)
        {
            // the first kill, or the juggernaut killed: the killer becomes it
            juggernaut = k;
            sprintf(ds, "%s is the Juggernaut!", killer->PlayerName);
            Announce(ds);
            if (killer->PlayerSprite >= 0 && User[killer->PlayerSprite])
                User[killer->PlayerSprite]->Health = kJuggernautHealth;
        }
        else if (k == juggernaut && ++juggPoints[k] >= kJuggernautWin)
        {
            sprintf(ds, "%s wins as the Juggernaut!", killer->PlayerName);
            Announce(ds);
            ResetRound();
        }
    }
}

// every tic (domovethings)
void chosenModeTick(void)
{
    short i;
    if (Active(kChosenMatchGunGame))
    {
        TRAVERSE_CONNECT(i)
        {
            PLAYERp pp = Player + i;
            if (pp->PlayerSprite < 0 || !User[pp->PlayerSprite] || i >= MAX_SW_PLAYERS_REG)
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
    if (Active(kChosenMatchJuggernaut) && juggernaut >= 0)
    {
        // the juggernaut left the game: the next kill picks a new one
        bool bThere = false;
        TRAVERSE_CONNECT(i)
        {
            if (i == juggernaut)
                bThere = true;
        }
        if (!bThere)
            juggernaut = -1;
        else
        {
            PLAYERp pp = Player + juggernaut;
            if (pp->SpriteP && pp->PlayerSprite >= 0 && User[pp->PlayerSprite] && User[pp->PlayerSprite]->Health > 0)
                pp->SpriteP->xrepeat = pp->SpriteP->yrepeat = PLAYER_NINJA_XREPEAT * 5 / 4;
        }
    }
}
