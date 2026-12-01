#include "stdafx.h"
#include "..\\Common\\winutil.h"
#include <stdio.h>

#define MAX_BUXCCODE				3

static BYTE	bBuxCode[MAX_BUXCCODE] = {0xFC, 0xCF, 0xAB};

void BuxConvert(char *buf, int size)
{
	for( int n=0; n<size; n++) buf[n] ^= (char)bBuxCode[n%MAX_BUXCCODE];
}

BOOL SQLSyntexCheck(char *SQLString)
{
	char *temp;
	temp = strchr( SQLString, '\'');
	if( temp == NULL ) 
	{
		temp = strchr( SQLString, 0x20);
		if( temp == NULL ) return TRUE;
		return FALSE;
	}
	return FALSE;
}

BOOL SpaceSyntexCheck(char *string)
{
	char *temp;
	temp = strchr( string, 0x20);
	if( temp == NULL ) return TRUE;
	return FALSE;
}

// 한글인지 체크해서 한글일때는 완성된 글자만 넣는다.
BOOL StrHangulCheck(char * str)
{
	BYTE code1, code2, code;
	int i=0, n=0;
	char sztemp[256]="";
	BOOL result = TRUE;
	int  count=255;

	while( count-- )
	{
		code1 = *(str+i);
		i++;
		if( code1 == '\0' ) break;
		if( code1 < 128 ) {
			sztemp[n] = code1; n++;
			continue;
		}
		code2 = *(str+i);
		i++;
		code = (code2)|(code1)<<8;
		if( code > 0 ) {
			sztemp[n] = code1; n++;
			sztemp[n] = code2; n++;
		}
		else result = FALSE;
		if( code2 == '\0' ) break;
	}
	strcpy( str, sztemp);
	return TRUE;
}

void FileSaveString(char *filename, char * string)
{
	FILE * fp;

	fp = fopen(filename, "at");
	if( fp == NULL ) return;
	fprintf(fp,string);
	fprintf(fp,"\n");
	fclose(fp);
}

BOOL IsFile(char *fileName)
{
	FILE * fp;
	fp = fopen(fileName, "rb");
	if( fp == NULL ) return FALSE;
	fclose(fp);
	return TRUE;
}

// 0.96.40 (0x0044D820): C1 packet header. Name and location from S5.4 (winutil.cpp).
void PHeadSetB(LPBYTE lpBuf, BYTE head, int size)
{
	lpBuf[0] = 0xC1;
	lpBuf[1] = (BYTE)size;
	lpBuf[2] = head;
}

// 0.96.40 (0x0044D860): C1 packet header with subcode.
void PHeadSubSetB(LPBYTE lpBuf, BYTE head, BYTE sub, int size)
{
	lpBuf[0] = 0xC1;
	lpBuf[1] = (BYTE)size;
	lpBuf[2] = head;
	lpBuf[3] = sub;
}

// 0.96.40 (0x0044D950): C3 packet header (encrypted).
void PHeadSetBE(LPBYTE lpBuf, BYTE head, int size)
{
	lpBuf[0] = 0xC3;
	lpBuf[1] = (BYTE)size;
	lpBuf[2] = head;
}

// 0.96.40 (0x0044D8A0): C2 packet header (2-byte size, high byte first). No caller.
void PHeadSetW(LPBYTE lpBuf, BYTE head, int size)
{
	lpBuf[0] = 0xC2;
	lpBuf[1] = HIBYTE(size);
	lpBuf[2] = LOBYTE(size);
	lpBuf[3] = head;
}

// 0.96.40 (0x0044D8F0): C2 packet header with subcode. No caller.
void PHeadSubSetW(LPBYTE lpBuf, BYTE head, BYTE sub, int size)
{
	lpBuf[0] = 0xC2;
	lpBuf[1] = HIBYTE(size);
	lpBuf[2] = LOBYTE(size);
	lpBuf[3] = head;
	lpBuf[4] = sub;
}

// 0.96.40 (0x0044D990): C3 packet header (encrypted) with subcode. No caller.
void PHeadSubSetBE(LPBYTE lpBuf, BYTE head, BYTE sub, int size)
{
	lpBuf[0] = 0xC3;
	lpBuf[1] = (BYTE)size;
	lpBuf[2] = head;
	lpBuf[3] = sub;
}
