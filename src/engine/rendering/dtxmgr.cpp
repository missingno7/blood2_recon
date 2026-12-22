// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// Native TU dtxmgr.cpp: Shogo symbol/atlas correspondence and the three retail
// Client.exe bodies at 0x22520,0x22680,0x229b0. Text/comments are OURS.
// Seed ancestry: AVP2-Reconstructed src/shared/dtxmgr.cpp, back-evolved to LT1.
// LT1 uses one allocation, palettized bytes, nibble alpha masks, a 36-byte -2
// header and 20-byte mip records; no PFormat, virtual TextureData, command string,
// separate image allocation or descendant skip-image-data mode.
#include "bdefs.h"
#include "de_memory.h"
#include "dstream.h"
#include "dlink.h"
#include <string.h>


#define CURRENT_DTX_VERSION -2
#define LT_RESTYPE_DTX 0
#define DTX_ALPHAMASK 2
#define DTX_MIPSALLOCED 4
#define DTX_SECTIONSFIXED 8
#define DTX_ALPHAMIPSALLOCED 16 // OURS name: measured independent mask-allocation bit.

// Names follow the descendant; LT1 layouts follow retail reads and renderer ABI.
struct DtxHeader {
 DDWORD m_ResType;
 long m_Version;
 unsigned short m_BaseWidth,m_BaseHeight,m_nMipmaps,m_nSections;
 long m_IFlags,m_UserFlags;
 DDWORD m_ExtraLong[3];
};
struct SectionHeader {
 char m_Type[15],m_Name[10];
 DDWORD m_DataLen;
};
struct DtxSection {
 SectionHeader m_Header;
 DtxSection *m_pNext;
 char m_Data[1];
};
struct TextureMipData {
 DDWORD m_Width,m_Height,m_Pitch;
 DBYTE *m_Data,*m_AlphaMask;
};
struct DEPalMgr_t;
struct DEPalette_t;
struct SharedTexture;
#include "palette_lt1.h"
struct TextureData_t {
 DDWORD m_ResType;
 DtxHeader m_Header;
 DLink m_Link;
 DDWORD m_AllocSize;
 DEPalette_t *m_pPalette;
 DtxSection *m_pSections;
 SharedTexture *m_pSharedTexture;
 DDWORD m_Unknown44; // OURS name, meaning unrecovered; not initialized by allocator.
 TextureMipData m_Mips[1]; // Flexible allocation, target stride 0x14.
};
// OURS local name for the on-disk palette block. Header keys and 256 colours,
// read as 0x408 bytes; pal_GetPalette name/signature from Shogo Linux and Mac.
struct DtxPaletteBlock { DDWORD m_Keys[2]; DEColor_t m_Colors[256]; };
DEPalette_t *pal_GetPalette(DEPalMgr_t*,DDWORD*,DEColor_t*);
void dtx_Destroy(TextureData_t*);

TextureData_t *dtx_Alloc(DDWORD baseWidth,DDWORD baseHeight,int bAlphaMasks,
 DDWORD nMipmaps,DDWORD *pAllocSize,DDWORD *pTextureDataSize,DDWORD *pAlphaDataSize)
{
 TextureData_t *pRet;
 DDWORD i,size,width,height,allocSize;
 DDWORD textureDataSize,alphaDataSize;
 DBYTE *pOutData,*pOutAlpha;

 textureDataSize=0;
 alphaDataSize=0;
 width=baseWidth;
 height=baseHeight;
 for(i=0;i<nMipmaps;i++) {
  size=width*height;
  textureDataSize+=size;
  if(bAlphaMasks) {
   if(size>1) size>>=1;
   alphaDataSize+=size;
  }
  width>>=1;
  height>>=1;
 }
 allocSize=sizeof(TextureData_t)-sizeof(TextureMipData)+nMipmaps*sizeof(TextureMipData)+textureDataSize+alphaDataSize;
 pRet=(TextureData_t*)dalloc(allocSize);
 if(!pRet) return DNULL;

 pRet->m_AllocSize=allocSize;
 pRet->m_Link.m_pData=pRet;
 pRet->m_ResType=LT_RESTYPE_DTX;
 pRet->m_Header.m_IFlags=DTX_SECTIONSFIXED;
 pRet->m_Header.m_UserFlags=0;
 pRet->m_Header.m_nMipmaps=(unsigned short)nMipmaps;
 pRet->m_Header.m_BaseWidth=(unsigned short)baseWidth;
 pRet->m_Header.m_BaseHeight=(unsigned short)baseHeight;
 pRet->m_Header.m_Version=CURRENT_DTX_VERSION;
 pRet->m_pSections=DNULL;
 pRet->m_Header.m_nSections=0;
 pRet->m_Header.m_ExtraLong[0]=pRet->m_Header.m_ExtraLong[1]=pRet->m_Header.m_ExtraLong[2]=0;

 pOutData=(DBYTE*)pRet+sizeof(TextureData_t)-sizeof(TextureMipData)+nMipmaps*sizeof(TextureMipData);
 pOutAlpha=bAlphaMasks?pOutData+textureDataSize:DNULL;
 width=baseWidth;
 height=baseHeight;
 for(i=0;i<nMipmaps;i++) {
  pRet->m_Mips[i].m_Width=width;
  pRet->m_Mips[i].m_Height=height;
  pRet->m_Mips[i].m_Pitch=width;
  pRet->m_Mips[i].m_Data=pOutData;
  pRet->m_Mips[i].m_AlphaMask=pOutAlpha;
  size=width*height;
  pOutData+=size;
  if(bAlphaMasks) {
   if(size>1) size>>=1;
   pOutAlpha+=size;
  }
  width>>=1;
  height>>=1;
 }
 if(pAllocSize) *pAllocSize=allocSize;
 if(pTextureDataSize) *pTextureDataSize=textureDataSize;
 if(pAlphaDataSize) *pAlphaDataSize=alphaDataSize;
 return pRet;
}

