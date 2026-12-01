

#ifndef __EVENT_H__
#define __EVENT_H__


extern void LuckyBoxOpenEven(LPOBJECTSTRUCT lpObj);
// 0.96.40: the other boxes that CGItemDropRequest opens by the 14/11 level (S5.4 names)
extern void StarOfXMasOpenEven(LPOBJECTSTRUCT lpObj);		// 0x00438400
extern void FireCrackerOpenEven(LPOBJECTSTRUCT lpObj);		// 0x00437FB0
extern void HeartOfLoveOpenEven(LPOBJECTSTRUCT lpObj);		// 0x00437BE0
extern void SilverMedalOpenEven(LPOBJECTSTRUCT lpObj);		// 0x00437840
extern void GoldMedalOpenEven(LPOBJECTSTRUCT lpObj);		// 0x004374A0
extern void EventChipOpenEven(LPOBJECTSTRUCT lpObj);		// 0x00437030
extern void EledoradoBoxOpenEven(LPOBJECTSTRUCT lpObj, int boxtype, int addlevel, int money);	// 0x00436970
extern BOOL AttackEvent53BagOpen(LPOBJECTSTRUCT lpObj);
extern BOOL AttackEvent55BagOpen(LPOBJECTSTRUCT lpObj);


#endif
