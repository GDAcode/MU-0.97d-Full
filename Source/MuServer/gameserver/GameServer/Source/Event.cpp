#include "StdAfx.h"
#include "..\\Include\\Public.h"
#include "..\\Include\\ProDef.h"
#include "..\\Include\\SproDef.h"
#include "..\\Common\\Winutil.h"
#include "User.h"
#include "ItemBag.h"
#include "Protocol.h"
#include "Gamemain.h"
#include "DSProtocol.h"
#include "gObjMonster.h"


extern CItemBag	*   LuckboxItemBag;	// 행운의상자 아이템 가방(?)
extern CItemBag	*   Mon55;	// 로랜시아 보스 아이템 가방(?)
extern CItemBag	*   Mon53;	// 데비아스 보스  아이템 가방(?)
extern CItemBag	*   StarOfXMasItemBag;
extern CItemBag	*   FireCrackerItemBag;
extern CItemBag	*   HeartOfLoveItemBag;
extern CItemBag	*   GoldMedalItemBag;
extern CItemBag	*   SilverMedalItemBag;
extern CItemBag	*   GoldGoblenItemBag;
extern CItemBag	*   TitanItemBag;
extern CItemBag	*   GoldDerconItemBag;
extern CItemBag	*   DevilLizardKingItemBag;
extern CItemBag	*   KanturItemBag;

extern BYTE NewOptionRand(int level);	// 0x00409100 (gObjMonster.cpp)

// 행운의 상자는 살수만 있고 땅에서 주울수는 없다.
// 행운의 상자 오픈 이벤트 생성
void LuckyBoxOpenEven(LPOBJECTSTRUCT lpObj)
{	
	float dur;
	int type, level, x, y;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;
	int DropItemNum;

	// 0.96.40 (0x00438720): with no bag loaded nothing drops
	if( LuckboxItemBag == NULL ) return;

	if( LuckboxItemBag->GetBagCount() > 0 )
	{
		// 2/10 의 확률로 이벤트용 아이템 증정
		if( (rand()%10) < 2 )
		{
			DropItemNum = (rand()%LuckboxItemBag->GetBagCount());
			dur  = 0;	// 0.96.40: durability 0, ItemSerialCreateRecv sets the item's own
			x    = lpObj->X;
			y    = lpObj->Y;
			

			level= LuckboxItemBag->GetLevel(DropItemNum)+(rand()%2);
			
			type = ItemGetNumberMake(LuckboxItemBag->GetType(DropItemNum), LuckboxItemBag->GetIndex(DropItemNum));
			
			Option1 = rand()%2;
			Option2 = rand()%2;
			if( (rand()%5) < 1 )
			{
				Option3 = 3;
			}
			else Option3 = 1+(rand()%2);

			// 혼석, 축석, 영석은 레벨이 없게
			if( (type == MAKE_ITEMNUM(12,15))||
				(type == MAKE_ITEMNUM(14,13)) ||
				(type == MAKE_ITEMNUM(14,14)) )
			{	
				Option1 = 0; 
				Option2 = 0;
				Option3 = 0;
				level   = 0;
			}
			// 0.96.40: 13/0, 13/1, 13/2, 13/8, 13/9, 13/12 and 13/13 drop without level
			if( (type == MAKE_ITEMNUM(13,0)) ||
				(type == MAKE_ITEMNUM(13,1)) ||
				(type == MAKE_ITEMNUM(13,2)) ||
				(type == MAKE_ITEMNUM(13,8)) ||
				(type == MAKE_ITEMNUM(13,9)) ||
				(type == MAKE_ITEMNUM(13,12)) ||
				(type == MAKE_ITEMNUM(13,13)) )
			{
				level   = 0;
			}
			ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, lpObj->m_Index, 0);	// 0.96.40: reserved for whoever opened it
			LogAdd("Event ItemDrop : Item:%d Level:%d op1:%d op2:%d op3:%d", type, level, Option1, Option2, Option3 );
			return;
		}
	}
	
	for( int n=0; n<3+(rand()%4); n++)
	{
		x    = lpObj->X-2;
		y    = lpObj->Y-2;
		x   += rand()%3;
		y   += rand()%3;
		MapC[lpObj->MapNumber].MoneyItemDrop(1000, x ,y);
	}
}
// 데비아스 출현 보스 급 몬스터 가방(?)
BOOL AttackEvent53BagOpen(LPOBJECTSTRUCT lpObj)
{	
	float dur;
	int type, level, x, y;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;
	int DropItemNum;


	if( Mon53->GetBagCount() > 0 )
	{
		// 2/10 의 확률로 이벤트용 아이템 증정
		//if( (rand()%10) < 2 )
		{
			DropItemNum = (rand()%Mon53->GetBagCount());
			dur  = 255;
			x    = lpObj->X;
			y    = lpObj->Y;

			level= Mon53->GetLevel(DropItemNum);
			type = ItemGetNumberMake(Mon53->GetType(DropItemNum), Mon53->GetIndex(DropItemNum));
			
			if((rand()%100) < 6 ) Option1 = 1;
			if((rand()%100) < 4 ) Option2 = 1;

			int optionrand, optionc;

			optionc = (rand()%3);
			optionrand = (rand()%100);
			
			switch( optionc )
			{
			case 0 :
				if( optionrand < 4 ) Option3 = 3;	// 옵션
				break;
			case 1 :
				if( optionrand < 8 ) Option3 = 2;	// 옵션
				break;
			case 2 :
				if( optionrand < 12 ) Option3 = 1;	// 옵션
				break;
			}
			// 혼석, 축석, 영석은 레벨이 없게
			if( (type == MAKE_ITEMNUM(12,15))||
				(type == MAKE_ITEMNUM(14,13)) ||
				(type == MAKE_ITEMNUM(14,14)) )
			{	
				Option1 = 0; 
				Option2 = 0;
				Option3 = 0;
				level   = 0;
			}
			
			int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
			ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser);
			LogAdd("Event ItemDrop(53) : Item:%d Level:%d op1:%d op2:%d op3:%d", type, level, Option1, Option2, Option3 );
			return TRUE;
		}
	}
	LogAdd("가방에서 주기 실패 %d", Mon53->GetBagCount());
	return FALSE;
}