DRESULT dtx_Create(DStream *pStream,DEPalMgr_t *pPalMgr,TextureData_t **ppOut,int bLoadSections)
{
 DtxHeader hdr;
 TextureData_t *pRet;
 DDWORD i,allocSize,textureDataSize,alphaDataSize;
 SectionHeader sectionHeader;
 DtxSection *pSection;
 DtxPaletteBlock palette;
 DEPalette_t *pPalette;
 DBYTE *pData,*pAlphaData; // OURS name for the separate alpha cursor

 STREAM_READ(hdr);
 if(hdr.m_ResType!=LT_RESTYPE_DTX)
  RETURN_ERROR(1,dtx_Create,DE_INVALIDDATA);
 if(hdr.m_Version!=CURRENT_DTX_VERSION)
  RETURN_ERROR(1,dtx_Create,DE_INVALIDVERSION);
 if(hdr.m_nMipmaps==0 || hdr.m_nMipmaps>15)
  RETURN_ERROR(1,dtx_Create,DE_INVALIDDATA);

 STREAM_READ(palette);
 pPalette=pal_GetPalette(pPalMgr,palette.m_Keys,palette.m_Colors);
 if(!pPalette) RETURN_ERROR(1,dtx_Create,DE_MISSINGPALETTE);
 pRet=dtx_Alloc(hdr.m_BaseWidth,hdr.m_BaseHeight,hdr.m_IFlags&DTX_ALPHAMASK,
  hdr.m_nMipmaps,&allocSize,&textureDataSize,&alphaDataSize);
 if(!pRet) RETURN_ERROR(1,dtx_Create,DE_OUTOFMEMORY);

 pRet->m_pPalette=pPalette;
 pRet->m_pSharedTexture=DNULL;
 memcpy(&pRet->m_Header,&hdr,sizeof(DtxHeader));
 pData=(DBYTE*)pRet+sizeof(TextureData_t)-sizeof(TextureMipData)+hdr.m_nMipmaps*sizeof(TextureMipData);
 pStream->Read(pData,textureDataSize);
 if(hdr.m_IFlags&DTX_ALPHAMASK) {
  // OURS: Shogo Mac 135ad4-135b04 repeats the flag test to select the alpha pointer here.
  pAlphaData=(hdr.m_IFlags&DTX_ALPHAMASK)?pData+textureDataSize:DNULL;
  pStream->Read(pAlphaData,alphaDataSize);
 }

 if(hdr.m_IFlags&DTX_SECTIONSFIXED) {
  if(bLoadSections) {
   for(i=0;i<hdr.m_nSections;i++) {
    STREAM_READ(sectionHeader);
    pSection=(DtxSection*)dalloc(sizeof(DtxSection)-1+sectionHeader.m_DataLen);
    memcpy(&pSection->m_Header,&sectionHeader,sizeof(sectionHeader));
    pStream->Read(pSection->m_Data,sectionHeader.m_DataLen);
    pSection->m_pNext=pRet->m_pSections;
    pRet->m_pSections=pSection;
   }
  }
 } else {
  pRet->m_Header.m_IFlags|=DTX_SECTIONSFIXED;
  pRet->m_Header.m_nSections=0;
 }
 if(pStream->ErrorStatus()!=LT_OK) {
  dtx_Destroy(pRet);
  RETURN_ERROR(1,dtx_Create,DE_INVALIDDATA);
 }
 *ppOut=pRet;
 return LT_OK;
}

void dtx_Destroy(TextureData_t *pData)
{
 DDWORD i;
 DtxSection *pCur,*pNext;
 if(pData) {
  if(pData->m_Header.m_IFlags&DTX_MIPSALLOCED) {
   for(i=0;i<pData->m_Header.m_nMipmaps;i++)
    if(pData->m_Mips[i].m_Data) dfree(pData->m_Mips[i].m_Data);
  }
  if(pData->m_Header.m_IFlags&DTX_ALPHAMIPSALLOCED) {
   for(i=0;i<pData->m_Header.m_nMipmaps;i++)
    if(pData->m_Mips[i].m_AlphaMask) dfree(pData->m_Mips[i].m_AlphaMask);
  }
  pCur=pData->m_pSections;
  while(pCur) {
   pNext=pCur->m_pNext;
   dfree(pCur);
   pCur=pNext;
  }
  dfree(pData);
 }
}
