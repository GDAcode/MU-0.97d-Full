//----------------------------------------------------------------------------
// GAME SERVER - OBJUSESKILL.CPP
// Skill use in 0.96.40 (T40). Each function carries its address in GameServer.exe.
//----------------------------------------------------------------------------
#include "StdAfx.h"
#include <winsock2.h>
#include <windef.h>
#include <crtdbg.h>
#include "..\\Include\\Public.h"
#include "..\\Include\\ProDef.h"
#include "..\\Include\\SproDef.h"
#include "..\\Include\\GMProtocol.h"
#include "..\\Common\\Winutil.h"
#include "..\\Common\\zzzItem.h"
#include "..\\Common\\Classdef.h"
#include "..\\Include\\ReadScript.h"
#include "Gameserver.h"
#include "SProtocol.h"
#include "Protocol.h"
#include "GameMain.h"
#include "giocp.h"
#include "MagicInf.h"
#include "User.h"
#include "MagicDamage.h"
#include "PartyClass.h"
#include "ObjUseSkill.h"

extern PartyClass	gParty;

CObjUseSkill gObjUseSkill;

//----------------------------------------------------------------------------
// 0.96.40 (0x004573C0): interval between skills against m_DetectSpeedHackTime. Past
// gHackCheckCount, it counts toward disconnecting and applies the penalty; with the penalty active (and
// IsIgnorePacketHackDetect on) the skill is ignored.
//----------------------------------------------------------------------------
BOOL CObjUseSkill::SpeedHackCheck(int aIndex)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	int iTimeCalc = GetTickCount()-lpObj->m_LastAttackTime;

	if( iTimeCalc < lpObj->m_DetectSpeedHackTime && iTimeCalc != 0 )
	{
		lpObj->m_DetectCount++;
		lpObj->m_SumLastAttackTime += iTimeCalc;

		if( lpObj->m_DetectCount > gHackCheckCount )
		{
			lpObj->m_DetectedHackKickCount++;

			if( gIsKickDetecHackCountLimit )
			{
				if( lpObj->m_DetectedHackKickCount > gDetectedHackKickCount )
				{
					LogAddTD("[%s][%s] %s Kick DetecHackCountLimit Over User (%d)",
						lpObj->AccountID, lpObj->Name, lMsg.Get(1900+lpObj->Class), lpObj->m_DetectedHackKickCount);
					CloseClient(aIndex);
					return FALSE;
				}
			}
			lpObj->m_SpeedHackPenalty = gSpeedHackPenalty;

			LogAddTD("[%s][%s] %s Attack Speed Is Wrong MagicSkill (%d)(%d) Penalty %d",
				lpObj->AccountID, lpObj->Name, lMsg.Get(1900+lpObj->Class),
				lpObj->m_DetectSpeedHackTime, lpObj->m_SumLastAttackTime/lpObj->m_DetectCount, lpObj->m_SpeedHackPenalty);
		}
	}
	else
	{
		lpObj->m_SumLastAttackTime = 0;
		lpObj->m_DetectCount = 0;
	}

	lpObj->m_LastAttackTime = GetTickCount();

	if( bIsIgnorePacketSpeedHackDetect )
	{
		if( lpObj->m_SpeedHackPenalty > 0 )
		{
			lpObj->m_SpeedHackPenalty--;
			LogAddTD("[%s][%s] %s Apply Attack Speed Penalty (%d left)",
				lpObj->AccountID, lpObj->Name, lMsg.Get(1900+lpObj->Class), lpObj->m_SpeedHackPenalty);
			return FALSE;
		}
	}
	return TRUE;
}

//----------------------------------------------------------------------------
// 0.96.40 (0x00457680): skills accepted by 0x1E (skill with direction).
//----------------------------------------------------------------------------
BOOL CObjUseSkill::EnableSkill(BYTE Skill)
{
	switch( Skill )
	{
	case 5 :	case 8 :	case 9 :	case 10 :	case 12 :	case 13 :	case 14 :	case 16 :
	case 24 :	case 41 :	case 42 :	case 43 :	case 47 :	case 48 :	case 49 :	case 50 :
	case 51 :	case 52 :	case 55 :
		return TRUE;
	}
	return FALSE;
}

