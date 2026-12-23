// SPDX-License-Identifier: GPL-2.0-or-later
// Adapted from LithTech Jupiter (libs/rezmgr/rezhash.cpp). See docs/licensing.md.
// REZ lookup tables by name, ID, type, and directory.
// Original file C:\proj\Rezmgr\REZHASH.CPP, named in Shogo debug assertions.
// Reconstructed source, not original Monolith source.


#include "assert.h"
#include <stdio.h>
#include <stdlib.h>
#define REZMGRDONTUNDEF
#include "rezmgr.h"
#include <string.h>


// -----------------------------------------------------------------------------------------
// CRezItmHashByName

unsigned int CRezItmHashByName::HashFunc() {
  ASSERT(m_pRezItm != NULL);
  return GetParentHash()->HashFunc(m_pRezItm->GetName());
};


// -----------------------------------------------------------------------------------------
// CRezItmHashTableByName

unsigned int CRezItmHashTableByName::HashFunc(REZCNAME pStr) {
  if (pStr == NULL) return 0;
  unsigned int Count;
  for (Count = 0; *pStr != '\0'; pStr++) { Count++; };
  ASSERT(GetNumBins() > 0);
  return (Count % GetNumBins());
};

CRezItm* CRezItmHashTableByName::Find(REZCNAME sName, BOOL bIgnoreCase) {
  ASSERT(sName != NULL);
  if (sName == NULL) return NULL;
  CRezItmHashByName* pItm = GetFirstInBin(HashFunc(sName));
  if (bIgnoreCase) {
    while (pItm != NULL) {
      ASSERT(pItm->GetRezItm() != NULL);
      ASSERT(pItm->GetRezItm()->GetName() != NULL);
      if (stricmp(pItm->GetRezItm()->GetName(),sName) == 0) return pItm->GetRezItm();
      pItm = pItm->NextInBin();
    }
  }
  else {
    while (pItm != NULL) {
      ASSERT(pItm->GetRezItm() != NULL);
      ASSERT(pItm->GetRezItm()->GetName() != NULL);
      if (strcmp(pItm->GetRezItm()->GetName(),sName) == 0) return pItm->GetRezItm();
      pItm = pItm->NextInBin();
    }
  }
  return NULL;
};


// -----------------------------------------------------------------------------------------
// CRezItmHashByID



// -----------------------------------------------------------------------------------------
// CRezTypeHash

unsigned int CRezTypeHash::HashFunc() {
  ASSERT(m_pRezTyp != NULL);
  return GetParentHash()->HashFunc(m_pRezTyp->GetType());
};


// -----------------------------------------------------------------------------------------
// CRezTypeHashTable

unsigned int CRezTypeHashTable::HashFunc(REZTYPE nType) {
  ASSERT(GetNumBins() > 0);
  return (nType % GetNumBins());
};

CRezTyp* CRezTypeHashTable::Find(REZTYPE nType) {
  CRezTypeHash* pItm = GetFirstInBin(HashFunc(nType));
  while (pItm != NULL) {
    ASSERT(pItm->GetRezTyp() != NULL);
    if (pItm->GetRezTyp()->GetType() == nType) return pItm->GetRezTyp();
    pItm = pItm->NextInBin();
  }
  return NULL;
};


// -----------------------------------------------------------------------------------------
// CRezDirHash

unsigned int CRezDirHash::HashFunc() {
  ASSERT(m_pRezDir != NULL);
  return GetParentHash()->HashFunc(m_pRezDir->GetDirName());
};


// -----------------------------------------------------------------------------------------
// CRezDirHashTable

unsigned int CRezDirHashTable::HashFunc(REZCDIRNAME pStr) {
  ASSERT(pStr != NULL);
  if (pStr == NULL) return 0;
  unsigned int Count;
  for (Count = 0; *pStr != '\0'; pStr++) { Count++; };
  ASSERT(GetNumBins() > 0);
  return (Count % GetNumBins());
};

CRezDir* CRezDirHashTable::Find(REZCDIRNAME sName, BOOL bIgnoreCase) {
  ASSERT(sName != NULL);
  if (sName == NULL) return NULL;
  CRezDirHash* pItm = GetFirstInBin(HashFunc(sName));
  if (bIgnoreCase) {
    while (pItm != NULL) {
      ASSERT(pItm->GetRezDir() != NULL);
      ASSERT(pItm->GetRezDir()->GetDirName() != NULL);
      if (stricmp(pItm->GetRezDir()->GetDirName(),sName) == 0) return pItm->GetRezDir();
      pItm = pItm->NextInBin();
    }
  }
  else {
    while (pItm != NULL) {
      ASSERT(pItm->GetRezDir() != NULL);
      ASSERT(pItm->GetRezDir()->GetDirName() != NULL);
      if (strcmp(pItm->GetRezDir()->GetDirName(),sName) == 0) return pItm->GetRezDir();
      pItm = pItm->NextInBin();
    }
  }
  return NULL;
};



