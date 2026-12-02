//-------------------------------------------------------------------------
/*
This file is part of SW Chosen (VoidSW with the NotBlood Chosen features).
GPL 2, see package/common/gpl-2.0.txt.
*/
//-------------------------------------------------------------------------

// SW Chosen: co-op saves for network games (after NotBlood Chosen's carry-over saves).
//
// Save Game in a co-op network game saves on every machine at once (the player who saves sends a
// packet to the others): the level, the skill and every player's weapons, ammo, inventory, armor and
// health, by player name, in coopsave<N>.txt. The host continues one with Continue in Net Options:
// the level starts over for everybody with the saved gear (players are matched by name; whoever
// wasn't in the save starts as usual). Shadow Warrior's lockstep network game can't load a running
// game's state on all machines, so a save restarts its level instead of continuing mid-level.

#include "build.h"

#include "names2.h"
#include "game.h"
#include "network.h"
#include "panel.h"
#include "swcoop.h"

extern SWBOOL InMenuLevel;

int32_t gSwCoopContinue;   // Net Options: 0 a new game, 1-10 continue that co-op save

namespace {

struct LOADOUT
{
    char name[32];
    int32_t weapons;
    int16_t ammo[MAX_WEAPONS];
    int8_t inventory[MAX_INVENTORY];
    int16_t percent[MAX_INVENTORY];
    int16_t armor, health;
};

LOADOUT pending[MAX_SW_PLAYERS_REG];
int nPending;          // loadouts to give at the next level start (from the host's continue)
bool bApply;

void FileName(int slot, char *buf, int size)
{
    Bsnprintf(buf, size, "coopsave%d.txt", slot);
}

bool CoopNetGame(void)
{
    return CommEnabled && numplayers > 1 && gNet.MultiGameType == MULTI_GAME_COOPERATIVE && !InMenuLevel;
}

void WriteSlot(int slot)
{
    char file[32];
    FileName(slot, file, sizeof(file));
    FILE *fp = fopen(file, "w");
    if (!fp)
        return;
    fprintf(fp, "SWCOOP 1\n%d %d\n", Level, Skill);
    short p;
    TRAVERSE_CONNECT(p)
    {
        PLAYERp pp = Player + p;
        USERp u = pp->PlayerSprite >= 0 ? User[pp->PlayerSprite] : NULL;
        fprintf(fp, "player %s\n%d %d %d\n", pp->PlayerName[0] ? pp->PlayerName : "Player", pp->WpnFlags, pp->Armor,
                u ? max<int>(u->Health, 1) : 100);
        for (int i = 0; i < MAX_WEAPONS; i++)
            fprintf(fp, "%d ", pp->WpnAmmo[i]);
        fprintf(fp, "\n");
        for (int i = 0; i < MAX_INVENTORY; i++)
            fprintf(fp, "%d %d ", pp->InventoryAmount[i], pp->InventoryPercent[i]);
        fprintf(fp, "\n");
    }
    fclose(fp);
}

// reads a save: level and skill, and the loadouts into pending; false when there is none
bool ReadSlot(int slot, int *pLevel, int *pSkill, LOADOUT *pList, int *pCount)
{
    char file[32], line[128];
    FileName(slot, file, sizeof(file));
    FILE *fp = fopen(file, "r");
    if (!fp)
        return false;
    int level = 0, skill = 0, n = 0;
    bool ok = fgets(line, sizeof(line), fp) && !strncmp(line, "SWCOOP 1", 8) && fscanf(fp, "%d %d\n", &level, &skill) == 2;
    while (ok && n < MAX_SW_PLAYERS_REG && fgets(line, sizeof(line), fp))
    {
        if (strncmp(line, "player ", 7))
            continue;
        LOADOUT &l = pList[n];
        memset(&l, 0, sizeof(l));
        Bstrncpyz(l.name, line + 7, sizeof(l.name));
        l.name[strcspn(l.name, "\r\n")] = 0;
        int w, a, h;
        if (fscanf(fp, "%d %d %d", &w, &a, &h) != 3)
            break;
        l.weapons = w, l.armor = (int16_t)a, l.health = (int16_t)h;
        for (int i = 0; i < MAX_WEAPONS; i++)
        {
            int v = 0;
            fscanf(fp, "%d", &v);
            l.ammo[i] = (int16_t)v;
        }
        for (int i = 0; i < MAX_INVENTORY; i++)
        {
            int v = 0, pct = 0;
            fscanf(fp, "%d %d", &v, &pct);
            l.inventory[i] = (int8_t)v, l.percent[i] = (int16_t)pct;
        }
        fgets(line, sizeof(line), fp);
        n++;
    }
    fclose(fp);
    if (!ok)
        return false;
    *pLevel = level, *pSkill = skill, *pCount = n;
    return true;
}

} // namespace

