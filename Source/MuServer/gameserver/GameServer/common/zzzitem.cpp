#include "stdafx.h"
#include <math.h>
#include "..\\Common\\LogProc.h"
#include "..\\Include\\Define.h"
#include "..\\Include\\ItemDef.h"
#include "..\\Include\\ReadScript.h"
#include "ZzzItem.h"

ITEM_ATTRIBUTE      ItemAttribute [MAX_ITEM];

//----------------------------------------------------------------------------
// 아이템 정보를 초기화 한다.
CItem::CItem()
{
	Clear();
}

void CItem::Clear()
{
	m_Type			= -1;
	m_Level			= 0;
	m_Part			= 0;
	m_Class			= 0;
	m_TwoHand		= 0;
	m_AttackSpeed	= 0;
	m_DamageMin		= 0;
	m_DamageMax		= 0;
	m_SuccessfulBlocking = 0;
	m_Defense		= 0;
	m_MagicDefense	= 0;
	m_Durability	= 0;
	m_SpecialNum	= 0;	
	m_Value			= 0;	
	m_Option1		= 0;
	m_Option2		= 0;
	m_Option3		= 0;
	m_Number		= 0;
	// 0.96.40 (CItem::Clear, 0x0047E110)
	m_NewOption		= 0;
	m_DurabilitySmall = 0;
	m_CurrentDurabilityState = -1.f;
	m_QuestItem		= 0;
	memset(m_Special,      0, MAX_ITEM_SPECIAL);
	memset(m_SpecialValue, 0, MAX_ITEM_SPECIAL);

	memset(m_Resistance, 0, MAX_RESISTANCE);
}

//----------------------------------------------------------------------------
// 아이템이 존재하는가?
BOOL CItem::IsItem()
{
	if( m_Type < 0 ) return FALSE;
	
	return TRUE;
}

