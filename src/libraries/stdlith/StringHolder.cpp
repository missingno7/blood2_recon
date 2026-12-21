// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter through AVP2-Reconstructed (src/lithshared/stdlith/stringholder.cpp). See docs/licensing.md.
// Notice of the original file: COPYRIGHT : Monolith 1996 All Rights Reserved
// StringHolder.cpp -- StdLith CStringHolder: pooled string storage.
//
// RECONSTRUCTED SOURCE -- Blood II reconstruction project; NOT original Monolith source.
// Original file: C:\proj\StdLith\StringHolder.cpp (path in the Shogo 2.2 debug server.dll); linked
//   into Blood II 2.1 Server.dll from StdLith.lib (0x2bda0..).
// Seeds: AVP2-Reconstructed lithshared/stdlith/stringholder.cpp (Jupiter text, original 1996 file
//   header) and the released Misc/StdLith.lib member .\Release\StringHolder.obj (VC6, 1999-03).
//   Header: released Misc/StringHolder.h, DynArray.h.
// Verified (Blood II 2.1 Server.dll, strict): see manifest.json.
// Ours: nothing beyond the seed text unless noted.

// Includes....
#include <string.h>
#include "StringHolder.h"


#define DEFAULT_ALLOC_SIZE	150


CStringHolder::CStringHolder()
{
	m_AllocSize = DEFAULT_ALLOC_SIZE;
}


CStringHolder::CStringHolder( unsigned short allocSize )
{
	m_AllocSize = allocSize;
}


CStringHolder::~CStringHolder()
{
	ClearStrings();
}


void CStringHolder::SetAllocSize( unsigned short size )
{
	ASSERT( m_Strings.GetSize() == 0 );
	m_AllocSize = size;
}


char *CStringHolder::AddString( const char *pString, BOOL bFindFirst )
{
	WORD	len = strlen(pString);
	return AddString( pString, bFindFirst, len );
}


char *CStringHolder::AddString( const char *pString, BOOL bFindFirst, unsigned long len )
{
	DWORD i;
	WORD allocSize;
	BOOL bFoundOne;
	char *pRetVal;
	SBank *pBank, theString;


	ASSERT( len <= m_AllocSize );

	// See if we can find it in an array first.
	if( bFindFirst )
	{
		pRetVal = FindString( pString );
		if( pRetVal )
			return pRetVal;
	}

	// See if it'll fit in any of the arrays.
	bFoundOne = FALSE;
	for( i=0; i < m_Strings; i++ )
	{
		pBank = &m_Strings[i];

		if((len+pBank->m_StringSize+1) < pBank->m_AllocSize)
		{
			bFoundOne = TRUE;
			break;
		}
	}

	if( !bFoundOne )
	{
		allocSize = (WORD)(len+1);
		if(m_AllocSize > allocSize)
			allocSize = m_AllocSize;
		
		theString.m_pString = new char[allocSize];
		if( !theString.m_pString )
			return NULL;
		
		theString.m_AllocSize = allocSize;
		theString.m_StringSize = 0;
		if( !m_Strings.Append(theString) )
		{
			theString.m_pString;
			return NULL;
		}
		
		i = (WORD)(m_Strings - 1);
	}

	pBank = &m_Strings[i];
	pRetVal = pBank->m_pString + pBank->m_StringSize;

	memcpy( pRetVal, pString, len );
	pRetVal[len] = 0;

	pBank->m_StringSize += (WORD)(len+1);
	ASSERT( pBank->m_StringSize <= pBank->m_AllocSize );

	return pRetVal;
}


char *CStringHolder::FindString( const char *pString )
{
	WORD a, i, len;
	char *pBaseString;
	SBank *pBank;

	for( a=0; a < m_Strings; a++ )
	{
		pBank = &m_Strings[a];
		pBaseString = pBank->m_pString;
		
		i=0;
		while( i < pBank->m_StringSize )
		{
			len = strlen( &pBaseString[i] );
			if( strcmp(pString, &pBaseString[i]) == 0 )
				return &pBaseString[i];
	
			i += len + 1;
		}	
	}

	return NULL;
}



void CStringHolder::ClearStrings()
{
	DWORD i;

	for( i=0; i < m_Strings; i++ )
	{
		delete m_Strings[i].m_pString;
	}

	m_Strings.SetSize(0);
}




