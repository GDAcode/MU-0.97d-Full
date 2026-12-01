#ifndef __ITEMDEF_H__
#define __ITEMDEF_H__
#include <stddef.h>

#define MAX_ITEM_TYPE      16
#define MAX_ITEM_INDEX     32
#define MAX_ITEM           (MAX_ITEM_TYPE*MAX_ITEM_INDEX)
// 0.96.40: the item type is always group*32+index (ItemGetNumber 0x00482DE0: SHL 5).
#define MAKE_ITEMNUM(type, index)	((type)*MAX_ITEM_INDEX+(index))

#define MAX_ITEM_SPECIAL   8

#define ITEM_LEVEL_NORMAL  8
#define GOLD_TYPE_INDEX			MAKE_ITEMNUM(14,15)	/* 0.96.40: 0x1CF (era (14<<4)+15) */	// 금의 타입과 인덱스

//equipment index
#define EQUIPMENT_WEAPON_RIGHT 0
#define EQUIPMENT_WEAPON_LEFT  1
#define EQUIPMENT_HELM         2
#define EQUIPMENT_ARMOR        3
#define EQUIPMENT_PANTS        4
#define EQUIPMENT_GLOVES       5
#define EQUIPMENT_BOOTS        6
#define EQUIPMENT_WING         7
#define EQUIPMENT_HELPER       8
#define EQUIPMENT_AMULET       9
#define EQUIPMENT_RING_RIGHT   10
#define EQUIPMENT_RING_LEFT    11
#define EQUIPMENT_GOLD         12
//#define MAX_EQUIPMENT          EQUIPMENT_GOLD+1

//item index
#define ITEM_SWORD		 0   //pal,etc
#define ITEM_AXE		 (MAX_ITEM_INDEX*1)  //ran,dru
#define ITEM_MACE		 (MAX_ITEM_INDEX*2)  //ran,nec
#define ITEM_SPEAR		 (MAX_ITEM_INDEX*3)  //ama
#define ITEM_BOW		 (MAX_ITEM_INDEX*4) //ama
#define ITEM_STAFF	 	 (MAX_ITEM_INDEX*5) //soc
#define ITEM_SHIELD		 (MAX_ITEM_INDEX*6)
#define ITEM_HELM		 (MAX_ITEM_INDEX*7)
#define ITEM_ARMOR		 (MAX_ITEM_INDEX*8)
#define ITEM_PANTS		 (MAX_ITEM_INDEX*9)
#define ITEM_GLOVE		 (MAX_ITEM_INDEX*10)
#define ITEM_BOOT		 (MAX_ITEM_INDEX*11)
#define ITEM_WING		 (MAX_ITEM_INDEX*12)
#define ITEM_HELPER		 (MAX_ITEM_INDEX*13)
//#define ITEM_RING		 224
#define ITEM_POTION		 (MAX_ITEM_INDEX*14)
#define ITEM_ETC		 (MAX_ITEM_INDEX*15)

//weapon special
#define PLUS_POISON                1
#define PLUS_COLD                  2
#define PLUS_FIRE                  4
#define PLUS_ATTACK_SPEED          8  //race
#define PLUS_ATTACK_RATING         16 //race
#define PLUS_DAMAGE                32 //race
#define PLUS_MAGIC_DAMAGE          64 //race

//armor special
#define PLUS_DEXTERIRY             1
#define PLUS_DEFENSE               2
#define PLUS_MAGIC_DEFENSE         4
#define PLUS_CHANCE_TO_BLOCK       8  //shield
#define PLUS_WALK_SPEED            16 //boot

//helper special
#define PLUS_STRENGTH              1
#define PLUS_LIFE                  2
#define PLUS_LIFE_STOLEN           4
#define PLUS_MANA                  8
#define PLUS_MANA_STOLEN           16
#define PLUS_LIFE_REGENERATION     32 //helper
#define PLUS_SKILL_LEVEL           64 //helper


// 스킬
/*#define SKILL_POISON               1
#define SKILL_METEORITE            2
#define SKILL_THUNDER              3
#define SKILL_BLOCKING             4
#define SKILL_SWORD1               5
#define SKILL_SWORD2               6
#define SKILL_SWORD3               7
#define SKILL_SWORD4               8
*/

#define MAX_CLASSTYPE 4
#define MAX_RESISTANCE 4