//----------------------------------------------------------------------------
// 기본속성을 기반으로 아이템을 만든다.
// 0.96.40: CItem::Convert at 0x0047E290.
// m_Type is always in the new format (group*32+index). DbVersion 0 = the type arrives in the old
// database format (group*16+index) and is converted here; in the binary only the two old-database loads
// pass 0 (0x004115E0 and 0x0045BB20), the other 27 calls pass 1.
// The current durability (m_Durability) is not written here: the caller sets it beforehand.
void CItem::Convert( int type, BYTE Option1, BYTE Option2, BYTE Option3, BYTE Attribute2, BYTE DbVersion )
{
	int _type = type;
	int n;

	if( DbVersion == 0 )
	{
		_type = (type/16)*MAX_ITEM_INDEX+(type%16);
	}
	if( _type > MAX_ITEM-1 )
	{
		LogAddC(LOGC_RED, "error-L1 : ItemIndex error %d", _type);
	}

	ITEM_ATTRIBUTE *p = &ItemAttribute[_type];

	m_serial			 = p->Serial;
	m_Type               = type;
	if( DbVersion == 0 ) m_Type = _type;

	m_NewOption			 = Attribute2;
	if( p->OptionFlag == 0 ) m_NewOption = 0;

	// 2nd-class wings (12,3 to 12,6) use NewOption for their own options.
	if( _type >= MAKE_ITEMNUM(12,3) && _type <= MAKE_ITEMNUM(12,6) ) Attribute2 = 0;

	if( ItemGetDurability(m_Type, 0, 0) == 0 )
		m_BaseDurability = 0.f;
	else
		m_BaseDurability = (float)ItemGetDurability(m_Type, m_Level, Attribute2&0x7F);

	m_DurabilityState[0] = m_BaseDurability*0.5f;
	m_DurabilityState[1] = m_BaseDurability*0.3f;
	m_DurabilityState[2] = m_BaseDurability*0.2f;

	m_Value				 = p->Value;
	m_AttackSpeed        = p->AttackSpeed;
	m_TwoHand			 = p->TwoHand;
    m_DamageMin          = p->DamageMin;
	m_DamageMax			 = p->DamageMax;
	m_SuccessfulBlocking = p->SuccessfulBlocking;
	m_Defense            = p->Defense;
	m_MagicDefense       = p->MagicDefense;
	m_WalkSpeed          = p->WalkSpeed;
	m_serial			 = p->Serial;
	m_QuestItem			 = p->QuestItem;

	if( m_Durability == 0.f )
		m_CurrentDurabilityState = 1.f;
	else if( m_Durability < m_DurabilityState[2] )
		m_CurrentDurabilityState = 0.5f;
	else if( m_Durability < m_DurabilityState[1] )
		m_CurrentDurabilityState = 0.3f;
	else if( m_Durability < m_DurabilityState[0] )
		m_CurrentDurabilityState = 0.2f;
	else
		m_CurrentDurabilityState = 0.f;

	memcpy(m_RequireClass, p->RequireClass, MAX_CLASSTYPE);
	for( n=0; n<MAX_RESISTANCE; n++ )
		m_Resistance[n] = p->Resistance[n]*(BYTE)m_Level;

	int ItemLevel = p->Level;
	if( Attribute2&0x3F ) ItemLevel = p->Level+25;

	if( p->RequireStrength )
		m_RequireStrength  = ((p->RequireStrength*(ItemLevel+m_Level*3))/100)*3+20;
	else m_RequireStrength = 0;

	if( p->RequireDexterity )
		m_RequireDexterity  = ((p->RequireDexterity*(ItemLevel+m_Level*3))/100)*3+20;
	else m_RequireDexterity = 0;

	if( p->RequireEnergy )
		m_RequireEnergy  = 20+p->RequireEnergy*(ItemLevel+m_Level*4)*3/10;
	else m_RequireEnergy = 0;

	if( p->RequireLevel )
	{
		if( _type >= MAKE_ITEMNUM(12,3) && _type <= MAKE_ITEMNUM(12,6) )
			m_RequireLevel = p->RequireLevel+m_Level*5;
		else
			m_RequireLevel = p->RequireLevel+m_Level*4;
	}
	else m_RequireLevel = 0;

	if( m_Type == MAKE_ITEMNUM(13,10) )	// transformation ring
	{
		if( ItemLevel <= 2 ) m_RequireLevel = 20;
		else m_RequireLevel = 50;
	}

	if( (Attribute2&0x3F) && m_RequireLevel ) m_RequireLevel += 20;

	if( m_DamageMax )
	{
		if( (Attribute2&0x3F) && p->Level )
			m_DamageMax += m_DamageMin*25/p->Level+5;
		m_DamageMax += m_Level*3;
		if( m_Level >= 10 ) m_DamageMax += (m_Level-9)*2-1;
	}
	if( m_DamageMin )
	{
		if( (Attribute2&0x3F) && p->Level )
			m_DamageMin += m_DamageMin*25/p->Level+5;
		m_DamageMin += m_Level*3;
		if( m_Level >= 10 ) m_DamageMin += (m_Level-9)*2-1;
	}
	if( p->SuccessfulBlocking )
	{
		if( (Attribute2&0x3F) && p->Level )
			m_SuccessfulBlocking += m_SuccessfulBlocking*25/p->Level+5;
		m_SuccessfulBlocking += (BYTE)m_Level*3;
		if( m_Level >= 10 ) m_SuccessfulBlocking += ((BYTE)m_Level-9)*2-1;
	}
	if( p->Defense )
	{
		if( m_Type >= ITEM_SHIELD && m_Type < ITEM_SHIELD+MAX_ITEM_INDEX )
		{
			m_Defense += m_Level;
		}
		else
		{
			if( (Attribute2&0x3F) && p->Level )
				m_Defense += m_Defense*12/p->Level+4+p->Level/5;
			if( _type >= MAKE_ITEMNUM(12,3) && _type <= MAKE_ITEMNUM(12,6) )
				m_Defense += m_Level*2;
			else
				m_Defense += m_Level*3;
			if( m_Level >= 10 ) m_Defense += (m_Level-9)*2-1;
		}
	}
	if( p->MagicDefense )
	{
		m_MagicDefense += m_Level*3;
		if( m_Level >= 10 ) m_MagicDefense += (m_Level-9)*2-1;
	}

	m_Level &= 0xf;

	memset(m_Special,      0, MAX_ITEM_SPECIAL);
	memset(m_SpecialValue, 0, MAX_ITEM_SPECIAL);
	m_SpecialNum = 0;
	m_Option1 = 0;
	m_Option2 = 0;
	m_Option3 = 0;

	// Option 1: skill da arma
	if( Option1 )
	{
		if( p->RequireClass[3] && _type == MAKE_ITEMNUM(0,18) )
		{
			m_Special[m_SpecialNum] = AT_SKILL_SWORD5;
			m_Option1 = 1;
		}
		if( p->RequireClass[1] )
		{
			if( _type >= MAKE_ITEMNUM(6,4) && _type < MAKE_ITEMNUM(7,0) )
			{
				m_Special[m_SpecialNum] = AT_SKILL_BLOCKING;
				m_Option1 = 1;
			}
			if( _type == MAKE_ITEMNUM(0,4) || _type == MAKE_ITEMNUM(0,7) || _type == MAKE_ITEMNUM(0,8) )
			{
				m_Special[m_SpecialNum] = AT_SKILL_SWORD3;
				m_Option1 = 1;
			}
			if( _type == MAKE_ITEMNUM(0,3)  || _type == MAKE_ITEMNUM(0,6)  || _type == MAKE_ITEMNUM(0,9) ||
				_type == MAKE_ITEMNUM(0,11) || _type == MAKE_ITEMNUM(0,17) || _type == MAKE_ITEMNUM(3,4) )
			{
				m_Special[m_SpecialNum] = AT_SKILL_SWORD2;
				m_Option1 = 1;
			}
			if( _type == MAKE_ITEMNUM(0,5)  || _type == MAKE_ITEMNUM(0,10) || _type == MAKE_ITEMNUM(0,13) ||
				_type == MAKE_ITEMNUM(0,14) || _type == MAKE_ITEMNUM(0,16) || _type == MAKE_ITEMNUM(3,0)  ||
				(_type >= MAKE_ITEMNUM(3,7) && _type <= MAKE_ITEMNUM(3,9)) )
			{
				m_Special[m_SpecialNum] = AT_SKILL_SWORD4;
				m_Option1 = 1;
			}
			if( _type == MAKE_ITEMNUM(0,12) ||
				(_type >= MAKE_ITEMNUM(1,2) && _type < MAKE_ITEMNUM(2,0)) ||
				_type == MAKE_ITEMNUM(2,1) || _type == MAKE_ITEMNUM(2,3) || _type == MAKE_ITEMNUM(2,4) )
			{
				m_Special[m_SpecialNum] = AT_SKILL_SWORD1;
				m_Option1 = 1;
			}
			if( _type == MAKE_ITEMNUM(0,15) || _type == MAKE_ITEMNUM(2,5) || _type == MAKE_ITEMNUM(2,6) )
			{
				m_Special[m_SpecialNum] = AT_SKILL_SWORD5;
				m_Option1 = 1;
			}
		}
		if( p->RequireClass[2] )
		{
			if( _type >= ITEM_BOW && _type < ITEM_BOW+MAX_ITEM_INDEX &&
				_type != MAKE_ITEMNUM(4,7) && _type != MAKE_ITEMNUM(4,15) )
			{
				m_Special[m_SpecialNum] = AT_SKILL_CROSSBOW;
				m_Option1 = 1;
			}
		}
	}
	if( m_Type == MAKE_ITEMNUM(13,3) )	// Dinorant: the skill always comes
	{
		m_Option1 = 1;
		m_Special[m_SpecialNum] = AT_SKILL_KNIGHTDINORANT;
	}
	m_SpecialNum++;

	// Option 2: sorte
	if( Option2 )
	{
		if( _type >= ITEM_SWORD && _type < ITEM_WING )
		{
			m_Special[m_SpecialNum] = AT_LUCK;
			m_Option2 = 1;
		}
		if( _type >= MAKE_ITEMNUM(12,0) && _type <= MAKE_ITEMNUM(12,6) )
		{
			m_Special[m_SpecialNum] = AT_LUCK;
			m_Option2 = 1;
		}
	}
	m_SpecialNum++;

	// Option 3: additional option
	if( Option3 )
	{
		if( _type >= ITEM_SWORD && _type < ITEM_STAFF )
		{
			m_Special[m_SpecialNum] = AT_IMPROVE_DAMAGE;
			m_Option3 = Option3;
			m_RequireStrength += Option3*4;
		}
		if( _type >= ITEM_STAFF && _type < ITEM_SHIELD )
		{
			m_Special[m_SpecialNum] = AT_IMPROVE_MAGIC;
			m_Option3 = Option3;
			m_RequireStrength += Option3*4;
		}
		if( _type >= ITEM_SHIELD && _type < ITEM_HELM )
		{
			m_Special[m_SpecialNum] = AT_IMPROVE_BLOCKING;
			m_Option3 = Option3;
			m_RequireStrength += Option3*4;
		}
		if( _type >= ITEM_HELM && _type < ITEM_WING )
		{
			m_Special[m_SpecialNum] = AT_IMPROVE_DEFENSE;
			m_Option3 = Option3;
			m_RequireStrength += Option3*4;
		}
		if( _type >= MAKE_ITEMNUM(13,8) && _type <= MAKE_ITEMNUM(13,13) )	// rings and necklaces
		{
			m_Special[m_SpecialNum] = AT_LIFE_REGENERATION;
			m_Option3 = Option3;
		}

		if( _type == MAKE_ITEMNUM(12,0) )
		{
			m_Special[m_SpecialNum] = AT_LIFE_REGENERATION;
			m_Option3 = Option3;
		}
		else if( _type == MAKE_ITEMNUM(12,1) )
		{
			m_Special[m_SpecialNum] = AT_IMPROVE_MAGIC;
			m_Option3 = Option3;
			m_RequireStrength += Option3*4;
		}
		else if( _type == MAKE_ITEMNUM(12,2) )
		{
			m_Special[m_SpecialNum] = AT_IMPROVE_DAMAGE;
			m_Option3 = Option3;
			m_RequireStrength += Option3*4;
		}
		else if( _type == MAKE_ITEMNUM(12,3) )
		{
			m_Special[m_SpecialNum] = AT_IMPROVE_DAMAGE;
			m_Option3 = Option3;
			m_RequireStrength += Option3*4;
			if( m_NewOption&0x20 ) m_Special[m_SpecialNum] = AT_LIFE_REGENERATION;
			else                   m_Special[m_SpecialNum] = AT_IMPROVE_DAMAGE;
		}
		else if( _type == MAKE_ITEMNUM(12,4) )
		{
			m_Option3 = Option3;
			m_RequireStrength += Option3*4;
			if( m_NewOption&0x20 ) m_Special[m_SpecialNum] = AT_IMPROVE_MAGIC;
			else                   m_Special[m_SpecialNum] = AT_LIFE_REGENERATION;
		}
		else if( _type == MAKE_ITEMNUM(12,5) )
		{
			m_Option3 = Option3;
			m_RequireStrength += Option3*4;
			if( m_NewOption&0x20 ) m_Special[m_SpecialNum] = AT_IMPROVE_DAMAGE;
			else                   m_Special[m_SpecialNum] = AT_LIFE_REGENERATION;
		}
		else if( _type == MAKE_ITEMNUM(12,6) )
		{
			m_Option3 = Option3;
			m_RequireStrength += Option3*4;
			if( m_NewOption&0x20 ) m_Special[m_SpecialNum] = AT_IMPROVE_DAMAGE;
			else                   m_Special[m_SpecialNum] = AT_IMPROVE_MAGIC;
		}
		else if( _type == MAKE_ITEMNUM(13,3) )	// Dinorant: three options via the bits
		{
			m_Option3 = Option3;
			if( m_Option3&0x02 )
			{
				m_Special[m_SpecialNum] = AT_IMPROVE_AG_MAX;
				m_SpecialNum++;
			}
			if( m_Option3&0x04 )
			{
				m_Special[m_SpecialNum] = AT_IMPROVE_ATTACK_SPEED;
				m_SpecialNum++;
				m_AttackSpeed += 5;
			}
			if( m_Option3&0x01 )
			{
				m_Special[m_SpecialNum] = AT_DAMAGE_ABSORB;
			}
		}
	}
	m_SpecialNum++;

	// Defense excellent: shields, armor and rings 13,8 and 13,9
	if( (_type >= ITEM_SHIELD && _type < ITEM_WING) ||
		(_type >= MAKE_ITEMNUM(13,8) && _type <= MAKE_ITEMNUM(13,9)) )
	{
		if( (Attribute2>>5)&1 ) { m_Special[m_SpecialNum] = AT_IMPROVE_LIFE;      m_SpecialNum++; }
		if( (Attribute2>>4)&1 ) { m_Special[m_SpecialNum] = AT_IMPROVE_MANA;      m_SpecialNum++; }
		if( (Attribute2>>3)&1 ) { m_Special[m_SpecialNum] = AT_DECREASE_DAMAGE;   m_SpecialNum++; }
		if( (Attribute2>>2)&1 ) { m_Special[m_SpecialNum] = AT_REFLECTION_DAMAGE; m_SpecialNum++; }
		if( (Attribute2>>1)&1 ) { m_Special[m_SpecialNum] = AT_BLOCKING_RATE;     m_SpecialNum++; }
		if( (Attribute2   )&1 ) { m_Special[m_SpecialNum] = AT_IMPROVE_GAIN_GOLD; m_SpecialNum++; }
	}
	// Excellent de ataque: armas, cajados e os colares 13,12 e 13,13
	if( (_type >= ITEM_SWORD && _type < ITEM_SHIELD) ||
		(_type >= MAKE_ITEMNUM(13,12) && _type <= MAKE_ITEMNUM(13,13)) )
	{
		if( (Attribute2>>5)&1 ) { m_Special[m_SpecialNum] = AT_EXCELLENT_DAMAGE; m_SpecialNum++; }

		if( (_type >= ITEM_STAFF && _type < ITEM_SHIELD) || _type == MAKE_ITEMNUM(13,12) )
		{
			if( (Attribute2>>4)&1 ) { m_Special[m_SpecialNum] = AT_IMPROVE_MAGIC_LEVEL;   m_SpecialNum++; }
			if( (Attribute2>>3)&1 ) { m_Special[m_SpecialNum] = AT_IMPROVE_MAGIC_PERCENT; m_SpecialNum++; }
		}
		else
		{
			if( (Attribute2>>4)&1 ) { m_Special[m_SpecialNum] = AT_IMPROVE_DAMAGE_LEVEL;   m_SpecialNum++; }
			if( (Attribute2>>3)&1 ) { m_Special[m_SpecialNum] = AT_IMPROVE_DAMAGE_PERCENT; m_SpecialNum++; }
		}
		if( (Attribute2>>2)&1 )
		{
			m_Special[m_SpecialNum] = AT_IMPROVE_ATTACK_SPEED; m_SpecialNum++;
			m_AttackSpeed += 7;
		}
		if( (Attribute2>>1)&1 ) { m_Special[m_SpecialNum] = AT_IMPROVE_GAIN_LIFE; m_SpecialNum++; }
		if( (Attribute2   )&1 ) { m_Special[m_SpecialNum] = AT_IMPROVE_GAIN_MANA; m_SpecialNum++; }
	}
	// 2nd class wings: their own options come in the stored NewOption
	if( _type >= MAKE_ITEMNUM(12,3) && _type <= MAKE_ITEMNUM(12,6) )
	{
		if( m_NewOption&0x01 ) { m_Special[m_SpecialNum] = AT_PLUS_WING_MAXLIFE;       m_SpecialNum++; }
		if( m_NewOption&0x02 ) { m_Special[m_SpecialNum] = AT_PLUS_WING_MAXMANA;       m_SpecialNum++; }
		if( m_NewOption&0x04 ) { m_Special[m_SpecialNum] = AT_PLUS_ONE_PERCENT_DAMAGE; m_SpecialNum++; }
	}

	// Body part where it is equipped
	if( _type >= MAKE_ITEMNUM(4,0) && _type <= MAKE_ITEMNUM(4,7) )		 m_Part = 1;	// arcos (0..7)
	else if( _type >= ITEM_SWORD  && _type < ITEM_SHIELD )				 m_Part = 0;
	else if( _type >= ITEM_SHIELD && _type < ITEM_HELM )				 m_Part = 1;
	else if( _type >= ITEM_HELM   && _type < ITEM_HELM+MAX_ITEM_INDEX )	 m_Part = 2;
	else if( _type >= MAKE_ITEMNUM(8,0)  && _type < MAKE_ITEMNUM(9,0) )	 m_Part = 3;
	else if( _type >= MAKE_ITEMNUM(9,0)  && _type < MAKE_ITEMNUM(10,0) ) m_Part = 4;
	else if( _type >= MAKE_ITEMNUM(10,0) && _type < MAKE_ITEMNUM(11,0) ) m_Part = 5;
	else if( _type >= MAKE_ITEMNUM(11,0) && _type < MAKE_ITEMNUM(12,0) ) m_Part = 6;
	else if( _type >= MAKE_ITEMNUM(12,0) && _type <= MAKE_ITEMNUM(12,7) ) m_Part = 7;
	else if( _type >= MAKE_ITEMNUM(13,0) && _type <= MAKE_ITEMNUM(13,7) ) m_Part = 8;
	else if( _type >= MAKE_ITEMNUM(13,8) && _type <= MAKE_ITEMNUM(13,11) ) m_Part = 10;
	else if( _type >= MAKE_ITEMNUM(13,12) && _type < MAKE_ITEMNUM(14,0) ) m_Part = 9;
	else m_Part = 0xFF;

	Value();

	// Discount for durability state (except on arrows and bolts)
	if( m_Type != MAKE_ITEMNUM(4,7) && m_Type != MAKE_ITEMNUM(4,15) )
	{
		m_DamageMinOrigin	= m_DamageMin;
		m_DefenseOrigin		= m_Defense;
		m_Magic				= m_DamageMin;	// the binary copies m_DamageMin (0x0047F6E2)

		m_DamageMin				-= (WORD)(m_DamageMin*m_CurrentDurabilityState);
		m_DamageMax				-= (WORD)(m_DamageMax*m_CurrentDurabilityState);
		m_Defense				-= (WORD)(m_Defense*m_CurrentDurabilityState);
		m_SuccessfulBlocking	-= (BYTE)(m_SuccessfulBlocking*m_CurrentDurabilityState);

		if( m_Durability < 1.f ) m_AttackSpeed = 0;
	}
	if( m_Durability == 0.f )
	{
		memset(m_Resistance, 0, MAX_RESISTANCE);
	}
}

