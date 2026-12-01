#ifndef __ZZZITEM_H__
#define __ZZZITEM_H__
#include <stddef.h>

#include "..\\Include\\ItemDef.h"

/*
typedef struct
{
	short Type;
	BYTE  Level;
	BYTE  Part;
	BYTE  Class;
	bool  TwoHand;
	BYTE  AttackSpeed;
	WORD  DamageMin;
	WORD  DamageMax;
	BYTE  SuccessfulBlocking;
	WORD  Defense;
	WORD  MagicDefense;
	BYTE  Durability;
	BYTE  SpecialNum;
	BYTE  Special     [MAX_ITEM_SPECIAL];
	BYTE  SpecialValue[MAX_ITEM_SPECIAL];	// 레벨..
//	int   Number;
//	BYTE  px;
//	BYTE  py;
} ITEM, *LPITEM;
*/

class CItem
{
public :
	// 0.96.40 layout (T13): 0x84 bytes. S5.4 names (common/zzzitem.h); offsets from the binary
	// (CItem::Clear 0x0047E110, CItem::Convert 0x0047E290, CItem::Value 0x0047FD80,
	// CItem::OldValue 0x00480DD0). Details in docs/sessoes/2026-11-07-gdacode-t13-citem.md.
	DWORD m_Number;				// 0x00
	char  m_serial;				// 0x04
	short m_Type;				// 0x06
	short m_Level;				// 0x08
	BYTE  m_Part;				// 0x0A
	BYTE  m_Class;				// 0x0B
	bool  m_TwoHand;			// 0x0C
	BYTE  m_AttackSpeed;		// 0x0D
	BYTE  m_WalkSpeed;			// 0x0E
	WORD  m_DamageMin;			// 0x10
	WORD  m_DamageMax;			// 0x12
	BYTE  m_SuccessfulBlocking;	// 0x14
	WORD  m_Defense;			// 0x16
	WORD  m_MagicDefense;		// 0x18
	BYTE  m_Speed;				// 0x1A
	WORD  m_DamageMinOrigin;	// 0x1C 0.96.40
	WORD  m_DefenseOrigin;		// 0x1E 0.96.40
	WORD  m_Magic;				// 0x20 0.96.40
	//BYTE  m_Durability;
	float m_Durability;			// 0x24 atual
	WORD  m_DurabilitySmall;	// 0x28 0.96.40
	float m_BaseDurability;		// 0x2C 0.96.40: maximum
	BYTE  m_SpecialNum;			// 0x30
	BYTE  m_Special     [MAX_ITEM_SPECIAL];	// 0x31
	BYTE  m_SpecialValue[MAX_ITEM_SPECIAL];	// 0x39 레벨
	WORD  m_RequireStrength;	// 0x42 (BYTE no 0.78.02)
	WORD  m_RequireDexterity;	// 0x44
	WORD  m_RequireEnergy;		// 0x46
	WORD  m_RequireLevel;		// 0x48
	BYTE  m_RequireClass[MAX_CLASSTYPE];	// 0x4A
	BYTE  m_Resistance[MAX_RESISTANCE];		// 0x4E
	int   m_Value;				// 0x54
	int   m_SellMoney;			// 0x58 팔때 값
	int   m_BuyMoney;			// 0x5C 살때 값
	int   m_OldSellMoney;		// 0x60 0.96.40
	int   m_OldBuyMoney;		// 0x64 0.96.40: CItem::OldValue
	BYTE  m_Option1;			// 0x68 아이템 옵션 1 세팅되었는지?
	BYTE  m_Option2;			// 0x69 아이템 옵션 2 세팅되었는지?
	BYTE  m_Option3;			// 0x6A 아이템 옵션 3 세팅되었는지?
	BYTE  m_NewOption;			// 0x6B
	float m_DurabilityState[4];	// 0x6C 0.96.40: 50%, 30%, 20%
	float m_CurrentDurabilityState;	// 0x7C 0.96.40
	BYTE  m_QuestItem;			// 0x80 0.96.40 (de ItemAttribute.QuestItem)
public :
	CItem();

	void Convert( int type, BYTE Option1=0, BYTE Option2=0, BYTE Option3=0, BYTE Attribute2=0, BYTE DbVersion=1 );
	void Value();	
	BOOL GetSize(int &w, int &h);
	void Clear();
	BOOL IsItem();
	BOOL IsExtItem();
	void OldValue();			// 0.96.40 (0x00480DD0)
	int  ItemDefense();
	BOOL IsClass(char aClass, int ChangeUP);
	char *GetName();
	int  GetLevel(void);
	void PlusSpecial(int *Value,int Special);
	void PlusSpecialPercent(int* Value,int Special, WORD Percent);
	DWORD GetNumber();
	// 0.96.40 (T39): excellent options
	int  IsExtLifeAdd();
	int  IsExtManaAdd();
	int  IsExtDamageMinus();
	int  IsExtDamageReflect();
	int  IsExtDefenseSuccessfull();
	int  IsExtMonsterMoney();
	int  IsExtExcellentDamage();
	int  IsExtAttackRate();
	int  IsExtAttackRate2();
	int  IsExtAttackSpeed();
	int  IsExtMonsterDieLife();
	int  IsExtMonsterDieMana();
	// 0.96.40 (T40): wing and Dinorant options, durability state and wear
	int  IsWingOpGetOnePercentDamage();
	int  IsWingOpGetLifeToMonster();	// 0.96.40 (0x00481750)
	int  IsWingOpGetManaToMoster();		// 0.96.40 (0x004817B0)
	int  IsDinorantReduceAttackDamaege();
	BOOL CheckDurabilityState();
	int  DurabilityDown(int dur, int aIndex);
	int  NormalWeaponDurabilityDown(int defence, int aIndex);
	int  BowWeaponDurabilityDown(int defence, int aIndex);
	int  StaffWeaponDurabilityDown(int defence, int aIndex);
	int  ArmorDurabilityDown(int damagemin, int aIndex);
};