//----------------------------------------------------------------------------
// 0.96.40 (0x00457820): mana left after the skill; -1 if not enough. Monsters do not spend.
//----------------------------------------------------------------------------
int CObjUseSkill::GetUseMana(int aIndex, CMagicInf *lpMagic)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];
	float mana = lpObj->Mana;

	if( lpObj->Type != OBJTYPE_CHARACTER ) return 0;
	if( lpMagic == NULL ) return 0;

	mana -= MagicDamageC.SkillGetMana(lpMagic->m_Skill);
	if( mana < 0 ) return -1;

	return (int)mana;
}

//----------------------------------------------------------------------------
// 0.96.40 (0x004578D0): the same for AG.
//----------------------------------------------------------------------------
int CObjUseSkill::GetUseBP(int aIndex, CMagicInf *lpMagic)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];
	int bp = lpObj->BP;

	if( lpObj->Type != OBJTYPE_CHARACTER ) return 0;
	if( lpMagic == NULL ) return 0;

	bp -= MagicDamageC.SkillGetBP(lpMagic->m_Skill);
	if( bp < 0 ) return -1;

	return bp;
}

//----------------------------------------------------------------------------
// 0.96.40 (0x00457970): directional skill (0x1E). Spends mana and AG and notifies viewers, in C3; the damage
// comes later, via 0x1D.
//----------------------------------------------------------------------------
void CObjUseSkill::UseSkill(int aIndex, CMagicInf *lpMagic, BYTE x, BYTE y, BYTE dir)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	int usemana = GetUseMana(aIndex, lpMagic);
	if( usemana < 0 ) return;

	int usebp = gObjMagicBPUse(lpObj, lpMagic);
	if( usebp < 0 ) return;

	lpObj->UseMagicNumber = lpMagic->m_Skill;
	lpObj->UseMagicTime   = GetTickCount();
	lpObj->UseMagicCount  = 0;
	lpObj->Mana = (float)usemana;
	lpObj->BP   = usebp;
	GCManaSend(lpObj->m_Index, (short)lpObj->Mana, 0xFF, 0, (WORD)lpObj->BP);

	PMSG_DURATION_MAGIC_SEND	pMsg;

	pMsg.h.c = PMHCE_BYTE;
	pMsg.h.headcode = 0x1E;
	pMsg.h.size = sizeof(pMsg);
	pMsg.MagicNumber = lpMagic->m_Skill;
	pMsg.X = x;
	pMsg.Y = y;
	pMsg.Dir = dir;
	pMsg.NumberH = HIBYTE(aIndex);
	pMsg.NumberL = LOBYTE(aIndex);

	if( lpObj->Type == OBJTYPE_CHARACTER )
		DataSend(lpObj->m_Index, (LPBYTE)&pMsg, pMsg.h.size);
	MsgSendV2(lpObj, (LPBYTE)&pMsg, pMsg.h.size);
}

//----------------------------------------------------------------------------
// 0.96.40 (0x00457B30): targeted skill (0x19).
//----------------------------------------------------------------------------
void CObjUseSkill::UseSkill(int aIndex, int aTargetIndex, CMagicInf *lpMagic)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	int usemana = GetUseMana(aIndex, lpMagic);
	if( usemana < 0 ) return;

	int usebp = GetUseBP(aIndex, lpMagic);
	if( usebp < 0 ) return;

	if( RunningSkill(aIndex, aTargetIndex, lpMagic) == TRUE )
	{
		lpObj->UseMagicNumber = lpMagic->m_Skill;
		lpObj->UseMagicTime   = GetTickCount();
		lpObj->UseMagicCount  = 0;
		lpObj->Mana = (float)usemana;
		lpObj->BP   = usebp;
		GCManaSend(aIndex, (short)lpObj->Mana, 0xFF, 0, (WORD)lpObj->BP);
	}
}