BOOL AttackEvent55BagOpen(LPOBJECTSTRUCT lpObj)
{	
	float dur;
	int type, level, x, y;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;
	int DropItemNum;


	// 0.96.40 (0x00438DC0): with the bag not loaded or empty it returns FALSE, without log
	if( Mon55 == NULL ) return FALSE;

	if( Mon55->GetBagCount() > 0 )
	{
		// 2/10 의 확률로 이벤트용 아이템 증정
		//if( (rand()%10) < 2 )
		{
			DropItemNum = (rand()%Mon55->GetBagCount());
			dur  = 0;	// 0.96.40: durability 0, ItemSerialCreateRecv sets the item's own
			x    = lpObj->X;
			y    = lpObj->Y;

			level= Mon55->GetLevel(DropItemNum)+(rand()%2);
			type = ItemGetNumberMake(Mon55->GetType(DropItemNum), Mon55->GetIndex(DropItemNum));
			
			if((rand()%100) < 6 ) Option1 = 1;
			if((rand()%100) < 4 ) Option2 = 1;

			int optionrand, optionc;

			optionc = (rand()%3);
			optionrand = (rand()%100);
			
			switch( optionc )
			{
			case 0 :
				if( optionrand < 4 ) Option3 = 3;	// 옵션
				break;
			case 1 :
				if( optionrand < 8 ) Option3 = 2;	// 옵션
				break;
			case 2 :
				if( optionrand < 12 ) Option3 = 1;	// 옵션
				break;
			}


			// 혼석, 축석, 영석은 레벨이 없게
			if( (type == MAKE_ITEMNUM(12,15))||
				(type == MAKE_ITEMNUM(14,13)) ||
				(type == MAKE_ITEMNUM(14,14)) )
			{	
				Option1 = 0; 
				Option2 = 0;
				Option3 = 0;
				level   = 0;
			}
			// 0.96.40: 13/0, 13/1, 13/2, 13/8, 13/9, 13/12 and 13/13 drop without level
			if( (type == MAKE_ITEMNUM(13,0)) ||
				(type == MAKE_ITEMNUM(13,1)) ||
				(type == MAKE_ITEMNUM(13,2)) ||
				(type == MAKE_ITEMNUM(13,8)) ||
				(type == MAKE_ITEMNUM(13,9)) ||
				(type == MAKE_ITEMNUM(13,12)) ||
				(type == MAKE_ITEMNUM(13,13)) )
			{
				level   = 0;
			}
			int MaxHitUser = gObjMonsterTopHitDamageUser(lpObj);
			ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, MaxHitUser, 0);
			LogAdd("Event ItemDrop(55) : Item:%d Level:%d op1:%d op2:%d op3:%d", type, level, Option1, Option2, Option3 );
			return TRUE;
		}
	}
	return FALSE;
}