// 0x84: the IMUL 0x84 stride of every inventory access and the push 0x84 of the vector constructor.
static_assert(sizeof(CItem) == 0x84, "CItem: 0x84 bytes no 0.96.40");
static_assert(offsetof(CItem, m_serial) == 0x04, "CItem::m_serial");
static_assert(offsetof(CItem, m_Type) == 0x06, "CItem::m_Type");
static_assert(offsetof(CItem, m_Level) == 0x08, "CItem::m_Level");
static_assert(offsetof(CItem, m_Part) == 0x0A, "CItem::m_Part");
static_assert(offsetof(CItem, m_TwoHand) == 0x0C, "CItem::m_TwoHand");
static_assert(offsetof(CItem, m_AttackSpeed) == 0x0D, "CItem::m_AttackSpeed");
static_assert(offsetof(CItem, m_WalkSpeed) == 0x0E, "CItem::m_WalkSpeed");
static_assert(offsetof(CItem, m_DamageMin) == 0x10, "CItem::m_DamageMin");
static_assert(offsetof(CItem, m_DamageMax) == 0x12, "CItem::m_DamageMax");
static_assert(offsetof(CItem, m_SuccessfulBlocking) == 0x14, "CItem::m_SuccessfulBlocking");
static_assert(offsetof(CItem, m_Defense) == 0x16, "CItem::m_Defense");
static_assert(offsetof(CItem, m_MagicDefense) == 0x18, "CItem::m_MagicDefense");
static_assert(offsetof(CItem, m_DamageMinOrigin) == 0x1C, "CItem::m_DamageMinOrigin");
static_assert(offsetof(CItem, m_DefenseOrigin) == 0x1E, "CItem::m_DefenseOrigin");
static_assert(offsetof(CItem, m_Magic) == 0x20, "CItem::m_Magic");
static_assert(offsetof(CItem, m_Durability) == 0x24, "CItem::m_Durability");
static_assert(offsetof(CItem, m_DurabilitySmall) == 0x28, "CItem::m_DurabilitySmall");
static_assert(offsetof(CItem, m_BaseDurability) == 0x2C, "CItem::m_BaseDurability");
static_assert(offsetof(CItem, m_SpecialNum) == 0x30, "CItem::m_SpecialNum");
static_assert(offsetof(CItem, m_Special) == 0x31, "CItem::m_Special");
static_assert(offsetof(CItem, m_SpecialValue) == 0x39, "CItem::m_SpecialValue");
static_assert(offsetof(CItem, m_RequireStrength) == 0x42, "CItem::m_RequireStrength");
static_assert(offsetof(CItem, m_RequireLevel) == 0x48, "CItem::m_RequireLevel");
static_assert(offsetof(CItem, m_RequireClass) == 0x4A, "CItem::m_RequireClass");
static_assert(offsetof(CItem, m_Resistance) == 0x4E, "CItem::m_Resistance");
static_assert(offsetof(CItem, m_Value) == 0x54, "CItem::m_Value");
static_assert(offsetof(CItem, m_SellMoney) == 0x58, "CItem::m_SellMoney");
static_assert(offsetof(CItem, m_BuyMoney) == 0x5C, "CItem::m_BuyMoney");
static_assert(offsetof(CItem, m_OldSellMoney) == 0x60, "CItem::m_OldSellMoney");
static_assert(offsetof(CItem, m_OldBuyMoney) == 0x64, "CItem::m_OldBuyMoney");
static_assert(offsetof(CItem, m_Option1) == 0x68, "CItem::m_Option1");
static_assert(offsetof(CItem, m_NewOption) == 0x6B, "CItem::m_NewOption");
static_assert(offsetof(CItem, m_DurabilityState) == 0x6C, "CItem::m_DurabilityState");
static_assert(offsetof(CItem, m_CurrentDurabilityState) == 0x7C, "CItem::m_CurrentDurabilityState");
static_assert(offsetof(CItem, m_QuestItem) == 0x80, "CItem::m_QuestItem");

extern BOOL OpenItemScript(char *FileName);
extern BOOL OpenItemNameScript(char *FileName);
extern int  ItemGetNumberMake(int type, int index );
extern void ItemGetSize(int index, int & width, int & height);
extern void ItemByteConvert3(LPBYTE buf, CItem item[], int maxitem);
extern void ItemByteConvert7(LPBYTE buf, CItem item[], int maxitem);
extern void ItemByteConvert10(LPBYTE buf, CItem item[], int maxitem);
extern void ItemByteConvert(LPBYTE buf, CItem item);
extern void ItemByteConvert(LPBYTE buf, int type, BYTE Option1, BYTE Option2, BYTE Option3, BYTE level, BYTE dur, BYTE Noption);
extern void ItemByteConvert(LPBYTE buf, int & type, BYTE & level, BYTE & op1, BYTE & op2, BYTE & op3, BYTE & dur);
extern int  ItemGetDurability(int index, int itemLevel, int ExcellentItem);
extern int  GetLevelItem(int type, int index, int level);
extern BOOL zzzItemLevel(int type, int index, int level);
extern int GetSerialItem(int type);
extern BOOL IsItem(int item_num);
extern BOOL HasItemDurability(int index);
extern float GetAllRepairItemRate(int index);	// 0x00483080
extern ITEM_ATTRIBUTE * GetItemAttr(int item_num);	// 0x004842F0
extern void BufferItemtoConvert3(LPBYTE buf, BYTE & type, BYTE & level, BYTE & op1, BYTE & op2, BYTE & op3, BYTE & dur);

#endif