int CItem::GetLevel(void)
{
	return ItemAttribute[m_Type].Level;
}

DWORD CItem::GetNumber()
{
	return m_Number;
}

// 0.96.40 (0x0047FD80). What changed from 0.78.02: fixed price from the table (BuyMoney) when
// present; excellent item adds 25 to the price level; arrow and bolt by level; fixed prices for jewels,
// fruits, invitations and event items; wings 12/0 to 12/6 with their own formula; levels 10 and 11; skill
// is worth 1.5x (was 2); option 4; excellent and wing options; and selling deducts 60% of the wear.
void CItem::Value()
{
	if(m_Type == -1) return;

	ITEM_ATTRIBUTE *p = &ItemAttribute[m_Type];

	// 0x0047FDA7: fixed price from the table (last column of item(kor).txt)
	if( p->BuyMoney )
	{
		m_SellMoney = p->BuyMoney;
		m_BuyMoney = p->BuyMoney;

		m_SellMoney = m_SellMoney/3;

		if(m_SellMoney>= 1000)
			m_SellMoney = m_SellMoney/100*100;
		else if(m_SellMoney >= 100)
			m_SellMoney = m_SellMoney/10*10;

		if(m_BuyMoney>= 1000)
			m_BuyMoney = m_BuyMoney/100*100;
		else if(m_BuyMoney >= 100)
			m_BuyMoney = m_BuyMoney/10*10;
		return;
	}

	int Level = (int)sqrt((double)m_Level);

	DWORD Gold = 0;

	int Type = m_Type/MAX_ITEM_INDEX;
	int Level2 = p->Level+m_Level*3;
	int i;

	// 0x0047FEDE: item with an excellent option (66 to 79) is worth 25 extra levels
	int excellent = FALSE;
	for( i=0;i<m_SpecialNum;i++)
	{
		if( m_Special[i] >= AT_IMPROVE_LIFE && m_Special[i] <= AT_IMPROVE_GAIN_MANA )
		{
			excellent = TRUE;
		}
	}
	if( excellent )
	{
		Level2 += 25;
	}
	
	if(m_Type==ITEM_BOW+15)
	{	// 0x0047FF35: arrow, by level
		int levelgold = 70;
		if( m_Level == 1 )
	{
			levelgold = 1200;
		}
		else if( m_Level == 2 )
		{
			levelgold = 2000;
		}
		if(m_Durability > 0)
			Gold = (DWORD)(levelgold * m_Durability / p->Durability);
	}
	else if(m_Type==ITEM_BOW+7)
	{	// 0x0047FFA9: bolt, by level
		if(m_Durability > 0)
	{
			int levelgold = 100;
			if( m_Level == 1 )
			{
				levelgold = 1400;
			}
			else if( m_Level == 2 )
			{
				levelgold = 2200;
			}
			Gold = (DWORD)(levelgold * m_Durability / p->Durability);
		}
	}
	else if(m_Type==ITEM_POTION+13)	// 축석
	{
		Gold = 5000000;
	}
	else if(m_Type==ITEM_POTION+27)
	{
		Gold = 500000000;
	}
	else if(m_Type==ITEM_POTION+28)
	{
		Gold = 1000000000;
	}
	else if(m_Type==ITEM_POTION+29)
	{
		Gold = 2000000000;
	}
	else if(m_Type==ITEM_POTION+14)	// 영석
	{
		Gold = 9000000;
	}
	else if(m_Type==ITEM_WING+15)	// 혼석
	{
		Gold = 6000000;
	}
	else if(m_Type==ITEM_POTION+16)	// Jewel of Life
	{
		Gold = 810000;
	}
	else if(m_Type==ITEM_POTION+22)
	{
		Gold = 50000000;
	}
	else if(m_Type==ITEM_HELPER+15)	// fruta
	{
		Gold = 33000000;
	}
	else if(m_Type==ITEM_HELPER+14)
	{
		Gold = 180000;
	}
	else if(m_Type==ITEM_HELPER+3)	// Dinorant: 300000 more per option (bits 0 to 2 of m_Option3)
	{
		Gold = 960000;
		for( int k=0; k<3; k++ )
		{
			if( m_Option3&(1<<k) )
			{
				Gold += 300000;
			}
		}
	}
	else if(m_Type==ITEM_POTION+17)
	{
		switch( m_Level )
		{
		case 1 : Gold = 15000; break;
		case 2 : Gold = 21000; break;
		case 3 : Gold = 30000; break;
		case 4 : Gold = 45000; break;
		default : Gold = 30000; break;
		}
	}
	else if(m_Type==ITEM_POTION+18)
	{
		switch( m_Level )
		{
		case 1 : Gold = 15000; break;
		case 2 : Gold = 21000; break;
		case 3 : Gold = 30000; break;
		case 4 : Gold = 45000; break;
		default : Gold = 30000; break;
		}
	}
	else if(m_Type==ITEM_POTION+19)
	{
		switch( m_Level )
		{
		case 1 : Gold = 60000; break;
		case 2 : Gold = 84000; break;
		case 3 : Gold = 120000; break;
		case 4 : Gold = 180000; break;
		default : Gold = 120000; break;
		}
	}
	else if(m_Type==ITEM_POTION+20)
	{
		Gold = 900;
	}
	else if(m_Type==ITEM_POTION+21)
	{	// 0x00480333: besides the price, durability goes back to maximum
		Gold = 9000;
		m_Durability = m_BaseDurability;
	}
	else if(m_Type==ITEM_POTION+9 && m_Level == 1)
	{
		Gold = 1000;
	}
	else if(m_Type==ITEM_HELPER+18)
	{
		switch( m_Level )
		{
		case 1 : Gold = 150000; break;
		case 2 : Gold = 660000; break;
		case 3 : Gold = 720000; break;
		case 4 : Gold = 780000; break;
		case 5 : Gold = 840000; break;
		case 6 : Gold = 900000; break;
		default : Gold = 600000; break;
		}
	}
	else if(m_Type==ITEM_HELPER+16 || m_Type==ITEM_HELPER+17)
	{
		switch( m_Level )
		{
		case 1 : Gold = 15000; break;
		case 2 : Gold = 21000; break;
		case 3 : Gold = 30000; break;
		case 4 : Gold = 39000; break;
		case 5 : Gold = 48000; break;
		case 6 : Gold = 60000; break;
		default : Gold = 15000; break;
		}
	}
	else if(p->Value > 0)
	{
		Gold += p->Value*p->Value*10/12;
		if( m_Type >= ITEM_POTION && m_Type <= ITEM_POTION+8)
		{
			Gold *= (DWORD)m_Durability;
		}
	}
    else if( ( Type==12 && m_Type>ITEM_WING+6 )|| Type==13 || Type==15)//12(구슬) 13(사탄,반지) 15(법서)
	{
		Gold = 100+Level2*Level2*Level2;
        for( i=0;i<m_SpecialNum;i++)
		{
			switch(m_Special[i])
			{
			case AT_LIFE_REGENERATION:
				Gold += Gold*m_Option3;
				break;
			}
		}
	}
    else
	{
		switch(m_Level)     //+무기일수록 가중치 붙음
		{
		case 5:Level2 += 4;break;
		case 6:Level2 += 10;break;
		case 7:Level2 += 25;break;
		case 8:Level2 += 45;break;
		case 9:Level2 += 65;break;
		case 10:Level2 += 95;break;
		case 11:Level2 += 135;break;
		}

		if( Type==12 && m_Type<=ITEM_WING+6 )
		{	// 0x004805A0: asas
			Gold = 40000000+((40+Level2)*Level2*Level2*11);
		}
		else
		{
		Gold = 100+(40+Level2)*Level2*Level2/8;
		}

		if(Type>=0 && Type<=6) //무기일때
		{
			if(!p->TwoHand) //한손무기일때 80%
				Gold = Gold*80/100;
		}
        for( i=0;i<m_SpecialNum;i++)
		{
			switch(m_Special[i])
			{
			case AT_SKILL_BLOCKING:
			case AT_SKILL_SWORD1:
			case AT_SKILL_SWORD2:
			case AT_SKILL_SWORD3:
			case AT_SKILL_SWORD4:
			case AT_SKILL_SWORD5:
			case AT_SKILL_CROSSBOW:
				Gold += (DWORD)((float)Gold*1.5f);	// 0x004805E2
				break;
			case AT_IMPROVE_DAMAGE:
			case AT_IMPROVE_MAGIC:
			case AT_IMPROVE_DEFENSE:
			case AT_LIFE_REGENERATION:
				if( Type==12 && m_Type<=ITEM_WING+6 )
				{	// 0x0048064F: on wings the option weighs less
				switch(m_Option3)
				{
					case 1 : Gold += (DWORD)((float)Gold* 3/10);break;
					case 2 : Gold += (DWORD)((float)Gold* 6/10);break;
					case 3 : Gold += (DWORD)((float)Gold*10/10);break;
					case 4 : Gold += (DWORD)((float)Gold*20/10);break;
					}
				}
				else
				{
					switch(m_Option3)
					{
					case 1 : Gold += (DWORD)((float)Gold* 6/10);break;
					case 2 : Gold += (DWORD)((float)Gold*14/10);break;
					case 3 : Gold += (DWORD)((float)Gold*28/10);break;
					case 4 : Gold += (DWORD)((float)Gold*56/10);break;
					}
				}
				break;
			case AT_IMPROVE_BLOCKING:
				switch(m_Option3)
				{
				case 1 : Gold += (DWORD)((float)Gold* 6/10);break;
				case 2 : Gold += (DWORD)((float)Gold*14/10);break;
				case 3 : Gold += (DWORD)((float)Gold*28/10);break;
				case 4 : Gold += (DWORD)((float)Gold*56/10);break;
				}
				break;
			case AT_LUCK:
				Gold += (DWORD)((float)Gold*25/100);
				break;
			case AT_IMPROVE_LIFE:
			case AT_IMPROVE_MANA:
			case AT_DECREASE_DAMAGE:
			case AT_REFLECTION_DAMAGE:
			case AT_BLOCKING_RATE:
			case AT_IMPROVE_GAIN_GOLD:
			case AT_EXCELLENT_DAMAGE:
			case AT_IMPROVE_DAMAGE_LEVEL:
			case AT_IMPROVE_DAMAGE_PERCENT:
			case AT_IMPROVE_MAGIC_LEVEL:
			case AT_IMPROVE_MAGIC_PERCENT:
			case AT_IMPROVE_ATTACK_SPEED:
			case AT_IMPROVE_GAIN_LIFE:
			case AT_IMPROVE_GAIN_MANA:
				Gold += Gold;
				break;
			case AT_PLUS_WING_MAXLIFE:
			case AT_PLUS_WING_MAXMANA:
			case AT_PLUS_ONE_PERCENT_DAMAGE:
			case AT_IMPROVE_AG_MAX:
			case AT_DAMAGE_ABSORB:
				Gold += (DWORD)((float)Gold*25/100);
				break;
			}
		}
	}

	m_SellMoney = Gold;
	m_BuyMoney = Gold;

	m_SellMoney = m_SellMoney/3;
	
	// 0x004809C2: selling discounts 60% of the wear, except potion 14/0 to 14/8 and 13/15 to 13/18
	if( !(m_Type >= ITEM_POTION && m_Type <= ITEM_POTION+8) &&
		m_Type != ITEM_HELPER+15 &&
		m_Type != ITEM_HELPER+16 &&
		m_Type != ITEM_HELPER+17 &&
		m_Type != ITEM_HELPER+18 )
	{
		float persent = 1.f - (m_Durability/m_BaseDurability);
		int repairgold = (int)(m_SellMoney*0.6*persent);
		m_SellMoney -= repairgold;
	}
	
	if(m_SellMoney>= 1000)
		m_SellMoney = m_SellMoney/100*100;
	else if(m_SellMoney >= 100)
		m_SellMoney = m_SellMoney/10*10;

	if(m_BuyMoney>= 1000)
		m_BuyMoney = m_BuyMoney/100*100;
	else if(m_BuyMoney >= 100)
		m_BuyMoney = m_BuyMoney/10*10;

}
//----------------------------------------------------------------------------
// 아이템의 가로 세로 크기를 얻는다.
//----------------------------------------------------------------------------
BOOL CItem::GetSize(int &w, int &h)
{
#ifdef _DEBUG
	if( m_Type < 0 || m_Type > MAX_ITEM-1 ) 
	{
		LogAdd("error: %s %d (m_Type:%d)", __FILE__, __LINE__, m_Type);
		return FALSE;
	}
#endif
	w = ItemAttribute[m_Type].Width;
	h = ItemAttribute[m_Type].Height;

	return TRUE;
	//LogAdd("Item:%d %d", w, h);
}

