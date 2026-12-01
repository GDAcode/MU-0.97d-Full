#ifndef __GOBJMONSTER_H__
#define __GOBJMONSTER_H__

extern int  gObjMonsterTopHitDamageUser(LPOBJECTSTRUCT lpMonObj);
extern void gObjMonsterProcess(LPOBJECTSTRUCT	lpObj);
extern BOOL gObjMonsterBackSpring(LPOBJECTSTRUCT lpObj, LPOBJECTSTRUCT lpTargetObj);
extern void gObjMonsterStateProc(LPOBJECTSTRUCT lpObj, int aMsgCode, int aIndex);
extern BOOL gObjMonsterRegen(LPOBJECTSTRUCT lpObj);
extern void gObjMonsterSetHitDamage(LPOBJECTSTRUCT lpObj, int hit_player, int hit_damage );
extern void gObjMonsterHitDamageInit(LPOBJECTSTRUCT lpObj);
extern int  gObjMonsterHitDamageUserDel(LPOBJECTSTRUCT lpObj);
extern int	gObjCallMonsterSetEnemy(LPOBJECTSTRUCT lpObj, int Target);
extern int  gObjMonsterLastHitDamageUser(LPOBJECTSTRUCT lpMonObj, int & hitindex);	// 0x00405230
extern BOOL NpcRusipher(LPOBJECTSTRUCT lpNpc, LPOBJECTSTRUCT lpObj);				// 0x00405820
extern int  gObjMonsterTopHitDamageUser(LPOBJECTSTRUCT lpMonObj);

#endif