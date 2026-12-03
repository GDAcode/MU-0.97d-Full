#ifndef __READSCRIPT_H__
#define __READSCRIPT_H__

#include <stdio.h>

static enum SMDToken 
{
	NAME, 
	NUMBER, 
	END, 
	COMMAND = '#',
	LP = '{',
	RP = '}',
	COMMA = ',',
	SEMICOLON = ';',
	SMD_ERROR
};

static FILE     *SMDFile;
static float    TokenNumber;
static char     TokenString[100];
static SMDToken CurrentToken;

static SMDToken GetToken()
{
	char ch;
	TokenString[0] = '\0';
	do
	{
		if ( (ch =(char) fgetc(SMDFile)) == EOF) return END;
		if (ch=='/' && (ch =(char) fgetc(SMDFile) )=='/')	
		{
			// 0.96.40 (0x0040B9B0 and the other copies): the comment also ends at end of file
			while( ch != '\n' && ch != EOF ) ch = (char) fgetc( SMDFile);
			if( ch == EOF ) return END;
		}
	} while(  isspace(ch) );
	
	char *p, TempString[100];
	switch(ch)
	{	
	case '#':
		return CurrentToken = COMMAND;
	case ';':
		return CurrentToken = SEMICOLON;
	case ',':
		return CurrentToken = COMMA;
	case '{':
		return CurrentToken = LP;
	case '}':
		return CurrentToken = RP;
	case '0':	case '1':	case '2':	case '3':	case '4':
	case '5':	case '6':	case '7':	case '8':	case '9':
	case '.':	case '-':
		ungetc(ch,SMDFile);
		p = TempString;
		// SECURITY FIX N35 (2026-12-03): tokens longer than the 100-byte buffers overflowed the stack/globals
		while ( (  (ch = getc(SMDFile) ) !=EOF) && (ch=='.' || isdigit(ch) || ch=='-') )
		{
			if( p < TempString + sizeof(TempString) - 1 ) *p++ = ch;
		}
		*p = 0;
		TokenNumber = (float)atof(TempString);
		//			sscanf(TempString," %f ",&TokenNumber);
		return CurrentToken = NUMBER;
	case '"':
		p = TokenString;
		while ( (  (ch = getc(SMDFile) ) !=EOF) && (ch!='"'))// || isalnum(ch)) )
		{
			if( p < TokenString + sizeof(TokenString) - 1 ) *p++ = ch;	// SECURITY FIX N35 (2026-12-03)
		}
		if (ch!='"')
			ungetc(ch,SMDFile);
		*p = 0;
		return CurrentToken = NAME;
	default:
		if (isalpha(ch))	
		{
			p = TokenString;
			*p++ = ch;
			while ( (  (ch = getc(SMDFile) ) !=EOF) && (ch=='.' || ch=='_' || isalnum(ch)) )
			{
				if( p < TokenString + sizeof(TokenString) - 1 ) *p++ = ch;	// SECURITY FIX N35 (2026-12-03)
			}
			ungetc(ch,SMDFile);
			*p = 0;
			return CurrentToken = NAME;
		}
		return CurrentToken = SMD_ERROR;
	}
}

#endif