int CItem::ItemDefense()
{
	if( m_Type < 0 ) return 0;
	
	int Defense = m_Defense;
	PlusSpecial(&Defense,AT_IMPROVE_DEFENSE);
	return Defense;
}

// 아이템을 사용할수 있는 직업인지 
// 0.96.40 (0x00481100): RequireClass 1 = the class uses it; 2 = only after the 2nd class (ChangeUP 1).
BOOL CItem::IsClass(char aClass, int ChangeUP)
{
	if( aClass < 0 || aClass >= MAX_CLASSTYPE )
	{
		LogAdd("클래스 에러 : %d (%s %d)", aClass, __FILE__, __LINE__);
		return FALSE;
	}
	int requireclass = m_RequireClass[aClass];
	if( requireclass == 0 ) return FALSE;
	if( requireclass > 1 )
	{
		if( requireclass != ChangeUP+1 ) return FALSE;
	}
	return TRUE;
}

//----------------------------------------------------------------------------
// 아이템의 이름을 얻는다.
//----------------------------------------------------------------------------
char *CItem::GetName()
{
#ifdef _DEBUG
	if( m_Type < 0 || m_Type > MAX_ITEM-1 ) 
	{
		//LogAdd("error: %s %d (m_Type:%d)", __FILE__, __LINE__, m_Type);
		return NULL;
	}
#endif	
	return ItemAttribute[m_Type].Name;
	//LogAdd("Item:%d %d", w, h);
}