// ITEM_ATTRIBUTE of 0.96.40 (T13): the binary's ItemAttribute table is at 0x06289CB8, with stride
// 0x58 and 512 entries (ItemKorTxtLoad, 0x004830E0). Names from S5.4 (Include/ItemDef.h); offsets from the
// binary. S5.4's RequireVitality (2005) and MagicPW do not exist: at 0x4C is the float.
typedef struct
{
	char Name[32];				// 0x00
	bool HaveItemInfo;			// 0x20 parser writes 1 at the end; IsValidItemType reads it
	bool TwoHand;				// 0x21
	BYTE Level;					// 0x22 start 0xFF
	BYTE Width;					// 0x23
	BYTE Height;				// 0x24
	char Serial;				// 0x25
	BYTE OptionFlag;			// 0x26 0.96.40: new column of item(kor).txt
	BYTE MondownFlag;			// 0x27 0.96.40: new column (drops from monster?)
	BYTE AttackSpeed;			// 0x28
	BYTE WalkSpeed;				// 0x29
	BYTE DamageMin;				// 0x2A
	BYTE DamageMax;				// 0x2B
	BYTE SuccessfulBlocking;	// 0x2C
	BYTE Defense;				// 0x2D
	BYTE MagicDefense;			// 0x2E
	BYTE Speed;					// 0x2F
	BYTE Durability;			// 0x30
	BYTE MagicDurability;		// 0x31 0.96.40: arma soma no Durability
	BYTE AttackDur;				// 0x32 S5.4; nenhum acesso achado no 0.96.40
	BYTE DefenceDur;			// 0x33 S5.4; nenhum acesso achado no 0.96.40
	WORD RequireStrength;		// 0x34
	WORD RequireDexterity;		// 0x36
	WORD RequireEnergy;			// 0x38
	WORD RequireLevel;			// 0x3A
	WORD Value;					// 0x3C
	BYTE RequireClass[MAX_CLASSTYPE];	// 0x3E
	BYTE Resistance[MAX_RESISTANCE];	// 0x42
	int  BuyMoney;				// 0x48 0.96.40: last column of wing etc.
	float RepaireMoneyRate;		// 0x4C CalRepairRate: 0,1
	float AllRepaireMoneyRate;	// 0x50 CalRepairRate: 0,4
	BYTE QuestItem;				// 0x54 the quest reader writes it; CItem::Convert copies it
} ITEM_ATTRIBUTE;

static_assert(sizeof(ITEM_ATTRIBUTE) == 0x58, "ITEM_ATTRIBUTE: passo 0x58 no 0.96.40");
static_assert(offsetof(ITEM_ATTRIBUTE, HaveItemInfo) == 0x20, "ITEM_ATTRIBUTE::HaveItemInfo");
static_assert(offsetof(ITEM_ATTRIBUTE, Level) == 0x22, "ITEM_ATTRIBUTE::Level");
static_assert(offsetof(ITEM_ATTRIBUTE, OptionFlag) == 0x26, "ITEM_ATTRIBUTE::OptionFlag");
static_assert(offsetof(ITEM_ATTRIBUTE, MondownFlag) == 0x27, "ITEM_ATTRIBUTE::MondownFlag");
static_assert(offsetof(ITEM_ATTRIBUTE, AttackSpeed) == 0x28, "ITEM_ATTRIBUTE::AttackSpeed");
static_assert(offsetof(ITEM_ATTRIBUTE, DamageMin) == 0x2A, "ITEM_ATTRIBUTE::DamageMin");
static_assert(offsetof(ITEM_ATTRIBUTE, SuccessfulBlocking) == 0x2C, "ITEM_ATTRIBUTE::SuccessfulBlocking");
static_assert(offsetof(ITEM_ATTRIBUTE, Defense) == 0x2D, "ITEM_ATTRIBUTE::Defense");
static_assert(offsetof(ITEM_ATTRIBUTE, Durability) == 0x30, "ITEM_ATTRIBUTE::Durability");
static_assert(offsetof(ITEM_ATTRIBUTE, MagicDurability) == 0x31, "ITEM_ATTRIBUTE::MagicDurability");
static_assert(offsetof(ITEM_ATTRIBUTE, RequireStrength) == 0x34, "ITEM_ATTRIBUTE::RequireStrength");
static_assert(offsetof(ITEM_ATTRIBUTE, RequireEnergy) == 0x38, "ITEM_ATTRIBUTE::RequireEnergy");
static_assert(offsetof(ITEM_ATTRIBUTE, RequireLevel) == 0x3A, "ITEM_ATTRIBUTE::RequireLevel");
static_assert(offsetof(ITEM_ATTRIBUTE, Value) == 0x3C, "ITEM_ATTRIBUTE::Value");
static_assert(offsetof(ITEM_ATTRIBUTE, RequireClass) == 0x3E, "ITEM_ATTRIBUTE::RequireClass");
static_assert(offsetof(ITEM_ATTRIBUTE, Resistance) == 0x42, "ITEM_ATTRIBUTE::Resistance");
static_assert(offsetof(ITEM_ATTRIBUTE, BuyMoney) == 0x48, "ITEM_ATTRIBUTE::BuyMoney");
static_assert(offsetof(ITEM_ATTRIBUTE, RepaireMoneyRate) == 0x4C, "ITEM_ATTRIBUTE::RepaireMoneyRate");
static_assert(offsetof(ITEM_ATTRIBUTE, AllRepaireMoneyRate) == 0x50, "ITEM_ATTRIBUTE::AllRepaireMoneyRate");
static_assert(offsetof(ITEM_ATTRIBUTE, QuestItem) == 0x54, "ITEM_ATTRIBUTE::QuestItem");


#endif