//----------------------------------------------------------------------------
// 0.96.40 (0x00457C70): what each targeted skill does. Whatever is not on the list is an attack.
//----------------------------------------------------------------------------
BOOL CObjUseSkill::RunningSkill(int aIndex, int aTargetIndex, CMagicInf *lpMagic)
{
	LPOBJECTSTRUCT lpObj       = &gObj[aIndex];
	LPOBJECTSTRUCT lpTargetObj = &gObj[aTargetIndex];
	BYTE MagicNumber = lpMagic->m_Skill;

	lpObj->m_SkillNumber = MagicNumber;

	switch( MagicNumber )
	{
	case AT_SKILL_BLOCKING :
		if( lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].IsItem() == TRUE )
		{
			if( lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].m_Type >= ITEM_SHIELD+4 &&
				lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].m_Type < ITEM_SHIELD+MAX_ITEM_INDEX )
			{
				if( lpObj->pInventory[EQUIPMENT_WEAPON_LEFT].m_Option1 )
				{
					lpObj->m_SkillTime = GetTickCount()+4000;
					GCActionSend(lpObj, AT_SKILL_BLOCKING, lpObj->m_Index);
				}
			}
		}
		break;
	case 16 :	// escudo de mana
		WizardMagicDefense(aIndex, aTargetIndex, lpMagic->m_Level);
		break;
	case AT_SKILL_HEALING :
		SkillHealing(aIndex, aTargetIndex, lpMagic->m_Level);
		break;
	case AT_SKILL_DEFENSE :
		SkillDefense(aIndex, aTargetIndex, lpMagic->m_Level);
		break;
	case AT_SKILL_ATTACK :
		SkillAttack(aIndex, aTargetIndex, lpMagic->m_Level);
		break;
	case AT_SKILL_CALLMON1 : return gObjMonsterCall(lpObj->m_Index, 26, lpObj->X-1, lpObj->Y+1);
	case AT_SKILL_CALLMON2 : return gObjMonsterCall(lpObj->m_Index, 32, lpObj->X-1, lpObj->Y+1);
	case AT_SKILL_CALLMON3 : return gObjMonsterCall(lpObj->m_Index, 21, lpObj->X-1, lpObj->Y+1);
	case AT_SKILL_CALLMON4 : return gObjMonsterCall(lpObj->m_Index, 20, lpObj->X-1, lpObj->Y+1);
	case AT_SKILL_CALLMON5 : return gObjMonsterCall(lpObj->m_Index, 10, lpObj->X-1, lpObj->Y+1);
	case AT_SKILL_CALLMON6 : return gObjMonsterCall(lpObj->m_Index, 150, lpObj->X-1, lpObj->Y+1);
	case 36 :				 return gObjMonsterCall(lpObj->m_Index, 151, lpObj->X-1, lpObj->Y+1);
	case 48 :	// vida do cavaleiro
		KnightSkillAddLife(aIndex, lpMagic->m_Level);
		break;
	default :
		gObjAttack(lpObj, lpTargetObj, lpMagic, 1, 0, 0);
		break;
	}
	return TRUE;
}

//----------------------------------------------------------------------------
// 0.96.40 (0x00458100): MG skill 55. If the target does not resist, it loses defense for 10 seconds
// (m_SkillMagumReduceDefense, bit 0x40 of m_ViewSkillState). The binary has a debug LogAdd here
// (text at 0x0050CFF4) that was not ported.
//----------------------------------------------------------------------------
void CObjUseSkill::MaGumSkillDefenseDown(int aIndex, int aTargetIndex, int skill_level)
{
	LPOBJECTSTRUCT lpObj       = &gObj[aIndex];
	LPOBJECTSTRUCT lpTargetObj = &gObj[aTargetIndex];

	if( lpObj->Type != OBJTYPE_CHARACTER )
		if( lpObj->m_RecallMon == -1 ) return;

	if( lpObj->Class != CLASS_MAGUMSA ) return;

	if( retCalcSkillResistance(lpTargetObj, TRUE) )
	{
		lpTargetObj->m_SkillMagumReduceDefense		= 10;
		lpTargetObj->m_SkillMagumReduceDefenseTime	= 10;
		lpTargetObj->m_ViewSkillState |= 0x40;
		GCMagicAttackNumberSend(lpObj, 55, lpTargetObj->m_Index, TRUE);
	}
}