// 0.96.40 (T39): excellent options (m_NewOption). The first six are the defense ones, the others the
// attack ones. Names from S5.4; bit and value from the binary (only 0x004813B0 and 0x00481530 were
// decompiled; for the others the values noted in gObjExtItemApply, 0x00453C40, apply).
int CItem::IsExtLifeAdd()	// 0x004813B0
{
	if( (m_NewOption&0x20) == 0x20 ) return 4;
	return 0;
}

int CItem::IsExtManaAdd()	// 0x004813F0
{
	if( (m_NewOption&0x10) == 0x10 ) return 4;
	return 0;
}

int CItem::IsExtDamageMinus()	// 0x00481430
{
	if( (m_NewOption&0x08) == 0x08 ) return 4;
	return 0;
}

int CItem::IsExtDamageReflect()	// 0x00481470
{
	if( (m_NewOption&0x04) == 0x04 ) return 5;
	return 0;
}

int CItem::IsExtDefenseSuccessfull()	// 0x004814B0
{
	if( (m_NewOption&0x02) == 0x02 ) return 10;
	return 0;
}

int CItem::IsExtMonsterMoney()	// 0x004814F0
{
	if( (m_NewOption&0x01) == 0x01 ) return 40;
	return 0;
}

int CItem::IsExtExcellentDamage()	// 0x00481530
{
	if( m_Type >= ITEM_SHIELD && m_Type < ITEM_HELM ) return 0;
	if( (m_NewOption&0x20) == 0x20 ) return 10;
	return 0;
}

int CItem::IsExtAttackRate()	// 0x00481590
{
	if( (m_NewOption&0x10) == 0x10 ) return 1;
	return 0;
}

int CItem::IsExtAttackRate2()	// 0x004815D0
{
	if( (m_NewOption&0x08) == 0x08 ) return 2;
	return 0;
}

int CItem::IsExtAttackSpeed()	// 0x00481610
{
	if( (m_NewOption&0x04) == 0x04 ) return 7;
	return 0;
}

int CItem::IsExtMonsterDieLife()	// 0x00481650
{
	if( (m_NewOption&0x02) == 0x02 ) return 1;
	return 0;
}

int CItem::IsExtMonsterDieMana()	// 0x00481690
{
	// 0.96.40: shields (192..223, category 6) have no mana on monster kill; on them bit 0x01
	// is zen +40%.
	if( m_Type >= 192 && m_Type < 224 ) return 0;
	if( (m_NewOption&0x01) == 0x01 ) return 1;
	return 0;
}

// 0.96.40 (0x004816F0): 2nd-class wing with option 0x04, 3% ignore defense. Name from S5.4.
int CItem::IsWingOpGetOnePercentDamage()
{
	if( m_Durability < 1.0f ) return 0;
	if( (m_NewOption&0x04) != 0 ) return 3;
	return 0;
}

// 0.96.40 (0x00481750): wing with option 0x08, life on monster kill. S5.4 name. No caller.
// The "== 1" test is never true (the mask is 0x08): bug in the binary, kept.
int CItem::IsWingOpGetLifeToMonster()
{
	if( m_Durability < 1.0f ) return 0;
	if( (m_NewOption&0x08) == 1 ) return 10;
	return 0;
}

// 0.96.40 (0x004817B0): wing with option 0x10, mana on monster kill. S5.4 name. No caller.
// The "== 1" test is never true (the mask is 0x10): binary bug, kept.
int CItem::IsWingOpGetManaToMoster()
{
	if( m_Durability < 1.0f ) return 0;
	if( (m_NewOption&0x10) == 1 ) return 10;
	return 0;
}

// 0.96.40 (0x00481810): Dinorant with option 0x01, 5% less damage. S5.4 name.
int CItem::IsDinorantReduceAttackDamaege()
{
	if( m_Durability < 1.0f ) return 0;
	if( (m_NewOption&0x01) == 0x01 ) return 5;
	return 0;
}

// 0.96.40 (0x00482050): rebuilds the item when durability changes band (50%, 30%, 20% and zero).
// Returns TRUE if it changed. S5.4 name.
BOOL CItem::CheckDurabilityState()
{
	if( m_Durability == 0.0f )
	{
		if( m_CurrentDurabilityState != 1.0f )
		{
			m_CurrentDurabilityState = 1.0f;
			Convert(m_Type, m_Option1, m_Option2, m_Option3, m_NewOption);
			return TRUE;
		}
	}
	else if( m_Durability < m_DurabilityState[2] )
	{
		if( m_CurrentDurabilityState != 0.5f )
		{
			m_CurrentDurabilityState = 0.5f;
			Convert(m_Type, m_Option1, m_Option2, m_Option3, m_NewOption);
			return TRUE;
		}
	}
	else if( m_Durability < m_DurabilityState[1] )
	{
		if( m_CurrentDurabilityState != 0.3f )
		{
			m_CurrentDurabilityState = 0.3f;
			Convert(m_Type, m_Option1, m_Option2, m_Option3, m_NewOption);
			return TRUE;
		}
	}
	else if( m_Durability < m_DurabilityState[0] )
	{
		if( m_CurrentDurabilityState != 0.2f )
		{
			m_CurrentDurabilityState = 0.2f;
			Convert(m_Type, m_Option1, m_Option2, m_Option3, m_NewOption);
			return TRUE;
		}
	}
	else
	{
		if( m_CurrentDurabilityState != 0.0f )
		{
			m_CurrentDurabilityState = 0.0f;
			Convert(m_Type, m_Option1, m_Option2, m_Option3, m_NewOption);
			return TRUE;
		}
	}
	return FALSE;
}

// 0.96.40 (0x00481870): direct wear, no damage or defense math. Adds dur and spends 1 every
// 565. Returns 1 or 2 like the ones below; while it does not spend, returns the item durability (not
// 0). Name from S5.4.
int CItem::DurabilityDown(int dur, int aIndex)
{
	if( m_Durability <= 0 ) return 0;

	m_DurabilitySmall += dur;

	if( m_DurabilitySmall > 564 )
	{
		m_DurabilitySmall = 0;
		m_Durability -= 1;
		if( m_Durability < 0 ) m_Durability = 0;
		if( CheckDurabilityState() ) return 2;
		return 1;
	}
	return (int)m_Durability;
}

// The four wear functions return 0 (nothing), 1 (lost 1 durability) or 2 (lost it and
// changed band: the caller recalculates the character). S5.4 names.

// 0.96.40 (0x00481A20): hand weapon. Adds 2*defense/(damage+damage/2+option) and wears 1 every 565.
int CItem::NormalWeaponDurabilityDown(int defence, int aIndex)
{
	if( m_Durability <= 0 ) return 0;

	int damagemin = m_DamageMinOrigin;
	int plusdamage = 0;
	PlusSpecial(&plusdamage, AT_IMPROVE_DAMAGE);

	if( damagemin == 0 )
	{
		LogAdd("damagemin이 0이다");
		return 0;
	}

	int div = damagemin+damagemin/2+plusdamage;
	if( div == 0 ) return 0;

	int DecreaseDur = (defence*2)/div;
	m_DurabilitySmall += DecreaseDur;

	if( m_DurabilitySmall > 564 )
	{
		m_DurabilitySmall = 0;
		m_Durability -= 1;
		if( m_Durability < 0 ) m_Durability = 0;
		if( CheckDurabilityState() ) return 2;
		return 1;
	}
	return 0;
}

// 0.96.40 (0x00481B70): bow and crossbow. Wears 1 every 780.
int CItem::BowWeaponDurabilityDown(int defence, int aIndex)
{
	if( m_Durability <= 0 ) return 0;

	int damagemin = m_DamageMinOrigin;
	int plusdamage = 0;
	PlusSpecial(&plusdamage, AT_IMPROVE_DAMAGE);

	int div = damagemin+damagemin/2+plusdamage;
	if( div == 0 ) return 0;

	int DecreaseDur = (defence*2)/div;
	m_DurabilitySmall += DecreaseDur;

	if( m_DurabilitySmall > 780 )
	{
		m_DurabilitySmall = 0;
		m_Durability -= 1;
		if( m_Durability < 0 ) m_Durability = 0;
		if( CheckDurabilityState() ) return 2;
		return 1;
	}
	return 0;
}

