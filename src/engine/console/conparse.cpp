// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/shared/conparse.cpp). See docs/licensing.md.
// Reconstructed source, not original Monolith source.
// Console tokenizer and ConParse methods.
// The original name conparse.cpp is inferred from later source and link order.
// Layout and token limits come from the released engine headers.

#include "bdefs.h"
#include <ctype.h>


#define QUOTE_CHAR      '\"'

enum GNTResult
{
    GNT_NoToken=0,
    GNT_GotToken,
    GNT_GotSemicolon
};


BOOL cp_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs);


DBOOL ConParse::Parse()
{
	if(!m_pCommandPos)
        return FALSE;

    if(!cp_Parse(m_pCommandPos, &m_pCommandPos, m_ArgBuffer, m_Args, &m_nArgs))
	{
        m_pCommandPos = NULL;
	}

    return TRUE;
}


DBOOL ConParse::ParseFind(char *pLookFor, DBOOL bCaseSensitive, DDWORD minTokens)
{
    BOOL equal;

	// Must have at least one token, otherwise it can't find anything.
	if(minTokens == 0)
		minTokens = 1;
	
	while(Parse())
	{
		if(m_nArgs >= (int)minTokens)
		{
			if(bCaseSensitive)
				equal = (strcmp(m_Args[0], pLookFor) == 0);
			else
				equal = (stricmp(m_Args[0], pLookFor) == 0);
		
			if(equal)
			{
                return TRUE;
			}
		}
	}

    return FALSE;
}


static inline void cp_AddChar(char* &pTokenPos, char *pToken, char theChar)
{
	*pTokenPos = theChar;
	if((pTokenPos - pToken) >= PARSE_MAXARGLEN)
	{
		*pTokenPos = 0; // Just truncate it.
		--pTokenPos; // Decrement it so it doesn't overflow but it eats up the rest of the token.
	}

    ++pTokenPos;
}


static int cp_GetNextToken(char* &pCurPos, char* &pTokenPos)
{
    char *pToken;
    char curChar;
    BOOL bEnd, bInQuotes;

    bInQuotes = FALSE;

    // Skip spaces.
    while(pCurPos[0] == ' ')
        pCurPos++;

    // Is there even a string?
    if(pCurPos[0] == 0)
        return GNT_NoToken;

    if(pCurPos[0] == QUOTE_CHAR)
{
        bInQuotes = TRUE;
        pCurPos++;
    }

    pToken = pTokenPos;
    while(1)
    {
        bEnd = FALSE;
        curChar = *pCurPos;

        if((curChar == ';' || iscntrl(curChar)) && !bInQuotes)
        {
            // If this is the first character, then return the fact that it's a semicolon.
            *pTokenPos = 0;
            ++pTokenPos;
            if(pToken[0] == 0)
            {
                ++pCurPos;
                return GNT_GotSemicolon;
            }
            else
            {
                return GNT_GotToken;
            }
        }

        if(curChar == 0 || (curChar == ' ' && !bInQuotes))
        {
            bEnd = TRUE;
        }
        else if(curChar == QUOTE_CHAR && bInQuotes)
        {
            pCurPos++;
            bEnd = TRUE;
        }

        if(bEnd)
        {
            *pTokenPos = 0;
            ++pTokenPos;
            return pToken[0] != 0;      // GNT_GotToken or GNT_NoToken
        }

			cp_AddChar(pTokenPos, pToken, curChar);
			pCurPos++;
		}
	}


BOOL cp_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer, char **argPointers, int *nArgs)
{
    int status;
	char *pCurArgBufferPos, *pToken;
    char *pCurPos;

	// Parse.
	pCurPos = pCommand;
	pCurArgBufferPos = argBuffer;
	*nArgs = 0;

    while(1)
	{
		pToken = pCurArgBufferPos;
		status = cp_GetNextToken(pCurPos, pCurArgBufferPos);

		if(status == GNT_NoToken)
		{
			// All done..
            break;
		}
		else if(status == GNT_GotToken)
		{
			argPointers[*nArgs] = pToken;

			++(*nArgs);
			if(*nArgs >= PARSE_MAXARGS)
				break;
		}
		else if(status == GNT_GotSemicolon)
		{
			// Got a semicolon.. finish up and tell them that there are more.
			*pNewCommandPos = pCurPos;
			return TRUE;
		}
	}

	return FALSE;
}