// 0.96.40: event boxes opened by dropping 14/11 of level 1 to 12 (CGItemDropRequest,
// 0x004191B0). Xmas, Fire Cracker, Heart of Love and medals (T52) draw an item from the event's
// bag or drop zen; the chance comes from commonserver.cfg. Eledorado (T50) too. EventChip (T51)
// is still empty: the box is consumed and nothing drops.
// Xmas (14/11 level 1): eventitembag4.txt; chance in 10; 1,225 zen; bag level + 0 to 4
void StarOfXMasOpenEven(LPOBJECTSTRUCT lpObj)	// 0x00438400
{
	float dur = 0;
	int type, level, x, y;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;
	int DropItemNum;

	if( StarOfXMasItemBag == NULL ) return;

	if( StarOfXMasItemBag->GetBagCount() < 1 || (rand()%10) >= g_XMasEvent_ItemDropRateForStarOfXMas )
	{
		x = lpObj->X;
		y = lpObj->Y;
		MapC[lpObj->MapNumber].MoneyItemDrop(1225, x, y);
		return;
	}

	DropItemNum = (rand()%StarOfXMasItemBag->GetBagCount());
	x = lpObj->X;
	y = lpObj->Y;

	level = StarOfXMasItemBag->GetLevel(DropItemNum)+(rand()%5);
	type = ItemGetNumberMake(StarOfXMasItemBag->GetType(DropItemNum), StarOfXMasItemBag->GetIndex(DropItemNum));

	Option1 = rand()%2;
	Option2 = rand()%2;
	if( (rand()%5) < 1 )	Option3 = 3;
	else					Option3 = rand()%3;

	// 혼석, 축석, 영석은 레벨이 없게
	if( (type == MAKE_ITEMNUM(12,15)) ||
		(type == MAKE_ITEMNUM(14,13)) ||
		(type == MAKE_ITEMNUM(14,14)) )
	{	
		Option1 = 0; 
		Option2 = 0;
		Option3 = 0;
		level   = 0;
	}

	// 13/0, 13/1, 13/2, 13/8, 13/9, 13/12 and 13/13 drop without level
	if( (type == MAKE_ITEMNUM(13,0)) ||
		(type == MAKE_ITEMNUM(13,1)) ||
		(type == MAKE_ITEMNUM(13,2)) ||
		(type == MAKE_ITEMNUM(13,8)) ||
		(type == MAKE_ITEMNUM(13,9)) ||
		(type == MAKE_ITEMNUM(13,12)) ||
		(type == MAKE_ITEMNUM(13,13)) )
	{
		level   = 0;
	}

	// durability 0 (ItemSerialCreateRecv sets the item's); the item is reserved for whoever opened it
	ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, lpObj->m_Index, 0);
	LogAdd("XMas Event ItemDrop : Item:%d Level:%d op1:%d op2:%d op3:%d", type, level, Option1, Option2, Option3 );
}