// 0.96.40 (0x00481CA0): staff. Wears 1 every 1050.
int CItem::StaffWeaponDurabilityDown(int defence, int aIndex)
{
	if( m_Durability <= 0 ) return 0;

	int magic = (m_Magic/2)+(m_Level*2);
	int plusmagic = 0;
	PlusSpecial(&plusmagic, AT_IMPROVE_MAGIC);

	int div = magic+magic/3+plusmagic;
	if( div == 0 ) return 0;

	int DecreaseDur = defence/div;
	m_DurabilitySmall += DecreaseDur;

	if( m_DurabilitySmall > 1050 )
	{
		m_DurabilitySmall = 0;
		m_Durability -= 1;
		if( m_Durability < 0 ) m_Durability = 0;
		if( CheckDurabilityState() ) return 2;
		return 1;
	}
	return 0;
}

// 0.96.40 (0x00481DF0): armor and shield. The divisor depends on who can use the piece
// (RequireClass); wears 1 every 70.
int CItem::ArmorDurabilityDown(int damagemin, int aIndex)
{
	if( m_Durability <= 0 ) return 0;
	if( m_Type == -1 ) return 0;

	int def = m_DefenseOrigin;
	int plusdef = 0;
	int DecreaseDur = 0;

	if( def == 0 )
	{
		LogAdd("def이 0이다");
		return 0;
	}

	if( m_Type >= ITEM_SHIELD && m_Type < ITEM_HELM )
	{
		PlusSpecial(&plusdef, AT_IMPROVE_BLOCKING);
		DecreaseDur = damagemin/(def*5+plusdef);
	}
	else if( m_RequireClass[0] )
	{
		PlusSpecial(&plusdef, AT_IMPROVE_DEFENSE);
		DecreaseDur = damagemin/(def*3+plusdef);
	}
	else if( m_RequireClass[1] )
	{
		PlusSpecial(&plusdef, AT_IMPROVE_DEFENSE);
		DecreaseDur = damagemin/(def*3+plusdef);
	}
	else if( m_RequireClass[2] )
	{
		PlusSpecial(&plusdef, AT_IMPROVE_DEFENSE);
		DecreaseDur = damagemin/(def*2+plusdef);
	}
	else if( m_RequireClass[3] )
	{
		PlusSpecial(&plusdef, AT_IMPROVE_DEFENSE);
		DecreaseDur = damagemin/(def*7+plusdef);
	}

	m_DurabilitySmall += DecreaseDur;

	if( m_DurabilitySmall > 69 )
	{
		m_DurabilitySmall = 0;
		m_Durability -= 1;
		if( m_Durability < 0 ) m_Durability = 0;
		if( CheckDurabilityState() ) return 2;
		return 1;
	}
	return 0;
}

// 0.96.40 (0x004810F0): an item with zero durability gives no bonus; the additional options lose
// the (int)(temp*m_CurrentDurabilityState) part (_ftol truncates, like the C cast); 2nd class
// wings add 50+m_Level*5 and the Dinorant adds 50 AG.
void CItem::PlusSpecial(int* Value,int Special)
{
	if(m_Type < 0 ) return;
	if( m_Durability == 0.0f ) return;	// 0.96.40

	for(int i=0;i<m_SpecialNum;i++)
	{
		if( m_Special[i] == Special )
		{
			int temp;
			switch( Special )
			{
			case AT_IMPROVE_DAMAGE :
			case AT_IMPROVE_MAGIC :
			case AT_IMPROVE_DEFENSE :
				temp = m_Option3*4;
				*Value += temp - (int)((float)temp * m_CurrentDurabilityState);
				break;
			case AT_IMPROVE_BLOCKING :
				temp = m_Option3*5;
				*Value += temp - (int)((float)temp * m_CurrentDurabilityState);
				break;
			case AT_LUCK :
				*Value += 4;
				break;
			case AT_PLUS_WING_MAXLIFE :
			case AT_PLUS_WING_MAXMANA :
				*Value += 50 + m_Level*5;
				break;
			case AT_IMPROVE_AG_MAX :
				*Value += 50;
				break;
			default :	// without the durability penalty
				*Value += m_Option3*4;
				break;
			}
		}
	}
}



void CItem::PlusSpecialPercent(int* Value,int Special, WORD Percent)
{
	if(m_Type < 0 ) return;
	

	for(int i=0;i<m_SpecialNum;i++)
	{
		if( m_Special[i] == Special )
		{
			*Value += *Value*Percent/100;
		}
	}
}


/*
WORD ItemMagicDefense(ITEM *Item)
{
	if(Item->Type == -1) return 0;
	WORD MagicDefense = Item->MagicDefense;
	ItemPlusSpecial(&MagicDefense,PLUS_MAGIC_DEFENSE,Item);
	return MagicDefense;
}
*/

void BufferItemtoConvert3(LPBYTE buf, BYTE & type, BYTE & level, BYTE & op1, BYTE & op2, BYTE & op3, BYTE & dur)
{
	type	= buf[0];
	level	= (buf[1]>>3)&0xF;
	op1		= (buf[1]>>7)&0x01;
	op2		= (buf[1]>>2)&0x01;
	op3		= (buf[1]&0x03);
	dur     = buf[2];	
}

//----------------------------------------------------------------------------
// 아이템 정보를 3바이트 정보로 바꾼다.
//----------------------------------------------------------------------------
void ItemByteConvert3(LPBYTE buf, CItem item[], int maxitem)
{
	int n=0;

	// type/index, Level, Op1, Op2, Op3
	//   4 ,  4  ,   5,   1,    1,   2
	for( int index=0; index<maxitem; index++)
	{
		buf[n] = (BYTE)item[index].m_Type;		// Type       : 8bit
		n++;	

		buf[n] = 0;
		buf[n] |= item[index].m_Level<<3;		// Level	: 5bit
		buf[n] |= item[index].m_Option1<<7;		// Option 1 : 1bit
		buf[n] |= item[index].m_Option2<<2;		// Option 2 : 1bit
		buf[n] |= item[index].m_Option3;			// Option 3 : 2bit

		n++;
		buf[n] = (BYTE)item[index].m_Durability;			// Durability : 8bit
		n++;
	}
}


//----------------------------------------------------------------------------
// 아이템 정보를 7바이트 정보로 바꾼다.
//----------------------------------------------------------------------------
void ItemByteConvert7(LPBYTE buf, CItem item[], int maxitem)
{
	int n=0;
	WORD hiWord, loWord;


	// type / index, Level, Dur, Special, Number
	//   4  ,   4  ,   5,   3,    8        4Byte
	for( int index=0; index<maxitem; index++)
	{
		buf[n] = (BYTE)item[index].m_Type;				// Type       : 4bit
		n++;

		buf[n] = 0;
		buf[n] |= item[index].m_Level<<3;		// Level	: 5bit
		buf[n] |= item[index].m_Option1<<7;		// Option 1 : 1bit
		buf[n] |= item[index].m_Option2<<2;		// Option 2 : 1bit
		buf[n] |= item[index].m_Option3;			// Option 3 : 2bit

		n++;
		buf[n] = (BYTE)item[index].m_Durability;			// Durability : 8bit
		n++;

		hiWord = HIWORD(item[index].m_Number);
		loWord = LOWORD(item[index].m_Number);

     	buf[n] = HIBYTE(hiWord);
		n++;
		buf[n] = LOBYTE(hiWord);
		n++;
		buf[n] = HIBYTE(loWord);
		n++;
		buf[n] = LOBYTE(loWord);
		n++;
	}
}

//----------------------------------------------------------------------------
// 아이템 정보를 10 바이트 정보로 바꾼다.
//----------------------------------------------------------------------------
// 0.96.40 (0x00482630, DBItemByteConvert in Ghidra): the 10 bytes of each item in the database.
//   buf[0]    = low 8 bits of the type
//   buf[1]    = level<<3 | skill<<7 | luck<<2 | low 2 bits of the option
//   buf[2]    = durability
//   buf[3..6] = serial number, high byte to low
//   buf[7]    = 0x80 if the type exceeds 0xFF | 0x40 if the option exceeds 3 | excellent
//   buf[8..9] = the binary does not write them for an existing item: whatever was in the buffer stays
// An empty slot comes out as ten 0xFF, and so does item (13,19) of level 0 to 2 (it is not saved).
void ItemByteConvert10(LPBYTE buf, CItem item[], int maxitem)
{
	int n=0;
	WORD hiWord, loWord;

	for( int index=0; index<maxitem; index++)
	{
		if( item[index].m_Type < 0 ||
			(item[index].m_Type == MAKE_ITEMNUM(13,19) && item[index].m_Level >= 0 && item[index].m_Level < 3) )
		{
			memset(buf+n, 0xFF, MAX_ITEMDBBYTE);
		}
		else
		{
			buf[n] = (BYTE)item[index].m_Type;

			buf[n+1] = 0;
			buf[n+1] |= item[index].m_Level<<3;
			buf[n+1] |= item[index].m_Option1<<7;
			buf[n+1] |= item[index].m_Option2<<2;
			buf[n+1] |= item[index].m_Option3&0x03;

			buf[n+2] = (BYTE)(int)item[index].m_Durability;

			hiWord = HIWORD(item[index].m_Number);
			loWord = LOWORD(item[index].m_Number);

			buf[n+3] = HIBYTE(hiWord);
			buf[n+4] = LOBYTE(hiWord);
			buf[n+5] = HIBYTE(loWord);
			buf[n+6] = LOBYTE(loWord);

			buf[n+7] = 0;
			if( item[index].m_Type > 0xFF )		buf[n+7] = 0x80;
			if( item[index].m_Option3 > 3 )		buf[n+7] |= 0x40;
			buf[n+7] |= item[index].m_NewOption;
		}
		n += MAX_ITEMDBBYTE;
	}
}