//----------------------------------------------------------------------------
// 0.96.40 (0x00458210): DK and MG skill 48. Max life +(12 + vitality/100 + energy/60)%,
// plus 1% per nearby party member (up to 4%). Without a party it applies to the caster, for
// 60 + energy/10 seconds; in a party it applies to members within 10 tiles on the same map, for
// 60 seconds.
//----------------------------------------------------------------------------
void CObjUseSkill::KnightSkillAddLife(int aIndex, int skill_level)
{
	LPOBJECTSTRUCT lpObj = &gObj[aIndex];

	if( lpObj->Type != OBJTYPE_CHARACTER )
		if( lpObj->m_RecallMon == -1 ) return;

	if( lpObj->Class != CLASS_KNIGHT && lpObj->Class != CLASS_MAGUMSA ) return;

	int number;
	int partynum = lpObj->PartyNumber;
	int viewplayer = 0;
	int viewpercent = 0;
	int ApplyPartyIndex[MAX_PARTYUSER];
	LPOBJECTSTRUCT lpPartyObj;

	memset(ApplyPartyIndex, -1, sizeof(ApplyPartyIndex));

	if( partynum != -1 )
	{
		for( int n=0; n<MAX_PARTYUSER; n++)
		{
			number = gParty.m_PartyS[partynum].Number[n];
			if( number >= 0 )
			{
				lpPartyObj = &gObj[number];
				if( lpObj->MapNumber == lpPartyObj->MapNumber )
				{
					if( gObjCalDistance(lpObj, lpPartyObj) < 10 )
					{
						ApplyPartyIndex[n] = lpPartyObj->m_Index;
						viewplayer++;
					}
				}
			}
		}
	}

	if( viewplayer > 1 )
	{
		if( viewplayer == 2 )		viewpercent = 1;
		else if( viewplayer == 3 )	viewpercent = 2;
		else if( viewplayer == 4 )	viewpercent = 3;
		else						viewpercent = 4;
	}

	int iaddLifepower = 12+lpObj->Vitality/100+lpObj->Energy/60+viewpercent;
	int iLifeTime     = 60+lpObj->Energy/10;
	int iaddlife;

	if( partynum == -1 )
	{
		iaddlife = (int)((float)iaddLifepower*lpObj->MaxLife/100.0f);

		lpObj->AddLife -= (short)lpObj->m_SkillAddLife;
		lpObj->AddLife += (short)iaddlife;
		GCReFillSend(lpObj->m_Index, (WORD)(lpObj->MaxLife+lpObj->AddLife), 0xFE, 0);

		lpObj->m_SkillAddLife     = iaddlife;
		lpObj->m_SkillAddLifeTime = iLifeTime;
		lpObj->m_ViewSkillState  |= 0x10;
		GCMagicAttackNumberSend(lpObj, 48, lpObj->m_Index, TRUE);
	}
	else
	{
		for( int n=0; n<MAX_PARTYUSER; n++)
		{
			if( ApplyPartyIndex[n] != -1 )
			{
				lpPartyObj = &gObj[ApplyPartyIndex[n]];

				iaddlife = (int)((float)iaddLifepower*lpPartyObj->MaxLife/100.0f);

				lpPartyObj->AddLife -= (short)lpPartyObj->m_SkillAddLife;
				lpPartyObj->AddLife += (short)iaddlife;
				GCReFillSend(lpPartyObj->m_Index, (WORD)(lpPartyObj->MaxLife+lpPartyObj->AddLife), 0xFE, 0);

				lpPartyObj->m_SkillAddLife     = iaddlife;
				lpPartyObj->m_SkillAddLifeTime = 60;
				lpPartyObj->m_ViewSkillState  |= 0x10;
				GCMagicAttackNumberSend(lpObj, 48, lpPartyObj->m_Index, TRUE);
			}
		}
	}
}

//----------------------------------------------------------------------------
// 0.96.40 (0x004586E0): skill 16 of DW and MG, on oneself or on someone in the same party. Absorbs
// (10 + agility/50 + energy/200)% of the damage, for 60 + energy/40 seconds. The binary does not set
// any bit of m_ViewSkillState here (rewrites the same value).
//----------------------------------------------------------------------------
void CObjUseSkill::WizardMagicDefense(int aIndex, int aTargetIndex, int skill_level)
{
	LPOBJECTSTRUCT lpObj       = &gObj[aIndex];
	LPOBJECTSTRUCT lpTargetObj = &gObj[aTargetIndex];

	if( lpObj->Type != OBJTYPE_CHARACTER )
		if( lpObj->m_RecallMon == -1 ) return;

	if( lpObj->Class != CLASS_WIZARD && lpObj->Class != CLASS_MAGUMSA ) return;

	if( lpObj->PartyNumber != lpTargetObj->PartyNumber ) return;

	lpTargetObj->m_WizardSkillDefense     = 10+lpObj->Dexterity/50+lpObj->Energy/200;
	lpTargetObj->m_WizardSkillDefenseTime = 60+lpObj->Energy/40;
	GCMagicAttackNumberSend(lpObj, 16, lpTargetObj->m_Index, TRUE);
}