// Fire Cracker (level 2): eventitembag5.txt; chance 1 in 10; 2,003 zen; effect F3 40 type 0
void FireCrackerOpenEven(LPOBJECTSTRUCT lpObj)	// 0x00437FB0
{
	float dur = 0;
	int type, level, x, y;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;
	int DropItemNum;

	// with OnlyFireCrackerEffectUse only the fireworks effect comes out
	if( gOnlyFireCrackerEffectUse )
	{
		PMSG_SERVERCMD	ServerCmd;

		PHeadSubSetB((LPBYTE)&ServerCmd, 0xF3, 0x40, sizeof( ServerCmd ));
		ServerCmd.CmdType = 0;
		ServerCmd.X = (BYTE)lpObj->X;
		ServerCmd.Y = (BYTE)lpObj->Y;
		MsgSendV2(lpObj, (LPBYTE)&ServerCmd, sizeof( ServerCmd ));
		DataSend(lpObj->m_Index, (LPBYTE)&ServerCmd, sizeof( ServerCmd ));
		return;
	}

	if( FireCrackerItemBag == NULL ) return;

	if( FireCrackerItemBag->GetBagCount() < 1 || (rand()%10) >= g_ItemDropRateForgFireCracker )
	{
		x = lpObj->X;
		y = lpObj->Y;
		MapC[lpObj->MapNumber].MoneyItemDrop(2003, x, y);
		return;
	}

	DropItemNum = (rand()%FireCrackerItemBag->GetBagCount());
	x = lpObj->X;
	y = lpObj->Y;

	if( gLanguage == 0 )	level = FireCrackerItemBag->GetLevel(DropItemNum)+(rand()%2);
	else					level = FireCrackerItemBag->GetLevel(DropItemNum)+(rand()%5);
	type = ItemGetNumberMake(FireCrackerItemBag->GetType(DropItemNum), FireCrackerItemBag->GetIndex(DropItemNum));

	Option1 = rand()%2;
	Option2 = rand()%2;
	if( Option2 == 0 || Option1 == 0 )
	{
		if( (rand()%5) < 1 )	Option3 = 3;
		else					Option3 = rand()%3;
	}

	// 혼석, 축석, 영석은 레벨이 없게
	if( (type == MAKE_ITEMNUM(12,15)) ||
		(type == MAKE_ITEMNUM(14,13)) ||
		(type == MAKE_ITEMNUM(14,14)) )
	{	
		Option1 = 0; 
		Option2 = 0;
		Option3 = 0;
		level   = 0;
	}

	// 13/0, 13/1, 13/2, 13/8, 13/9, 13/12 and 13/13 drop without level
	if( (type == MAKE_ITEMNUM(13,0)) ||
		(type == MAKE_ITEMNUM(13,1)) ||
		(type == MAKE_ITEMNUM(13,2)) ||
		(type == MAKE_ITEMNUM(13,8)) ||
		(type == MAKE_ITEMNUM(13,9)) ||
		(type == MAKE_ITEMNUM(13,12)) ||
		(type == MAKE_ITEMNUM(13,13)) )
	{
		level   = 0;
	}

	// durability 0 (ItemSerialCreateRecv sets the item's); the item is reserved for whoever opened it
	ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, lpObj->m_Index, 0);

	PMSG_SERVERCMD	ServerCmd;

	PHeadSubSetB((LPBYTE)&ServerCmd, 0xF3, 0x40, sizeof( ServerCmd ));
	ServerCmd.CmdType = 0;
	ServerCmd.X = (BYTE)x;
	ServerCmd.Y = (BYTE)y;
	MsgSendV2(lpObj, (LPBYTE)&ServerCmd, sizeof( ServerCmd ));
	DataSend(lpObj->m_Index, (LPBYTE)&ServerCmd, sizeof( ServerCmd ));
	LogAdd("FireCracker Event ItemDrop : Item:%d Level:%d op1:%d op2:%d op3:%d", type, level, Option1, Option2, Option3 );
}