// 0.96.40 (0x00481370): does the item have any excellent option?
// 0.96.40 (0x00480DD0; OldValue in S5.4): the value the common Chaos Box mix uses. Bless, Soul,
// Chaos, 14/22 and Life have their own value; the rest is worth m_BuyMoney.
void CItem::OldValue()
{
	if( m_Type == -1 ) return;

	int Gold = 0;

	if( m_Type == MAKE_ITEMNUM(14,13) )			Gold = 100000;
	else if( m_Type == MAKE_ITEMNUM(14,14) )	Gold = 70000;
	else if( m_Type == MAKE_ITEMNUM(12,15) )	Gold = 40000;
	else if( m_Type == MAKE_ITEMNUM(14,22) )	Gold = 450000;
	else if( m_Type == MAKE_ITEMNUM(14,16) )	Gold = 450000;
	else
	{
		m_OldBuyMoney = m_BuyMoney;
		return;
	}

	m_OldBuyMoney = Gold;

	if( m_OldBuyMoney >= 1000 )
		m_OldBuyMoney = m_OldBuyMoney/100*100;
	else if( m_OldBuyMoney >= 100 )
		m_OldBuyMoney = m_OldBuyMoney/10*10;
}

BOOL CItem::IsExtItem()
{
	return (m_NewOption&0x7F) != 0;
}

// 0.96.40 (0x004842B0, IsValidItemType in Ghidra; IsItem in S5.4): does the type exist in item(kor).txt?
BOOL IsItem(int item_num)
{
	if( item_num < 0 || item_num >= MAX_ITEM ) return FALSE;

	return ItemAttribute[item_num].HaveItemInfo;
}

// 0.96.40 (ItemHasDurability no Ghidra; HasItemDurability no S5.4): o item gasta?
BOOL HasItemDurability(int index)
{
	if( ItemAttribute[index].Durability == 0 && ItemAttribute[index].MagicDurability == 0 )
	{
		return FALSE;
	}
	return TRUE;
}

// 0.96.40 (0x00483080; GetAllRepairItemRate no S5.4): taxa do conserto de item quebrado
float GetAllRepairItemRate(int index)
{
	return ItemAttribute[index].AllRepaireMoneyRate;
}

// 0.96.40 (0x004842F0, ItemGetAttribute no Ghidra; GetItemAttr no S5.4): atributo do item, NULL fora da tabela
ITEM_ATTRIBUTE * GetItemAttr(int item_num)
{
	if( item_num < 0 || item_num >= MAX_ITEM ) return NULL;

	return &ItemAttribute[item_num];
}


//----------------------------------------------------------------------------
// 아이템 정보를 3바이트 정보로 바꾼다.
//----------------------------------------------------------------------------
// 0.96.40 (0x00482AE0): the 4 bytes the server uses to describe an item to the client.
//   buf[0] = low 8 bits of the type
//   buf[1] = level<<3 | skill<<7 | luck<<2 | low 2 bits of the option
//   buf[2] = durability
//   buf[3] = 0x80 if the type exceeds 0xFF | 0x40 if the option exceeds 3 | excellent
void ItemByteConvert(LPBYTE buf, CItem item)
{
	int n=0;

	buf[n] = (BYTE)item.m_Type;
	n++;

	buf[n] = 0;
	buf[n] |= item.m_Level<<3;
	buf[n] |= item.m_Option1<<7;
	buf[n] |= item.m_Option2<<2;
	buf[n] |= item.m_Option3&0x03;

	n++;
	buf[n] = (BYTE)item.m_Durability;
	n++;
	buf[n] = 0;
	if( item.m_Type > 0xFF )	buf[n] = 0x80;
	if( item.m_Option3 > 3 )	buf[n] |= 0x40;
	buf[n] |= item.m_NewOption;
}

// 0.96.40 (0x00482C60): the same assembly from the separate fields.
void ItemByteConvert(LPBYTE buf, int type, BYTE Option1, BYTE Option2, BYTE Option3, BYTE level, BYTE dur, BYTE Noption)
{
	int n=0;

	buf[n] = (BYTE)type;
	n++;
	buf[n] = 0;
	buf[n] |= level<<3;
	buf[n] |= Option1<<7;
	buf[n] |= Option2<<2;
	buf[n] |= Option3&0x03;
	n++;
	buf[n] = dur;
	n++;
	buf[n] = 0;
	if( type > 0xFF )	buf[n] = 0x80;
	if( Option3 > 3 )	buf[n] |= 0x40;
	buf[n] |= Noption;
}

// 0.96.40 (0x004822F0, ItemByteConvertRead in Ghidra): the reverse path, from the 4 bytes to the fields.
void ItemByteConvert(LPBYTE buf, int & type, BYTE & level, BYTE & op1, BYTE & op2, BYTE & op3, BYTE & dur)
{
	type	= buf[0]+((buf[3]&0x80)>>7)*256;
	level	= (buf[1]>>3)&0x0F;
	op1		= buf[1]>>7;
	op2		= (buf[1]>>2)&0x01;
	op3		= buf[1]&0x03;
	dur		= buf[2];
	op3		|= (buf[3]&0x40)>>4;
}

// 0.96.40 (0x00482EE0): item max durability by level and by excellent.
int ItemGetDurability(int index, int itemLevel, int ExcellentItem)
{
	if( index == MAKE_ITEMNUM(13,16) || index == MAKE_ITEMNUM(13,17) || index == MAKE_ITEMNUM(14,21) )
		return 0x80;

	int dur = 0;
	if( itemLevel < 5 )
	{
		dur = ItemAttribute[index].Durability+itemLevel;
	}
	else
	{
		if( itemLevel == 10 )		dur = ItemAttribute[index].Durability+17;
		else if( itemLevel == 11 )	dur = ItemAttribute[index].Durability+21;
		else						dur = ItemAttribute[index].Durability-4+itemLevel*2;
	}
	if( (index < MAKE_ITEMNUM(12,3) || index > MAKE_ITEMNUM(12,6)) && ExcellentItem )
		dur += 15;
	return dur;
}


//----------------------------------------------------------------------------
// type,과 index로 아이템 정보를 구한다.
// 최종적으로 실제 인덱스를 만들어 낸다...
// 아이템이 존재하는지도 알수있다.
int ItemGetNumberMake(int type, int index )
{
	int make;

	make = (type*MAX_ITEM_INDEX)+index;
	if( ItemAttribute[make].Width < 1 || ItemAttribute[make].Height < 1 )
	{
		return -1;
	}
	return make;
}

//----------------------------------------------------------------------------
// 인덱스를 넣어주면 아이템의 가로와 세로 크기를 얻을수있다.
void ItemGetSize(int index, int & width, int & height)
{
	width = ItemAttribute[index].Width;
	height= ItemAttribute[index].Height;
}


//----------------------------------------------------------------------------
// 아이템 스크립트 데이터를 읽는다.
//----------------------------------------------------------------------------
// 0.96.40 (CalRepairRate from S5.4, 0x004830B0): same repair rate for every item.
void CalRepairRate(int type, int index, ITEM_ATTRIBUTE *p)
{
	p->RepaireMoneyRate = 0.1f;
	p->AllRepaireMoneyRate = 0.4f;
}

// 0.96.40 (ItemNameLangTxtLoad in Ghidra, 0x00483E30): with Language != 0, the language item file
// only replaces the names. Each section is "type", lines "index name" and "end".
BOOL OpenItemNameScript(char *FileName)
{
	if((SMDFile=fopen(FileName,"r")) == NULL)	
		return FALSE;

	SMDToken Token;
	while(true)
	{
		Token = (*GetToken)();
		if(Token == END) break;
		if(Token == NUMBER)
		{
			int Type = (int)TokenNumber;
			while(true)
			{
				Token = (*GetToken)();
				int Index = (int)TokenNumber;
				if(Token==NAME && strcmp("end",TokenString)==NULL) break;
				ITEM_ATTRIBUTE *p = &ItemAttribute[Type*MAX_ITEM_INDEX+Index];
				Token = (*GetToken)();strcpy(p->Name,TokenString);
			}
		}
	}
	fclose(SMDFile);
	return TRUE;
}