bool chosenCoopCanSave(void)
{
    return CoopNetGame() && !TEST(Player[myconnectindex].Flags, PF_DEAD);
}

// Save Game in a co-op network game: everybody saves now
void chosenCoopSave(int slot)
{
    if (!CoopNetGame())
        return;
    WriteSlot(slot);
    uint8_t buf[2] = { PACKET_TYPE_CHOSEN_COOPSAVE, (uint8_t)slot };
    netbroadcastpacket(buf, sizeof(buf));
    sprintf(ds, "Co-op game saved in slot %d on every machine", slot + 1);
    adduserquote(ds);
}

void chosenCoopReceiveSave(const uint8_t *buf, int len)
{
    if (len < 2 || !CoopNetGame())
        return;
    WriteSlot(buf[1]);
    sprintf(ds, "Co-op game saved in slot %d", buf[1] + 1);
    adduserquote(ds);
}

const char *chosenCoopSlotText(int slot)
{
    static char text[48];
    int level, skill, count;
    static LOADOUT tmp[MAX_SW_PLAYERS_REG];
    if (slot < 0 || !ReadSlot(slot, &level, &skill, tmp, &count))
        return NULL;
    const char *desc = level > 0 && level < MAX_LEVELS && LevelInfo[level].Description ? LevelInfo[level].Description : "";
    Bsnprintf(text, sizeof(text), "%s (%d players)", desc[0] ? desc : LevelInfo[level].LevelName, count);
    return text;
}

// host, starting a network game: the save's level, and its loadouts to everybody (before the new
// game packet). False when there is no such save (a new game then).
bool chosenCoopContinue(int slot, short *pLevel, short *pSkill)
{
    int level, skill, count;
    if (!ReadSlot(slot, &level, &skill, pending, &count))
        return false;
    *pLevel = (short)level, *pSkill = (short)skill;
    nPending = count;
    for (int i = 0; i < count; i++)
    {
        uint8_t buf[2 + sizeof(LOADOUT)];
        buf[0] = PACKET_TYPE_CHOSEN_LOADOUT;
        buf[1] = (uint8_t)i;
        memcpy(buf + 2, &pending[i], sizeof(LOADOUT));
        netbroadcastpacket(buf, sizeof(buf));
    }
    return true;
}

void chosenCoopReceiveLoadout(const uint8_t *buf, int len)
{
    if (len < (int)(2 + sizeof(LOADOUT)) || buf[1] >= MAX_SW_PLAYERS_REG)
        return;
    memcpy(&pending[buf[1]], buf + 2, sizeof(LOADOUT));
    nPending = max<int>(nPending, buf[1] + 1);
}

// the new game packet (every machine): continue with the loadouts, or forget them
void chosenCoopStart(bool bContinue)
{
    bApply = bContinue && nPending > 0;
    if (!bApply)
        nPending = 0;
}

// InitRunLevel, on every machine once the players are there: the saved gear
void chosenCoopApply(void)
{
    if (!bApply)
        return;
    bApply = false;
    short p;
    TRAVERSE_CONNECT(p)
    {
        PLAYERp pp = Player + p;
        for (int i = 0; i < nPending; i++)
        {
            LOADOUT const &l = pending[i];
            if (Bstrcasecmp(l.name, pp->PlayerName))
                continue;
            pp->WpnFlags = l.weapons | BIT(WPN_FIST) | BIT(WPN_SWORD);
            memcpy(pp->WpnAmmo, l.ammo, sizeof(pp->WpnAmmo));
            for (int k = 0; k < MAX_INVENTORY; k++)
                pp->InventoryAmount[k] = l.inventory[k], pp->InventoryPercent[k] = l.percent[k];
            pp->Armor = l.armor;
            if (pp->PlayerSprite >= 0 && User[pp->PlayerSprite])
                User[pp->PlayerSprite]->Health = l.health;
            PlayerUpdateHealth(pp, 0);
            PlayerUpdateArmor(pp, 0);
            break;
        }
    }
    nPending = 0;
    adduserquote("Co-op game continued with your saved gear");
}