// Heart of Love (level 3): chance 1 in 20; 1,004 zen; the binary's log says "FireCracker"
void HeartOfLoveOpenEven(LPOBJECTSTRUCT lpObj)	// 0x00437BE0
{
	float dur = 0;
	int type, level, x, y;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;
	int DropItemNum;

	if( HeartOfLoveItemBag == NULL ) return;

	if( HeartOfLoveItemBag->GetBagCount() < 1 || (rand()%20) >= g_ItemDropRateForgHeartOfLove )
	{
		x = lpObj->X;
		y = lpObj->Y;
		MapC[lpObj->MapNumber].MoneyItemDrop(1004, x, y);
		return;
	}

	DropItemNum = (rand()%HeartOfLoveItemBag->GetBagCount());
	x = lpObj->X;
	y = lpObj->Y;

	if( gLanguage == 0 )	level = HeartOfLoveItemBag->GetLevel(DropItemNum)+(rand()%2);
	else					level = HeartOfLoveItemBag->GetLevel(DropItemNum)+(rand()%5);
	type = ItemGetNumberMake(HeartOfLoveItemBag->GetType(DropItemNum), HeartOfLoveItemBag->GetIndex(DropItemNum));

	Option1 = rand()%2;
	Option2 = rand()%2;
	if( Option2 == 0 || Option1 == 0 )
	{
		if( (rand()%5) < 1 )	Option3 = 3;
		else					Option3 = rand()%3;
	}

	// 혼석, 축석, 영석은 레벨이 없게
	if( (type == MAKE_ITEMNUM(12,15)) ||
		(type == MAKE_ITEMNUM(14,13)) ||
		(type == MAKE_ITEMNUM(14,14)) )
	{	
		Option1 = 0; 
		Option2 = 0;
		Option3 = 0;
		level   = 0;
	}

	// 13/0, 13/1, 13/2, 13/8, 13/9, 13/12 and 13/13 drop without level
	if( (type == MAKE_ITEMNUM(13,0)) ||
		(type == MAKE_ITEMNUM(13,1)) ||
		(type == MAKE_ITEMNUM(13,2)) ||
		(type == MAKE_ITEMNUM(13,8)) ||
		(type == MAKE_ITEMNUM(13,9)) ||
		(type == MAKE_ITEMNUM(13,12)) ||
		(type == MAKE_ITEMNUM(13,13)) )
	{
		level   = 0;
	}

	// durability 0 (ItemSerialCreateRecv sets the item's); the item is reserved for whoever opened it
	ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, lpObj->m_Index, 0);

	PMSG_SERVERCMD	ServerCmd;

	PHeadSubSetB((LPBYTE)&ServerCmd, 0xF3, 0x40, sizeof( ServerCmd ));
	ServerCmd.CmdType = 0;
	ServerCmd.X = (BYTE)x;
	ServerCmd.Y = (BYTE)y;
	MsgSendV2(lpObj, (LPBYTE)&ServerCmd, sizeof( ServerCmd ));
	DataSend(lpObj->m_Index, (LPBYTE)&ServerCmd, sizeof( ServerCmd ));
	LogAdd("FireCracker Event ItemDrop : Item:%d Level:%d op1:%d op2:%d op3:%d", type, level, Option1, Option2, Option3 );
}

// Silver medal (level 5): eventitembag7.txt; chance in 20; 5,100 zen; effect F3 40 type 2
void SilverMedalOpenEven(LPOBJECTSTRUCT lpObj)	// 0x00437840
{
	float dur = 0;
	int type, level, x, y;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;
	int DropItemNum;

	if( SilverMedalItemBag == NULL ) return;

	if( SilverMedalItemBag->GetBagCount() < 1 || (rand()%20) >= g_ItemDropRateForSilverMedal )
	{
		x = lpObj->X;
		y = lpObj->Y;
		MapC[lpObj->MapNumber].MoneyItemDrop(5100, x, y);
		return;
	}

	DropItemNum = (rand()%SilverMedalItemBag->GetBagCount());
	x = lpObj->X;
	y = lpObj->Y;

	level = SilverMedalItemBag->GetLevel(DropItemNum)+(rand()%4);
	type = ItemGetNumberMake(SilverMedalItemBag->GetType(DropItemNum), SilverMedalItemBag->GetIndex(DropItemNum));

	Option1 = rand()%2;
	Option2 = rand()%2;
	if( Option2 == 0 || Option1 == 0 )
	{
		if( (rand()%5) < 1 )	Option3 = 3;
		else					Option3 = rand()%3;
	}

	// 혼석, 축석, 영석은 레벨이 없게
	if( (type == MAKE_ITEMNUM(12,15)) ||
		(type == MAKE_ITEMNUM(14,13)) ||
		(type == MAKE_ITEMNUM(14,14)) )
	{	
		Option1 = 0; 
		Option2 = 0;
		Option3 = 0;
		level   = 0;
	}

	// 13/0, 13/1, 13/2, 13/8, 13/9, 13/12 and 13/13 drop without level
	if( (type == MAKE_ITEMNUM(13,0)) ||
		(type == MAKE_ITEMNUM(13,1)) ||
		(type == MAKE_ITEMNUM(13,2)) ||
		(type == MAKE_ITEMNUM(13,8)) ||
		(type == MAKE_ITEMNUM(13,9)) ||
		(type == MAKE_ITEMNUM(13,12)) ||
		(type == MAKE_ITEMNUM(13,13)) )
	{
		level   = 0;
	}

	// durability 0 (ItemSerialCreateRecv sets the item's); the item is reserved for whoever opened it
	ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, lpObj->m_Index, 0);

	PMSG_SERVERCMD	ServerCmd;

	PHeadSubSetB((LPBYTE)&ServerCmd, 0xF3, 0x40, sizeof( ServerCmd ));
	ServerCmd.CmdType = 2;
	ServerCmd.X = (BYTE)x;
	ServerCmd.Y = (BYTE)y;
	MsgSendV2(lpObj, (LPBYTE)&ServerCmd, sizeof( ServerCmd ));
	DataSend(lpObj->m_Index, (LPBYTE)&ServerCmd, sizeof( ServerCmd ));
	LogAdd("Medal Event SilverMedal ItemDrop : Item:%d Level:%d op1:%d op2:%d op3:%d", type, level, Option1, Option2, Option3 );
}