// 0.96.40 (ItemKorTxtLoad, 0x004830E0). After Serial come two new columns (OptionFlag and
// MondownFlag); weapons read level and MagicDur; wings and etc read durability, requirements and price.
BOOL OpenItemScript(char *FileName)
{
	if((SMDFile=fopen(FileName,"r")) == NULL)	
		return FALSE;

	memset(ItemAttribute, 0, sizeof(ItemAttribute));
	for( int n=0; n<MAX_ITEM; n++)
	{
		ItemAttribute[n].Level = 0xFF;
		ItemAttribute[n].RepaireMoneyRate = 0;
		ItemAttribute[n].AllRepaireMoneyRate = 0;
	}

	SMDToken Token;
	while(true)
	{
		Token = (*GetToken)();
		if(Token == END) break;
		if(Token == NUMBER)
		{
			int Type = (int)TokenNumber;
			while(true)
			{
				Token = (*GetToken)();
				int Index = (int)TokenNumber;
				if(Token==NAME && strcmp("end",TokenString)==NULL) break;

               	ITEM_ATTRIBUTE *p = &ItemAttribute[Type*MAX_ITEM_INDEX+Index];
				Token = (*GetToken)();p->Width       = (int)TokenNumber;
				Token = (*GetToken)();p->Height      = (int)TokenNumber;
				Token = (*GetToken)();p->Serial      = (int)TokenNumber;
				Token = (*GetToken)();p->OptionFlag  = (int)TokenNumber;
				Token = (*GetToken)();p->MondownFlag = (int)TokenNumber;
				Token = (*GetToken)();strcpy(p->Name,TokenString);

				if(Type>=0 && Type<=5)
				{
					Token = (*GetToken)();p->Level            = (int)TokenNumber;
					Token = (*GetToken)();p->DamageMin		  = (int)TokenNumber;
					Token = (*GetToken)();p->DamageMax		  = (int)TokenNumber;
					Token = (*GetToken)();p->AttackSpeed      = (int)TokenNumber;
					Token = (*GetToken)();p->Durability       = (int)TokenNumber;
					Token = (*GetToken)();p->MagicDurability  = (int)TokenNumber;
					Token = (*GetToken)();p->RequireStrength  = (int)TokenNumber;
					Token = (*GetToken)();p->RequireDexterity = (int)TokenNumber;
					if(p->Width >= 2) p->TwoHand = true;
					p->Durability += p->MagicDurability;
				}
				if(Type>=6 && Type<=11)
				{
      				Token = (*GetToken)();p->Level            = (int)TokenNumber;
					if(Type==6)
					{
						p->SuccessfulBlocking = p->Level;
						Token = (*GetToken)();p->Defense      = (int)TokenNumber;
					}
					else if(Type>=7 && Type<=9)
					{
						Token = (*GetToken)();p->Defense      = (int)TokenNumber;
						Token = (*GetToken)();p->MagicDefense = (int)TokenNumber;
					}
					else if(Type==10)
					{
						Token = (*GetToken)();p->Defense      = (int)TokenNumber;
						Token = (*GetToken)();p->AttackSpeed  = (int)TokenNumber;
					}
					else if(Type==11)
					{
						Token = (*GetToken)();p->Defense      = (int)TokenNumber;
						Token = (*GetToken)();p->WalkSpeed    = (int)TokenNumber;
					}
					Token = (*GetToken)();p->Durability		  = (int)TokenNumber;
					Token = (*GetToken)();p->RequireStrength  = (int)TokenNumber;
					Token = (*GetToken)();p->RequireDexterity = (int)TokenNumber;
				}
				if(Type==13)
				{
      				Token = (*GetToken)();p->Level          = (int)TokenNumber;
					Token = (*GetToken)();p->Durability     = (int)TokenNumber;
					Token = (*GetToken)();p->Resistance[0]  = (int)TokenNumber;
					Token = (*GetToken)();p->Resistance[1]  = (int)TokenNumber;
					Token = (*GetToken)();p->Resistance[2]  = (int)TokenNumber;
					Token = (*GetToken)();p->Resistance[3]  = (int)TokenNumber;
					p->RequireLevel = p->Level;
				}
				if(Type==14)
				{
					Token = (*GetToken)();p->Value = (int)TokenNumber;
					Token = (*GetToken)();p->Level = (int)TokenNumber;
					p->Durability = 1;
				}
				if(Type==12)
				{
      				Token = (*GetToken)();p->Level            = (int)TokenNumber;
					Token = (*GetToken)();p->Defense          = (int)TokenNumber;
					Token = (*GetToken)();p->Durability       = (int)TokenNumber;
      				Token = (*GetToken)();p->RequireLevel	  = (int)TokenNumber;
					Token = (*GetToken)();p->RequireEnergy    = (int)TokenNumber;
					Token = (*GetToken)();p->RequireStrength  = (int)TokenNumber;
					Token = (*GetToken)();p->RequireDexterity = (int)TokenNumber;
					Token = (*GetToken)();p->BuyMoney         = (int)TokenNumber;
				}
				if(Type==15)
				{
      				Token = (*GetToken)();p->Level            = (int)TokenNumber;
      				Token = (*GetToken)();p->RequireLevel	  = (int)TokenNumber;
					Token = (*GetToken)();p->RequireEnergy    = (int)TokenNumber;
					Token = (*GetToken)();p->BuyMoney         = (int)TokenNumber;
                    p->DamageMin = p->Level;
                    p->DamageMax = p->Level+p->Level/2;
				}
				//사용 클래스
				if(Type<=13 || Type==15 )
				{
					Token = (*GetToken)();p->RequireClass[0]  = (int)TokenNumber;
					Token = (*GetToken)();p->RequireClass[1]  = (int)TokenNumber;
					Token = (*GetToken)();p->RequireClass[2]  = (int)TokenNumber;
					Token = (*GetToken)();p->RequireClass[3]  = (int)TokenNumber;
				}
				CalRepairRate(Type, Index, p);
				p->HaveItemInfo = true;
			}
		}
	}
	fclose(SMDFile);	
	return TRUE;
}

// 아이템의 레벨을 얻는다.
BOOL zzzItemLevel(int type, int index, int level)
{
	int item_num;
	item_num = (type*MAX_ITEM_INDEX)+index;

	if( level < 0 ) level = 0;	// 0.96.40 (0x00483F60)

	if( ItemAttribute[item_num].Level == 0xFF ) return FALSE;	// 레벨이존재하지 않다면.
	if( ItemAttribute[item_num].Level == 0    ) return FALSE;
	if( ItemAttribute[item_num].Level < level ) return TRUE;
	return FALSE;
}

//
int GetLevelItem(int type, int index, int level)
{
	int item_num;
	int itemlevel;

//	level = 65;
	// 0.96.40 (0x00484000): negative level becomes 0 and an item with MondownFlag 0 does not drop from monsters.
	if( level < 0 ) level = 0;
	item_num = (type*MAX_ITEM_INDEX)+index;

	if( ItemAttribute[item_num].MondownFlag == 0 ) return -1;
	if( ItemAttribute[item_num].Level == 0xFF ) return -1;	// 레벨이존재하지 않다면.
	if( ItemAttribute[item_num].Level == 0 ) return -1;	// 레벨이존재하지 않다면.

	if( type == 14 )	// 사과및 물약시리즈는 
	{
		itemlevel = ItemAttribute[item_num].Level;
		
		if( index == 15 ) return -1;	// 금이면 리턴
		if( itemlevel >= (level-8) && itemlevel <= level )
		{
			return 0;
		}		
		return -1;
	}
	// 변신 반지일때는..
	if( type == 13 && index == 10 )
	{
		if( (rand()%10) == 0 )
		{
			int callbead_level=0;
			if( level < 0 ) level = 0;
			callbead_level = level/10;
			if( callbead_level > 0 ) callbead_level -= 1;
			if( callbead_level > 5 ) callbead_level = 5;
			return callbead_level;
		}
		return -1;
	}
	if( type == 12 && index == 11 )
	{	
		if( (rand()%10) == 0 )
		{
			int callbead_level=0;
			if( level < 0 ) level = 0;
			callbead_level = level/10;
			if( callbead_level > 0 ) callbead_level -= 1;
			if( callbead_level > 6 ) callbead_level = 6;	// 0.96.40: up to 6 (was 5)
			return callbead_level;
		}
		// 이번 버젼엔 소환 구슬 안나가게..
		return -1;
	}
	
	itemlevel = ItemAttribute[item_num].Level;
	
	if( ((itemlevel) >= (level-15)) && (itemlevel<=level) )
	{
		if( type == 15 ) return 0;	// 마법서이면 + 레벨은 없다..
		return (level-itemlevel)/3;
	}
	return -1;
}

int GetSerialItem(int type)
{
	int item_num;

	item_num = type;

	if( ItemAttribute[item_num].Level == 0xFF ) return -1;	// 레벨이존재하지 않다면.

	if( ItemAttribute[item_num].Serial == 0 ) return FALSE;
	return TRUE;
}