//----------------------------------------------------------------------------
// 0.96.40 (0x00458840): elf defense, (level+1)*2 + energy/8 for 60 seconds; -10% on DW and
// +10% on DK.
//----------------------------------------------------------------------------
void CObjUseSkill::SkillDefense(int aIndex, int aTargetIndex, int skill_level)
{
	LPOBJECTSTRUCT lpObj       = &gObj[aIndex];
	LPOBJECTSTRUCT lpTargetObj = &gObj[aTargetIndex];
	float skill_defense;

	if( lpTargetObj->Type != OBJTYPE_CHARACTER )
		if( lpTargetObj->m_RecallMon == -1 ) return;

	if( lpObj->Class != CLASS_ELF ) return;
	if( skill_level < 0 || skill_level > 7 ) skill_level = 0;

	skill_defense = (float)(skill_level+1)*2+(lpObj->Energy/8);

	if( lpTargetObj->Class == CLASS_WIZARD )
	{
		skill_defense -= (skill_defense/10);
	}
	else if( lpTargetObj->Class == CLASS_KNIGHT )
	{
		skill_defense += (skill_defense/10);
	}

	lpTargetObj->m_SkillDefense     = (int)skill_defense;
	lpTargetObj->m_SkillDefenseTime = 60;
	lpTargetObj->m_ViewSkillState  |= 0x08;
	GCMagicAttackNumberSend(lpObj, AT_SKILL_DEFENSE, lpTargetObj->m_Index, TRUE);
}

//----------------------------------------------------------------------------
// 0.96.40 (0x004589D0): elf attack, (level+1)*3 + energy/7 for 60 seconds; -10% on DW and
// +10% on DK.
//----------------------------------------------------------------------------
void CObjUseSkill::SkillAttack(int aIndex, int aTargetIndex, int skill_level)
{
	LPOBJECTSTRUCT lpObj       = &gObj[aIndex];
	LPOBJECTSTRUCT lpTargetObj = &gObj[aTargetIndex];
	float skill_attack;

	if( lpTargetObj->Type != OBJTYPE_CHARACTER )
		if( lpTargetObj->m_RecallMon == -1 ) return;

	if( lpObj->Class != CLASS_ELF ) return;
	if( skill_level < 0 || skill_level > 7 ) skill_level = 0;

	skill_attack = (skill_level+1)*3+((float)lpObj->Energy/7);

	if( lpTargetObj->Class == CLASS_WIZARD )
	{
		skill_attack -= (skill_attack/10);
	}
	else if( lpTargetObj->Class == CLASS_KNIGHT )
	{
		skill_attack += (skill_attack/10);
	}

	lpTargetObj->m_SkillAttack     = (int)skill_attack;
	lpTargetObj->m_SkillAttackTime = 60;
	lpTargetObj->m_ViewSkillState |= 0x04;
	GCMagicAttackNumberSend(lpObj, AT_SKILL_ATTACK, lpTargetObj->m_Index, TRUE);
}

//----------------------------------------------------------------------------
// 0.96.40 (0x00458E40): elf heal, (level+1)*5 + energy/5, up to max life.
//----------------------------------------------------------------------------
void CObjUseSkill::SkillHealing(int aIndex, int aTargetIndex, int skill_level)
{
	LPOBJECTSTRUCT lpObj       = &gObj[aIndex];
	LPOBJECTSTRUCT lpTargetObj = &gObj[aTargetIndex];

	if( lpTargetObj->Type != OBJTYPE_CHARACTER )
		if( lpTargetObj->m_RecallMon == -1 ) return;

	if( lpObj->Class != CLASS_ELF ) return;
	if( skill_level < 0 || skill_level > 7 ) skill_level = 0;

	lpTargetObj->Life += (skill_level+1)*5+(lpObj->Energy/5);

	if( lpTargetObj->Life > (lpTargetObj->MaxLife+lpTargetObj->AddLife) )
	{
		lpTargetObj->Life = (lpTargetObj->MaxLife+lpTargetObj->AddLife);
	}
	if( lpTargetObj->Type == OBJTYPE_CHARACTER )
	{
		GCReFillSend(lpTargetObj->m_Index, (WORD)lpTargetObj->Life, 0xFF, 0);
		GCMagicAttackNumberSend(lpObj, AT_SKILL_HEALING, lpTargetObj->m_Index, TRUE);
	}
	else if( lpTargetObj->m_RecallMon >= 0 )
	{
		GCRecallMonLife(lpTargetObj->m_RecallMon, (int)lpTargetObj->MaxLife, (int)lpTargetObj->Life);
	}
}