// Gold medal (level 6): eventitembag6.txt; chance 1 in 20; 5,100 zen; effect F3 40 type 2
void GoldMedalOpenEven(LPOBJECTSTRUCT lpObj)	// 0x004374A0
{
	float dur = 0;
	int type, level, x, y;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;
	int DropItemNum;

	if( GoldMedalItemBag == NULL ) return;

	if( GoldMedalItemBag->GetBagCount() < 1 || (rand()%20) >= g_ItemDropRateForGoldMedal )
	{
		x = lpObj->X;
		y = lpObj->Y;
		MapC[lpObj->MapNumber].MoneyItemDrop(5100, x, y);
		return;
	}

	DropItemNum = (rand()%GoldMedalItemBag->GetBagCount());
	x = lpObj->X;
	y = lpObj->Y;

	level = GoldMedalItemBag->GetLevel(DropItemNum)+(rand()%3);
	type = ItemGetNumberMake(GoldMedalItemBag->GetType(DropItemNum), GoldMedalItemBag->GetIndex(DropItemNum));

	Option1 = rand()%2;
	Option2 = rand()%2;
	if( Option2 == 0 || Option1 == 0 )
	{
		if( (rand()%5) < 1 )	Option3 = 3;
		else					Option3 = rand()%3;
	}

	// 혼석, 축석, 영석은 레벨이 없게
	if( (type == MAKE_ITEMNUM(12,15)) ||
		(type == MAKE_ITEMNUM(14,13)) ||
		(type == MAKE_ITEMNUM(14,14)) )
	{	
		Option1 = 0; 
		Option2 = 0;
		Option3 = 0;
		level   = 0;
	}

	// 13/0, 13/1, 13/2, 13/8, 13/9, 13/12 and 13/13 drop without level
	if( (type == MAKE_ITEMNUM(13,0)) ||
		(type == MAKE_ITEMNUM(13,1)) ||
		(type == MAKE_ITEMNUM(13,2)) ||
		(type == MAKE_ITEMNUM(13,8)) ||
		(type == MAKE_ITEMNUM(13,9)) ||
		(type == MAKE_ITEMNUM(13,12)) ||
		(type == MAKE_ITEMNUM(13,13)) )
	{
		level   = 0;
	}

	// durability 0 (ItemSerialCreateRecv sets the item's); the item is reserved for whoever opened it
	ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, lpObj->m_Index, 0);

	PMSG_SERVERCMD	ServerCmd;

	PHeadSubSetB((LPBYTE)&ServerCmd, 0xF3, 0x40, sizeof( ServerCmd ));
	ServerCmd.CmdType = 2;
	ServerCmd.X = (BYTE)x;
	ServerCmd.Y = (BYTE)y;
	MsgSendV2(lpObj, (LPBYTE)&ServerCmd, sizeof( ServerCmd ));
	DataSend(lpObj->m_Index, (LPBYTE)&ServerCmd, sizeof( ServerCmd ));
	LogAdd("Medal Event GoldMedal ItemDrop : Item:%d Level:%d op1:%d op2:%d op3:%d", type, level, Option1, Option2, Option3 );
}

// Gold box (14/11 level 7) of the EventChip: first the Rena chance (14/21 level 0) in 100; if
// it does not drop, the lucky-chest bag with chance in 20; otherwise 1,000 zen.
void EventChipOpenEven(LPOBJECTSTRUCT lpObj)	// 0x00437030
{
	float dur;
	int type, level, x, y;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;
	int ExOption = 0;
	int DropItemNum;

	if( (rand()%100) < g_EventChipDropRateForBoxOfGold )
	{
		dur   = 255;
		x     = lpObj->X;
		y     = lpObj->Y;
		level = 0;
		type  = ItemGetNumberMake(14, 21);	// Rena
		ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, lpObj->m_Index, 0);
		LogAdd("EventChip Event ItemDrop Rena");
		return;
	}

	if( LuckboxItemBag == NULL ) return;

	if( LuckboxItemBag->GetBagCount() > 0 && (rand()%20) < g_ItemDropRateForBoxOfGold )
	{
		DropItemNum = (rand()%LuckboxItemBag->GetBagCount());
		dur = 0;	// ItemSerialCreateRecv puts the item's one
		x   = lpObj->X;
		y   = lpObj->Y;

		level = LuckboxItemBag->GetLevel(DropItemNum)+(rand()%2);
		type  = ItemGetNumberMake(LuckboxItemBag->GetType(DropItemNum), LuckboxItemBag->GetIndex(DropItemNum));

		Option1 = rand()%2;
		Option2 = rand()%2;
		if( Option2 == 0 || Option1 == 0 )
		{
			if( (rand()%5) < 1 )	Option3 = 3;
			else					Option3 = rand()%3;
		}

		// 혼석, 축석, 영석은 레벨이 없게
		if( (type == MAKE_ITEMNUM(12,15)) ||
			(type == MAKE_ITEMNUM(14,13)) ||
			(type == MAKE_ITEMNUM(14,14)) )
		{
			Option1  = 0;
			Option2  = 0;
			Option3  = 0;
			level    = 0;
			ExOption = 0;
		}

		// 13/0, 13/1, 13/2, 13/8, 13/9, 13/12 and 13/13 drop without level
		if( (type == MAKE_ITEMNUM(13,0)) ||
			(type == MAKE_ITEMNUM(13,1)) ||
			(type == MAKE_ITEMNUM(13,2)) ||
			(type == MAKE_ITEMNUM(13,8)) ||
			(type == MAKE_ITEMNUM(13,9)) ||
			(type == MAKE_ITEMNUM(13,12)) ||
			(type == MAKE_ITEMNUM(13,13)) )
		{
			level = 0;
		}

		// the item stays reserved for whoever opened it
		ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, level, (BYTE)dur, Option1, Option2, Option3, lpObj->m_Index, ExOption);

		PMSG_SERVERCMD	ServerCmd;

		PHeadSubSetB((LPBYTE)&ServerCmd, 0xF3, 0x40, sizeof( ServerCmd ));
		ServerCmd.CmdType = 2;
		ServerCmd.X = (BYTE)x;
		ServerCmd.Y = (BYTE)y;
		MsgSendV2(lpObj, (LPBYTE)&ServerCmd, sizeof( ServerCmd ));
		DataSend(lpObj->m_Index, (LPBYTE)&ServerCmd, sizeof( ServerCmd ));
		LogAdd("EventChip Event BoxOfGold ItemDrop : Item:%d Level:%d op1:%d op2:%d op3:%d", type, level, Option1, Option2, Option3 );
	}
	else
	{
		x = lpObj->X;
		y = lpObj->Y;
		MapC[lpObj->MapNumber].MoneyItemDrop(1000, x, y);
	}
}

// Eledorado (levels 8 to 12): bag eventitembag8 to 12; ItemDropRate decides item or zen (money) and
// ExItemDropRate decides excellent or normal, both out of 100; no fireworks.
void EledoradoBoxOpenEven(LPOBJECTSTRUCT lpObj, int boxtype, int addlevel, int money)	// 0x00436970
{
	float dur;
	int type, level, x, y;
	int Option1 = 0;
	int Option2 = 0;
	int Option3 = 0;
	int DropItemNum;
	int ExOption = 0;
	int ItemDropRate = 0;
	int ExItemDropRate = 0;
	CItemBag *EledoradoBox = NULL;

	switch( boxtype )
	{
	case 8 :
		EledoradoBox = GoldGoblenItemBag;
		ItemDropRate = gEledoradoGoldGoblenItemDropRate;
		ExItemDropRate = gEledoradoGoldGoblenExItemDropRate;
		break;
	case 9 :
		EledoradoBox = TitanItemBag;
		ItemDropRate = gEledoradoTitanItemDropRate;
		ExItemDropRate = gEledoradoTitanExItemDropRate;
		break;
	case 10 :
		EledoradoBox = GoldDerconItemBag;
		ItemDropRate = gEledoradoGoldDerconItemDropRate;
		ExItemDropRate = gEledoradoGoldDerconExItemDropRate;
		break;
	case 11 :
		EledoradoBox = DevilLizardKingItemBag;
		ItemDropRate = gEledoradoDevilLizardKingItemDropRate;
		ExItemDropRate = gEledoradoDevilLizardKingExItemDropRate;
		break;
	case 12 :
		EledoradoBox = KanturItemBag;
		ItemDropRate = gEledoradoDevilTantarosItemDropRate;
		ExItemDropRate = gEledoradoDevilTantarosExItemDropRate;
		break;
	}

	if( EledoradoBox == NULL ) return;

	if( EledoradoBox->GetBagCount() <= 0 || (rand()%100) >= ItemDropRate )
	{
		x = lpObj->X;
		y = lpObj->Y;
		MapC[lpObj->MapNumber].MoneyItemDrop(money, x, y);
		return;
	}

	int NormalItemCount = EledoradoBox->GetNormalItemCount();
	int ExItemCount = EledoradoBox->GetExItemCount();

	if( (rand()%100) < ExItemDropRate )
	{	// excellent: the items after the normal ones in the bag, without level, with skill
		DropItemNum = (rand()%ExItemCount)+NormalItemCount;
		dur = 0;
		x = lpObj->X;
		y = lpObj->Y;
		level = 0;
		type = ItemGetNumberMake(EledoradoBox->GetType(DropItemNum), EledoradoBox->GetIndex(DropItemNum));

		Option1 = 1;
		Option2 = rand()%2;
		if( Option2 == 0 || Option1 == 0 )
		{
			if( (rand()%5) < 1 )	Option3 = 3;
			else					Option3 = rand()%3;
		}
		ExOption = NewOptionRand(0);

		// 혼석, 축석, 영석은 레벨이 없게
		if( (type == MAKE_ITEMNUM(12,15)) ||
			(type == MAKE_ITEMNUM(14,13)) ||
			(type == MAKE_ITEMNUM(14,14)) )
		{
			Option1 = 0;
			Option2 = 0;
			Option3 = 0;
			level   = 0;
			ExOption = 0;
		}
	}
	else
	{	// normal. 0.96.40 (0x00436C10): divides by NormalItemCount without a guard, like the binary
		DropItemNum = rand()%NormalItemCount;
		dur = 0;
		x = lpObj->X;
		y = lpObj->Y;
		if( addlevel != 0 )	level = EledoradoBox->GetLevel(DropItemNum)+(rand()%addlevel);
		else				level = EledoradoBox->GetLevel(DropItemNum);
		type = ItemGetNumberMake(EledoradoBox->GetType(DropItemNum), EledoradoBox->GetIndex(DropItemNum));

		Option1 = rand()%2;
		Option2 = rand()%2;
		if( Option2 == 0 || Option1 == 0 )
		{
			if( (rand()%5) < 1 )	Option3 = 3;
			else					Option3 = rand()%3;
		}

		// 혼석, 축석, 영석, 생명의 보석은 레벨이 없게
		if( (type == MAKE_ITEMNUM(12,15)) ||
			(type == MAKE_ITEMNUM(14,13)) ||
			(type == MAKE_ITEMNUM(14,14)) ||
			(type == MAKE_ITEMNUM(14,16)) )
		{
			Option1 = 0;
			Option2 = 0;
			Option3 = 0;
			level   = 0;
			ExOption = 0;
		}
	}

	// 13/0, 13/1, 13/2, 13/8, 13/9, 13/12 and 13/13 come out without level (in both branches)
	if( (type == MAKE_ITEMNUM(13,0)) ||
		(type == MAKE_ITEMNUM(13,1)) ||
		(type == MAKE_ITEMNUM(13,2)) ||
		(type == MAKE_ITEMNUM(13,8)) ||
		(type == MAKE_ITEMNUM(13,9)) ||
		(type == MAKE_ITEMNUM(13,12)) ||
		(type == MAKE_ITEMNUM(13,13)) )
	{
		level   = 0;
	}

	// the item stays reserved for whoever opened it
	ItemSerialCreateSend(lpObj->m_Index, lpObj->MapNumber, (BYTE)x, (BYTE)y, type, (BYTE)level, (BYTE)dur, Option1, Option2, Option3, lpObj->m_Index, (BYTE)ExOption);
	LogAddTD("EleDoradoBox-%d Event ItemDrop : Item:%d Level:%d op1:%d op2:%d op3:%d ex:%d", boxtype, type, level, Option1, Option2, Option3, ExOption);
}
