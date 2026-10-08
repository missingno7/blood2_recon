// Evidence: read-only B2.1 model bodies, Shogo symbols and measured offsets.
// Section-scan ancestry: AVP2-Reconstructed src/model/model_load.cpp (pinned in provenance.json).
// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// BINARY_GUIDED from read-only Blood II 2.1 binaries; Server.dll RVA 0x145a5 strict,
// Client.exe RVA 0x37190 is also strict; both images verified by engverify in wave 6.
// Original TU: model*.cpp; exact filename uncertain. Storage helpers have no source seed.
// Shogo Linux sibling symbol calls the Server function Model::Model() (medium confidence).
// OURS: function, struct, field names and field types below are descriptive guesses where noted;
// only byte offsets, stored values, allocation size and calls are directly observed.
#include <string.h>
#include "bdefs.h"
#include "dstream.h"
#include "server_de.h"
extern void *dalloc(unsigned long);
extern char g_EmptyString[];
// OURS: storage view used to express observed offsets, not a recovered class declaration.
struct ModelInit {
    char pad0[8]; // OURS: leading bytes, meaning unknown.
    ModelInit *self; // OURS: pointer field at +0x08, type/meaning inferred from self value.
    char *filename; // OURS: pointer field at +0x0c; receives g_EmptyString.
    unsigned long allocation; // OURS: dalloc size accounting word at +0x10, observed += 0xfc.
    unsigned long zero14; // OURS: zeroed field at +0x14, purpose unknown.
    float bounds[6]; // OURS: six float fields at +0x18..+0x2c; bounds meaning inferred.
    char pad30[4]; // OURS: padding/unknown bytes.
    struct Link { Link *next; Link *prev; ModelInit *owner; inline void Init(ModelInit *p) { next = this; prev = this; owner = p; } } links; // OURS: self-linked 3-word node at +0x34.
    char pad40[0x74]; // OURS: unmodeled bytes.
    float radius; // OURS: float at +0xb4; semantic name uncertain.
    float count; // OURS: observed 7.0f at +0xb8; field meaning uncertain.
    unsigned long tag; // OURS: observed 0x48435000 at +0xbc; stored type uncertain.
    float padding0; // OURS: observed zero float at +0xc0; semantic name uncertain.
    char padc4[0x0c]; // OURS: unmodeled bytes.
    char *secondFilename; // OURS: pointer field at +0xd0; receives g_EmptyString.
    char padD4[4]; // OURS: unmodeled bytes.
    float radius2; // OURS: observed 500.0f at +0xd8; semantic name uncertain.
    char padDC[0x20]; // OURS: remaining zeroed bytes through object size 0xfc.
};
void *model_Construct()
{
    ModelInit *p = (ModelInit *)dalloc(0xfc);
    memset(p, 0, 0xfc);
    p->allocation += 0xfc;
    p->filename = g_EmptyString;
    p->secondFilename = g_EmptyString;
    p->self = p;
    p->bounds[0] = 200.0f; p->bounds[1] = 200.0f; p->bounds[2] = 200.0f;
    p->bounds[3] = -200.0f; p->bounds[4] = -200.0f; p->bounds[5] = -200.0f;
    p->radius = 200.0f;
    p->count = 7.0f;
    p->tag = 0x48435000;
    p->padding0 = 0.0f;
    p->radius2 = 500.0f;
    p->links.Init(p);
    return p;
}

// OURS: recursive cleanup helper; the observed fields are named by offset only.
struct ModelCleanupView {
    char pad00[0x20];
    void *ours_pointer20;
    unsigned long ours_word24;
    char pad28[8];
    ModelCleanupView *ours_children30;
    unsigned long ours_child_count34;
};
extern void dfree(void *);
void model_ReleaseNestedStorage(ModelCleanupView *p)
{
    unsigned long i;
    if (p->ours_pointer20) {
        dfree(p->ours_pointer20);
        p->ours_pointer20 = 0;
    }
    p->ours_word24 = 0;
    if (p->ours_children30) {
        for (i = 0; i < p->ours_child_count34; ++i) {
            model_ReleaseNestedStorage(&p->ours_children30[i]);
        }
        dfree(p->ours_children30);
    }
}


// OURS: private wave-6 view of the recursive model-node storage cleanup at
// Server 0x147c4 / Client 0x37400. Field names describe observed offsets only.
struct ModelNodeStorageView {
    ModelNodeStorageView *ours_owner00;
    char ours_pad04[4];
    void *ours_storage08;
    char ours_pad0c[0x1c];
    void *ours_storage28;
    char ours_pad2c[4];
    ModelNodeStorageView *ours_children30;
};
struct ModelNodeStorageOwnerView {
    char ours_pad00[0x34];
    unsigned long ours_child_count34;
};
void model_ReleaseNodeTreeStorage(ModelNodeStorageView *p)
{
    unsigned long i;
    if (p->ours_storage28) {
        dfree(p->ours_storage28);
        p->ours_storage28 = 0;
    }
    if (p->ours_storage08) {
        dfree(p->ours_storage08);
        p->ours_storage08 = 0;
    }
    if (p->ours_children30) {
        i = 0;
        if (i < ((ModelNodeStorageOwnerView *)p->ours_owner00)->ours_child_count34) {
            do {
                model_ReleaseNodeTreeStorage(&p->ours_children30[i]);
                ++i;
            } while (i < ((ModelNodeStorageOwnerView *)p->ours_owner00)->ours_child_count34);
        }
        dfree(p->ours_children30);
        p->ours_children30 = 0;
    }
}


// OURS: private wave-6 offset view of the storage resize helper at Server
// 0x14b26 / Client 0x37820; field meanings remain unknown.
struct ModelAnimArrayStorageView {
    char ours_pad00[0x14];
    unsigned long ours_allocation14;
    char ours_pad18[0x6c];
    unsigned long ours_count84;
    char ours_pad88[0x40];
    void *ours_arrayc8;
    unsigned long ours_countcc;
};
void model_ResizeAnimArrayStorage(ModelAnimArrayStorageView *p)
{
    unsigned long size;
    if (p->ours_arrayc8) {
        dfree(p->ours_arrayc8);
        p->ours_arrayc8 = 0;
    }
    p->ours_countcc = p->ours_count84;
    size = p->ours_count84 << 6;
    p->ours_arrayc8 = dalloc(size);
    p->ours_allocation14 += size;
}


// OURS: measured model-node pointer table views for the binary-guided helpers below.
struct ModelNodeArrayOwnerView {
    char ours_pad00[0x3c];
    ModelNodeStorageView **ours_node_array3c;
    ModelNodeStorageView ours_root_node40;
};
struct ModelNodeArrayCountView {
    char ours_pad00[0x14];
    unsigned long ours_allocation14;
    char ours_pad18[0x6c];
    unsigned long ours_node_count84;
};
// OURS: recursive node-pointer fill; native helper name remains unknown.
// Verified: Server.dll 0x14a3e /73 B and Client.exe 0x37700 /96 B, whole-module strict.
void model_FillNodePointerArray(ModelNodeArrayOwnerView *owner, ModelNodeStorageView *node, unsigned long *index)
{
    unsigned long i = 0;
    owner->ours_node_array3c[*index] = node;
    ++*index;
    if (((ModelNodeStorageOwnerView *)node->ours_owner00)->ours_child_count34 <= 0) return;
    do {
        model_FillNodePointerArray(owner, (ModelNodeStorageView *)((char *)node->ours_children30 + i * 0x34), index);
        ++i;
    } while (i < ((ModelNodeStorageOwnerView *)node->ours_owner00)->ours_child_count34);
}
void model_BuildNodePointerArray(ModelNodeArrayCountView *pCountOwner, ModelNodeArrayOwnerView *pOwner)
{
    unsigned long size;
    unsigned long index;
    if (pOwner->ours_node_array3c) {
        dfree(pOwner->ours_node_array3c);
        pOwner->ours_node_array3c = 0;
    }
    size = pCountOwner->ours_node_count84 << 2;
    pOwner->ours_node_array3c = (ModelNodeStorageView **)dalloc(size);
    pCountOwner->ours_allocation14 += size;
    index = 0;
    model_FillNodePointerArray(pOwner, &pOwner->ours_root_node40, &index);
}

// OURS: Shogo model_SeekToSection identity is medium confidence. The scan
// shape is back-evolved from AVP2 FindSection and the released DStream API.
int model_SeekToSection(DStream *stream, char *sectionName)
{
    char name[256];
    unsigned long nextSection;
    stream->SeekTo(0);
    for (;;) {
        stream->ReadString(name, sizeof(name));
        *stream >> nextSection;
        if (strcmp(sectionName, name) == 0)
            return 1;
        if (nextSection == 0xffffffffUL)
            break;
        stream->SeekTo(nextSection);
    }
    return 0;
}

// OURS: binary-guided animation-node table hypotheses (Blood II target bytes take precedence).
// Seed algorithm: AVP2-Reconstructed src/model/model.cpp, commit 589e337b99e89de37529e1d7cc41999ea90f3528.
// Target observations: Anim node child array +0x30/count +0x34, child stride 0x34;
// associated node pointer +0, measured flag word +0x2e; animation table +0x14;
// Model node count +0x8c and allocation counter +0x14. These are function-local offset views,
// not a unified Model layout; the constructor's +0xb4 observation remains separate.
struct ModelAnimNodeView {
    void *ours_model_node00;
    char ours_pad04[0x2c];
    ModelAnimNodeView *ours_children30;
    unsigned long ours_child_count34;
};
struct ModelAnimNodeTableView {
    char ours_pad00[0x14];
    ModelAnimNodeView **ours_table14;
};
struct ModelAnimNodeOwnerView {
    char ours_pad00[0x14];
    unsigned long ours_allocation14;
    char ours_pad18[0x74];
    unsigned long ours_model_node_count8c;
};
struct ModelAnimModelNodeFlagsView {
    char ours_pad00[0x2e];
    unsigned char ours_flags2e;
    char ours_pad2f[5];
    unsigned long ours_child_count34;
};
void model_FillAnimNodeTable(void *animation, ModelAnimNodeView *node, unsigned long *index)
{
    unsigned long i;
    ModelAnimModelNodeFlagsView *modelNode = (ModelAnimModelNodeFlagsView *)node->ours_model_node00;
    if (modelNode->ours_flags2e & 4) {
        ((ModelAnimNodeTableView *)animation)->ours_table14[*index] = node;
        ++*index;
    }
    i = 0;
    if (i < modelNode->ours_child_count34) {
        do {
            model_FillAnimNodeTable(animation,
                (ModelAnimNodeView *)((char *)node->ours_children30 + i * 0x34), index);
            ++i;
        } while (i < modelNode->ours_child_count34);
    }
}
void model_BuildAnimNodeTable(ModelAnimNodeOwnerView *model, ModelAnimNodeTableView *animation)
{
    unsigned long size;
    unsigned long index;
    if (animation->ours_table14) {
        dfree(animation->ours_table14);
        animation->ours_table14 = 0;
    }
    size = model->ours_model_node_count8c << 2;
    animation->ours_table14 = (ModelAnimNodeView **)dalloc(size);
    model->ours_allocation14 += size;
    index = 0;
    model_FillAnimNodeTable(animation, (ModelAnimNodeView *)((char *)animation + 0x40), &index);
}

// OURS: second private wave-3 model-node closure hypothesis, measured from Blood II target code.
// Node view: flags +0x2e, children +0x30, count +0x34, child stride +0x38.
// Owner view: root +0x48, allocation counter +0x10, all-node table +0x80/count +0x84,
// flagged-node table +0x88/count +0x8c. These are function-local observations, not a global class.
struct ModelFlaggedNodeView {
    char ours_pad00[0x2e];
    unsigned char ours_flags2e;
    char ours_pad2f;
    ModelFlaggedNodeView *ours_children30;
    unsigned long ours_child_count34;
};
struct ModelFlaggedNodeOwnerView {
    char ours_pad00[0x10];
    unsigned long ours_allocation10;
    char ours_pad14[0x34];
    ModelFlaggedNodeView ours_root48;
    void *ours_all_nodes80;
    unsigned long ours_all_node_count84;
    void *ours_flagged_nodes88;
    unsigned long ours_flagged_count8c;
};
unsigned long model_CountFlaggedNodes(ModelFlaggedNodeView *node, unsigned long flagsOnly)
{
    unsigned long count;
    unsigned long i;
    if (!flagsOnly) count = 1;
    else if (node->ours_flags2e & 4) count = 1;
    else count = 0;
    i = 0;
    if (i < node->ours_child_count34) {
        do {
            count += model_CountFlaggedNodes(
                (ModelFlaggedNodeView *)((char *)node->ours_children30 + i * 0x38), flagsOnly);
            ++i;
        } while (i < node->ours_child_count34);
    }
    return count;
}
void model_FillFlaggedNodeArray(ModelFlaggedNodeOwnerView *owner, ModelFlaggedNodeView *node, unsigned long *index)
{
    unsigned long i;
    if (node->ours_flags2e & 4) {
        ((void **)owner->ours_flagged_nodes88)[*index] = node;
        ++*index;
    }
    i = 0;
    if (i < node->ours_child_count34) {
        do {
            model_FillFlaggedNodeArray(owner,
                (ModelFlaggedNodeView *)((char *)node->ours_children30 + i * 0x38), index);
            ++i;
        } while (i < node->ours_child_count34);
    }
}
void model_BuildFlaggedNodeArray(ModelFlaggedNodeOwnerView *owner)
{
    unsigned long size;
    unsigned long index;
    if (owner->ours_flagged_nodes88) {
        dfree(owner->ours_flagged_nodes88);
        owner->ours_flagged_nodes88 = 0;
    }
    owner->ours_flagged_count8c = model_CountFlaggedNodes(&owner->ours_root48, 1);
    size = owner->ours_all_node_count84 << 2;
    owner->ours_flagged_nodes88 = dalloc(size);
    owner->ours_allocation10 += size;
    index = 0;
    model_FillFlaggedNodeArray(owner, &owner->ours_root48, &index);
}

// Complete LT1 model string/animation-record/command closure; recovered ordinary source.
// Client.exe 2.1 model helper cluster: 0x38950 (172), 0x38a00 (101),
// 0x38a70 (88), 0x38ad0 (331). The 0x38950 and 0x38ad0 names are supported
// by Shogo symbols; the two animation-record helper names below are OURS.
// AVP2-Reconstructed src/model/model.cpp is the parser/string-list ancestry.
// Its C++ class layouts and extra parser commands are not copied: these are
// LT1 function-local offset views taken from the Client.exe instructions.
#include <stdlib.h>
#include <string.h>
#include "bdefs.h"

struct Model_t;
typedef struct Model_t Model;
struct ModelAnim_t;
struct ModelNodeStorageView;

extern void *dalloc(unsigned long);
extern void dfree(void *);
extern void model_ReleaseNodeTreeStorage(ModelNodeStorageView *);
extern BOOL cp_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer,
                     char **argPointers, int *nArgs);

// Observed Model string-list layout: accounting at +0x14, head at +0xd4.
// The node has next at +0 and the interned string at +4; allocation is
// strlen(string)+8. Names and types are descriptive OURS.
struct ModelStringNodeView {
    ModelStringNodeView *ours_next;
    char ours_string[1];
};
struct ModelStringOwnerView {
    char ours_pad00[0x14];
    unsigned long ours_allocation14;
    char ours_pad18[0xbc];
    ModelStringNodeView *ours_stringListd4;
};

// Shogo name: model_AddToStringList(Model *, char *).
char *model_AddToStringList(Model *pModel, char *pString)
{
    ModelStringOwnerView *pOwner = (ModelStringOwnerView *)pModel;
    ModelStringNodeView *pCur = pOwner->ours_stringListd4;
    unsigned long size;
    ModelStringNodeView *pNew;

    while (pCur) {
        if (strcmp(pCur->ours_string, pString) == 0)
            return pCur->ours_string;
        pCur = pCur->ours_next;
    }

    size = (unsigned long)strlen(pString) + sizeof(ModelStringNodeView);
    pNew = (ModelStringNodeView *)dalloc(size);
    pOwner->ours_allocation14 += size;
    pNew->ours_next = pOwner->ours_stringListd4;
    pOwner->ours_stringListd4 = pNew;
    strcpy(pNew->ours_string, pString);
    return pNew->ours_string;
}

// Target ModelAnim records are contiguous, 0x74 bytes each (Model+0xf4,
// count +0xf8). Only fields used in this cluster are named; +0x34, +0x14,
// +0x3c are independently freed, and node-tree storage starts at +0x40.
struct ModelAnimRecordView {
    char *ours_name00;
    char ours_pad04[0x10];
    void *ours_allocation14;
    char ours_pad18[0x1c];
    void *ours_allocation34;
    char ours_pad38[4];
    void *ours_allocation3c;
    char ours_nodeTree40[0x34];
};
struct ModelAnimArrayView {
    char ours_pad00[0xf4];
    ModelAnimRecordView *ours_animRecordsf4;
    unsigned long ours_animCountf8;
};

// OURS: inferred helper name. It searches the ModelAnim record array by its
// first string pointer, using the target's case-insensitive comparator.
ModelAnim_t *model_FindAnimationRecord(Model *pModel, char *pName)
{
    ModelAnimArrayView *pModelView = (ModelAnimArrayView *)pModel;
    ModelAnimRecordView *pRecords = pModelView->ours_animRecordsf4;
    unsigned long i;

    for (i = 0; i < pModelView->ours_animCountf8; ++i) {
        if (stricmp(pRecords[i].ours_name00, pName) == 0)
            return (ModelAnim_t *)&pRecords[i];
    }
    return 0;
}

// OURS: inferred helper name. Native order is free +0x34, +0x14, +0x3c,
// then release nested node-tree storage at ModelAnim record+0x40.
void model_TermAnimationRecord(ModelAnim_t *pRecord)
{
    ModelAnimRecordView *pView = (ModelAnimRecordView *)pRecord;
    if (pView->ours_allocation34) {
        dfree(pView->ours_allocation34);
        pView->ours_allocation34 = 0;
    }
    if (pView->ours_allocation14) {
        dfree(pView->ours_allocation14);
        pView->ours_allocation14 = 0;
    }
    if (pView->ours_allocation3c) {
        dfree(pView->ours_allocation3c);
        pView->ours_allocation3c = 0;
    }
    model_ReleaseNodeTreeStorage((ModelNodeStorageView *)pView->ours_nodeTree40);
}

// Parser view: command string +0xd0, float fields +0xb4/+0xb8/+0xbc/+0xc0
// and +0xd8. This view deliberately does not define a unified Model class.
struct ModelCommandView {
    char ours_pad00[0xb4];
    float ours_lodStartDistb4;
    float ours_lodIncrementb8;
    float ours_lodMaxDistbc;
    float ours_mipmapDistAddc0;
    char ours_padc4[0x0c];
    char *ours_commandStringd0;
    void *ours_stringListd4;
    float ours_drawIndexedDistd8;
};

// Shogo name: model_ParseCommandString(Model *). The LT1 target recognizes
// only these five two-argument float properties; AVP2-only command cases are
// intentionally absent. cp_Parse returns true when a semicolon leaves more
// command text, but the final parsed command is still processed on false.
void model_ParseCommandString(Model *pModel)
{
    struct ParseScratch {
        char *commandPos;
        int nArgs;
        char *args[30];
        char argBuffer[0x960];
    } parse;
    ModelCommandView *pView;
    BOOL moreCommands;

    if (!pModel)
        return;
    pView = (ModelCommandView *)pModel;
    if (!pView->ours_commandStringd0)
        return;

    parse.commandPos = pView->ours_commandStringd0;
    do {
        moreCommands = cp_Parse(parse.commandPos, &parse.commandPos,
                                parse.argBuffer, parse.args, &parse.nArgs);
        if (parse.nArgs == 2) {
            if (stricmp("LODSTARTDIST", parse.args[0]) == 0)
                pView->ours_lodStartDistb4 = (float)atof(parse.args[1]);
            else if (stricmp("LODINCREMENT", parse.args[0]) == 0)
                pView->ours_lodIncrementb8 = (float)atof(parse.args[1]);
            else if (stricmp("LODMAXDIST", parse.args[0]) == 0)
                pView->ours_lodMaxDistbc = (float)atof(parse.args[1]);
            else if (stricmp("MIPMAPDISTADD", parse.args[0]) == 0)
                pView->ours_mipmapDistAddc0 = (float)atof(parse.args[1]);
            else if (stricmp("DrawIndexedDist", parse.args[0]) == 0)
                pView->ours_drawIndexedDistd8 = (float)atof(parse.args[1]);
        }
    } while (moreCommands);
}


#include "matrix_ops.h"
// Recovered v6 loader context. Model meanings/names not supplied by symbols are OURS.
// ModelNode38 and AnimNode34 are separate native records, never one hybrid type.
#include <math.h>
struct ModelLoadAnimationView {
    char *ours_name00;
    unsigned long ours_unknown04;
    float ours_dimensions08[3];
    void *ours_flaggedNodes14;
    float ours_min18[3], ours_max24[3];
    float ours_radius30;
    void *ours_keyFrames34;
    unsigned long ours_keyCount38;
    void *ours_nodes3c;
    char ours_root40[0x34];
};
struct ModelLoadView {
    char ours_unknown00[8];
    void *ours_self08;
    char *ours_filename0c;
    unsigned long ours_geometryMemory10, ours_animationMemory14;
    float ours_min18[3], ours_max24[3], ours_radius30;
    char ours_links34[12];
    char ours_unknown40[8];
    char ours_root48[0x38];
    void *ours_nodes80;
    unsigned long ours_nodeCount84;
    void *ours_flaggedNodes88;
    unsigned long ours_flaggedNodeCount8c, ours_nodeGroups90;
    unsigned long ours_vertexCount94;
    char *ours_vertices98;
    unsigned long ours_baseVertexCount9c, ours_triangleCounta0;
    unsigned short *ours_trianglesa4;
    void *ours_uvsa8, *ours_workac;
    unsigned long ours_lodCountb0;
    float ours_lodStartb4, ours_lodIncrementb8, ours_lodMaxbc, ours_mipmapAddc0;
    void *ours_lodsc4, *ours_matricesc8;
    unsigned long ours_matrixCountcc;
    char *ours_commandsd0;
    void *ours_stringsd4;
    float ours_drawIndexedd8;
    unsigned long *ours_stripLengthsdc;
    unsigned long ours_stripCounte0;
    unsigned short *ours_stripse4;
    unsigned long ours_stripIndexCounte8;
    void **ours_stripTrianglesec;
    unsigned long ours_stripTriangleCountf0;
    ModelLoadAnimationView *ours_animationsf4;
    unsigned long ours_animationCountf8;
};
// Shared display/accounting names introduced in region-lead-3. Native ownership
// is not established by the recovered names; both images bind through manifest.
extern unsigned long g_ModelGeometryMemory, g_ModelAnimationMemory;


// Static B2.1 model-loader fragment for Client.exe 0x36960 and 0x36c30.
// All helper/type/field labels marked OURS are descriptive reconstruction names.
// Native original names and the exact source-file split remain unknown.
// Evidence: Client.exe and dual Server.dll read-only disassembly; see layout_notes.md.
#include <string.h>
#include "bdefs.h"
#include "dstream.h"

struct Model_t;
typedef struct Model_t Model;

extern void *dalloc(unsigned long);
extern char *model_AddToStringList(Model *pModel, char *pString); // Shogo symbol, medium confidence.

// OURS: fixed-width vertex bytes used by model geometry helper 0x36960.
// The first 12 bytes are read as a block; +0x0c..+0x13 are left untouched here.
struct OursModelVertex28
{
    float ours_positionOrVector00[3]; // +0x00..+0x0b; geometric role inferred, not named natively.
    BYTE ours_unread0c[8];            // +0x0c..+0x13; not written by 0x36960.
    BYTE ours_payload14[4];           // +0x14..+0x17; +0x17 selects a node matrix in renderer code.
    WORD ours_payload18;              // +0x18..+0x19; directly read as a word.
    WORD ours_payload1a;              // +0x1a..+0x1b; directly read as a word.
};

// OURS: 10-byte geometry/face record. Client D3D mesh code reads indices +0..+5
// and selector +9; meanings of bytes +6..+8 remain unresolved.
struct OursModelFace10
{
    WORD ours_vertexIndex[3];
    BYTE ours_unknown06[3];
    BYTE ours_nodeSelector09;
};

// OURS: offset view for the fields touched by 0x36960. This deliberately does
// not claim to be the complete native Model declaration.
struct OursModelGeometryView
{
    BYTE ours_pad00[0x10];
    unsigned long ours_allocatedBytes10; // +0x10; native helper adds selected allocations.
    BYTE ours_pad14[0x7c];
    unsigned long ours_groupCount90;     // +0x90; outside 0x36960's later logic.
    unsigned long ours_vertexCount94;    // +0x94; drives ModelVertex allocation and reads.
    OursModelVertex28 *ours_vertices98;  // +0x98; 0x1c-byte records.
    unsigned long ours_relatedCount9c;   // +0x9c; read here, not otherwise consumed by 0x36960.
    unsigned long ours_triangleCounta0;  // +0xa0; count read before face/UV arrays.
    OursModelFace10 *ours_facesa4;       // +0xa4; 10 bytes per count entry.
    float *ours_faceUVsa8;               // +0xa8; 6 floats (24 bytes) per count entry.
    BYTE ours_padac[0x04];
    unsigned long ours_offsetCountb0;    // +0xb0; count for +0xc4 WORD table.
    BYTE ours_padb4[0x10];
    WORD *ours_frameOffsetsc4;           // +0xc4; allocation size is count*2 + 2.
};

// OURS: 0x38-byte recursive node record read by 0x36c30. The 12-byte blocks,
// count arrays, and word/flag fields are kept opaque until stronger layout evidence.
struct OursModelNode38
{
    char *ours_name00;                   // +0x00; interned by model_AddToStringList.
    BYTE ours_data04[0x0c];              // +0x04..+0x0f; one 12-byte stream read.
    BYTE ours_data10[0x0c];              // +0x10..+0x1b; one 12-byte stream read.
    BYTE ours_unknown1c[4];              // +0x1c..+0x1f; untouched by 0x36c30.
    WORD *ours_wordArray20;              // +0x20; count*2 bytes, stream-loaded.
    unsigned long ours_wordCount24;      // +0x24; read as a 32-bit count.
    BYTE ours_unknown28[4];              // +0x28..+0x2b; untouched by 0x36c30.
    WORD ours_word2c;                    // +0x2c; read as a 16-bit value.
    BYTE ours_flags2e;                   // +0x2e; flag byte used by strict node helpers.
    BYTE ours_unread2f;                  // +0x2f; untouched by 0x36c30.
    OursModelNode38 *ours_children30;    // +0x30; array stride 0x38.
    unsigned long ours_childCount34;     // +0x34; read as a 32-bit count.
};

// OURS: node-loader owner view only; offset +0x10 is also used by Geometry.
struct OursModelNodeOwnerView
{
    BYTE ours_pad00[0x10];
    unsigned long ours_allocatedBytes10;
};

// OURS name for the void helper at Client.exe 0x36960 / Server.dll 0x13ed2.
void model_LoadGeometry(Model *pModel, DStream *pStream)
{
    OursModelGeometryView *pView = (OursModelGeometryView *)pModel;
    unsigned long i;
    unsigned long bytes;
    OursModelFace10 *pFace;
    OursModelVertex28 *pVertex;

    pStream->Read(&pView->ours_offsetCountb0, 4);
    bytes = pView->ours_offsetCountb0 * 2 + 2;
    pView->ours_frameOffsetsc4 = (WORD *)dalloc(bytes);
    pView->ours_allocatedBytes10 += bytes;
    pStream->Read(pView->ours_frameOffsetsc4, bytes);

    pStream->Read(&pView->ours_triangleCounta0, 4);
    bytes = pView->ours_triangleCounta0 * 10;
    pView->ours_facesa4 = (OursModelFace10 *)dalloc(bytes);
    pView->ours_allocatedBytes10 += bytes;
    pView->ours_faceUVsa8 = (float *)dalloc(pView->ours_triangleCounta0 * 24);

    for (i = 0; i < pView->ours_triangleCounta0; ++i)
    {
        pFace = &pView->ours_facesa4[i];
        pStream->Read(&pView->ours_faceUVsa8[i * 6 + 0], 4);
        pStream->Read(&pView->ours_faceUVsa8[i * 6 + 1], 4);
        if (pView->ours_faceUVsa8[i * 6 + 0] < 0.0001f)
            pView->ours_faceUVsa8[i * 6 + 0] = 0.0001f;
        else if (pView->ours_faceUVsa8[i * 6 + 0] > 0.9999f)
            pView->ours_faceUVsa8[i * 6 + 0] = 0.9999f;
        if (pView->ours_faceUVsa8[i * 6 + 1] < 0.0001f)
            pView->ours_faceUVsa8[i * 6 + 1] = 0.0001f;
        else if (pView->ours_faceUVsa8[i * 6 + 1] > 0.9999f)
            pView->ours_faceUVsa8[i * 6 + 1] = 0.9999f;

        pStream->Read(&pView->ours_faceUVsa8[i * 6 + 2], 4);
        pStream->Read(&pView->ours_faceUVsa8[i * 6 + 3], 4);
        if (pView->ours_faceUVsa8[i * 6 + 2] < 0.0001f)
            pView->ours_faceUVsa8[i * 6 + 2] = 0.0001f;
        else if (pView->ours_faceUVsa8[i * 6 + 2] > 0.9999f)
            pView->ours_faceUVsa8[i * 6 + 2] = 0.9999f;
        if (pView->ours_faceUVsa8[i * 6 + 3] < 0.0001f)
            pView->ours_faceUVsa8[i * 6 + 3] = 0.0001f;
        else if (pView->ours_faceUVsa8[i * 6 + 3] > 0.9999f)
            pView->ours_faceUVsa8[i * 6 + 3] = 0.9999f;

        pStream->Read(&pView->ours_faceUVsa8[i * 6 + 4], 4);
        pStream->Read(&pView->ours_faceUVsa8[i * 6 + 5], 4);
        if (pView->ours_faceUVsa8[i * 6 + 4] < 0.0001f)
            pView->ours_faceUVsa8[i * 6 + 4] = 0.0001f;
        else if (pView->ours_faceUVsa8[i * 6 + 4] > 0.9999f)
            pView->ours_faceUVsa8[i * 6 + 4] = 0.9999f;
        if (pView->ours_faceUVsa8[i * 6 + 5] < 0.0001f)
            pView->ours_faceUVsa8[i * 6 + 5] = 0.0001f;
        else if (pView->ours_faceUVsa8[i * 6 + 5] > 0.9999f)
            pView->ours_faceUVsa8[i * 6 + 5] = 0.9999f;

        pStream->Read(&pFace->ours_vertexIndex[0], 2);
        pStream->Read(&pFace->ours_vertexIndex[1], 2);
        pStream->Read(&pFace->ours_vertexIndex[2], 2);
        pStream->Read(&pFace->ours_unknown06[0], 1);
        pStream->Read(&pFace->ours_unknown06[1], 1);
        pStream->Read(&pFace->ours_unknown06[2], 1);
    }

    pStream->Read(&pView->ours_vertexCount94, 4);
    pStream->Read(&pView->ours_relatedCount9c, 4);
    pView->ours_vertices98 = (OursModelVertex28 *)dalloc(pView->ours_vertexCount94 * 0x1c);
    pView->ours_allocatedBytes10 += pView->ours_vertexCount94 * 0x1c;
    pVertex = pView->ours_vertices98;

    for (i = 0; i < pView->ours_vertexCount94; ++i)
    {
        pStream->Read(&pVertex[i].ours_positionOrVector00[0], 0x0c);
        pStream->Read(&pVertex[i].ours_payload14[0], 1);
        pStream->Read(&pVertex[i].ours_payload14[1], 1);
        pStream->Read(&pVertex[i].ours_payload14[2], 1);
        pStream->Read(&pVertex[i].ours_payload14[3], 1);
        pStream->Read(&pVertex[i].ours_payload18, 2);
        pStream->Read(&pVertex[i].ours_payload1a, 2);
    }

    for (i = 0; i < pView->ours_triangleCounta0; ++i)
    {
        pFace = &pView->ours_facesa4[i];
        pFace->ours_nodeSelector09 = pVertex[pFace->ours_vertexIndex[0]].ours_payload14[3];
    }
}

// OURS name for the void recursive record helper at Client.exe 0x36c30 /
// Server.dll 0x1415e. It makes no allocation/error checks; the outer Model
// wrapper observes DStream errors only after the complete InternalLoad path.
void model_LoadNode(Model *pModel, OursModelNode38 *pNode, DStream *pStream)
{
    char name[0x1f4];
    unsigned long childBytes;
    OursModelNodeOwnerView *pOwner = (OursModelNodeOwnerView *)pModel;
    unsigned long i;

    pStream->Read(&pNode->ours_data04[0], 0x0c);
    pStream->Read(&pNode->ours_data10[0], 0x0c);
    pStream->ReadString(name, sizeof(name));
    pNode->ours_name00 = model_AddToStringList(pModel, name);
    pStream->Read(&pNode->ours_word2c, 2);
    pStream->Read(&pNode->ours_flags2e, 1);
    pStream->Read(&pNode->ours_wordCount24, 4);
    pNode->ours_wordArray20 = (WORD *)dalloc(pNode->ours_wordCount24 * 2);
    pStream->Read(pNode->ours_wordArray20, pNode->ours_wordCount24 * 2);
    pStream->Read(&pNode->ours_childCount34, 4);

    childBytes = pNode->ours_childCount34 * 0x38;
    pNode->ours_children30 = (OursModelNode38 *)dalloc(childBytes);
    pOwner->ours_allocatedBytes10 += childBytes;
    memset(pNode->ours_children30, 0, childBytes);
    for (i = 0; i < pNode->ours_childCount34; ++i)
        model_LoadNode(pModel, &pNode->ours_children30[i], pStream);
}

// BINARY_GUIDED ordinary-source fragment for Client.exe model animation helpers.
// Native source ownership remains unresolved. The function-local views below
// are OURS and describe measured Blood II offsets, not recovered declarations.
// Seed ancestry: AVP2-Reconstructed src/model/model_load.cpp at pinned commit
// 589e337b99e89de37529e1d7cc41999ea90f3528 (AnimNode::Load shape only).
// AVP2 v9-v12 CMoArray layouts and its 0x30 AnimNode / 0x14 AnimKeyFrame
// records do not apply to this Blood II v6 loader. Blood II tracker evidence
// independently establishes the 0x2c AnimKeyFrame payload layout.
// Candidate Server cross-image mappings from inventory are low confidence:
// Client 0x36d60 -> Server 0x1424d; 0x36f60 -> 0x14417; 0x37220 -> 0x1462f.
#include <math.h>
#include <string.h>
#include "bdefs.h"
#include "dstream.h"

struct AnimTracker_t;
struct ModelAnimKeyFrameView;

extern void *dalloc(unsigned long);
extern void dfree(void *);
extern char *model_AddToStringList(Model *, char *);
extern void model_TermAnimationRecord(ModelAnim_t *); // Client 0x38a70; OURS helper identity.
extern int model_NotifyModelRemoval_OURS(void *, void *, void *); // Client 0x41850; original name unknown.
struct ModelCleanupView;
extern void model_ReleaseNestedStorage(ModelCleanupView *); // Existing helper for Client 0x373a0.
extern unsigned long g_ModelGeometryMemory;           // OURS label for Client data 0x490e60.
extern unsigned long g_ModelAnimationMemory;          // OURS label for Client data 0x490e64.

// KeyFrame2c view: field offsets agree with AnimKeyFrame in animtracker.cpp.
// Raw +4..+1b payload meaning is not established by this loader.
typedef void (*ModelAnimKeyCallbackView)(AnimTracker_t *, ModelAnimKeyFrameView *);
struct ModelAnimKeyFrameView {
    unsigned long ours_time00;
    unsigned char ours_payload04[0x18];
    char *ours_string1c;
    unsigned char ours_type20;
    unsigned char ours_padding21[3];
    ModelAnimKeyCallbackView ours_callback24;
    void *ours_user28;
};
typedef char ModelAnimKeyFrameView_must_be_2c[(sizeof(ModelAnimKeyFrameView) == 0x2c) ? 1 : -1];

// Measured ModelNode38 fields used by these helpers. Names/types beyond the
// pointer/count/stride accesses are descriptive OURS.
struct ModelNodeAnimationView {
    char ours_pad00[0x20];
    void *ours_storage20;
    unsigned long ours_word24;
    char ours_pad28[8];
    ModelNodeAnimationView *ours_children30;
    unsigned long ours_childCount34;
};
typedef char ModelNodeAnimationView_must_be_38[(sizeof(ModelNodeAnimationView) == 0x38) ? 1 : -1];

// Measured AnimNode34 fields. +0 links to the source ModelNode, +4 to its
// owning ModelAnim; +8 and +28 are separately allocated stream data; +2c is
// the parent animation node; +30 is the child AnimNode array.
struct AnimNodeAnimationView {
    ModelNodeAnimationView *ours_modelNode00;
    struct ModelLoadAnimationView *ours_animation04;
    void *ours_vertexData08;
    unsigned long ours_unknown0c;
    float ours_vector10[3];
    float ours_vector1c[3];
    void *ours_keyData28;
    AnimNodeAnimationView *ours_parent2c;
    AnimNodeAnimationView *ours_children30;
};
typedef char AnimNodeAnimationView_must_be_34[(sizeof(AnimNodeAnimationView) == 0x34) ? 1 : -1];

typedef struct ModelStringNodeCleanupView {
    struct ModelStringNodeCleanupView *ours_next00;
    char ours_string04[1];
} ModelStringNodeCleanupView;

static inline float model_VectorLengthSquared_OURS(const float *v)
{
    return v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
}

static inline float model_MaxNativeCompare_OURS(float a, float b)
{
    // Native FCOM branches select b for a<b, a==b, and unordered; this form
    // preserves that choice for unordered float inputs as well.
    return (a > b) ? a : b;
}

static void model_LoadAnimNode_36f60(Model *pModel,
                                     ModelLoadAnimationView *pAnimation,
                                     AnimNodeAnimationView *pNode,
                                     AnimNodeAnimationView *pParent,
                                     ModelNodeAnimationView *pModelNode,
                                     DStream *pStream)
{
    unsigned long i, keyBytes, vertexBytes, childCount;
    ModelLoadView *modelView = (ModelLoadView *)pModel;
    ModelNodeAnimationView *modelChildren;
    AnimNodeAnimationView *animChildren;

    pNode->ours_animation04 = pAnimation;
    pNode->ours_modelNode00 = pModelNode;
    pNode->ours_parent2c = pParent;

    // Native alloc/read order: keycount*source-word(+0x24)*12 bytes at +8,
    // then two 12-byte vectors at +10 and +1c. DStream results are ignored.
    vertexBytes = pModelNode->ours_word24 * pAnimation->ours_keyCount38 * 12;
    pNode->ours_vertexData08 = dalloc(vertexBytes);
    pStream->Read(pNode->ours_vertexData08, vertexBytes);
    pStream->Read(pNode->ours_vector10, 12);
    pStream->Read(pNode->ours_vector1c, 12);

    // The native allocation counter charges one AnimNode34 and one 0x1c
    // per-key record for every visited animation node. The +8 data block is
    // not included in this observed counter update.
    modelView->ours_animationMemory14 += 0x34;
    keyBytes = pAnimation->ours_keyCount38 * 0x1c;
    modelView->ours_animationMemory14 += keyBytes;
    if (pAnimation->ours_keyCount38) {
        pNode->ours_keyData28 = dalloc(keyBytes);
        memset(pNode->ours_keyData28, 0, keyBytes);
        for (i = 0; i < pAnimation->ours_keyCount38; ++i)
            pStream->Read((char *)pNode->ours_keyData28 + i * 0x1c, 0x1c);
    }

    childCount = pModelNode->ours_childCount34;
    if (childCount) {
        pNode->ours_children30 = (AnimNodeAnimationView *)dalloc(childCount * 0x34);
        modelChildren = pModelNode->ours_children30;
        animChildren = pNode->ours_children30;
        for (i = 0; i < childCount; ++i) {
            model_LoadAnimNode_36f60(pModel, pAnimation,
                (AnimNodeAnimationView *)((char *)animChildren + i * 0x34),
                pNode,
                (ModelNodeAnimationView *)((char *)modelChildren + i * 0x38),
                pStream);
        }
    }
}

// Client.exe 0x36d60 (498 bytes), called as (Model*, ModelAnim*, DStream*).
// No return/failure branch exists here; the outer loader checks ErrorStatus.
void model_LoadAnimation(Model *pModel, void *pRecord, DStream *pStream)
{
    char name[0x1f5];
    unsigned long i, keyBytes;
    float minSquared, maxSquared, negA;
    float *derived;
    ModelLoadView *modelView = (ModelLoadView *)pModel;
    ModelLoadAnimationView *animation = (ModelLoadAnimationView *)pRecord;
    ModelAnimKeyFrameView *keys;

    pStream->ReadString(name, sizeof(name));
    animation->ours_name00 = model_AddToStringList(pModel, name);
    pStream->Read(&animation->ours_unknown04, 4);
    pStream->Read(animation->ours_min18, 12);
    pStream->Read(animation->ours_max24, 12);

    minSquared = model_VectorLengthSquared_OURS(animation->ours_min18);
    maxSquared = model_VectorLengthSquared_OURS(animation->ours_max24);
    animation->ours_radius30 = (float)sqrt((double)model_MaxNativeCompare_OURS(minSquared, maxSquared));

    pStream->Read(&animation->ours_keyCount38, 4);
    keyBytes = animation->ours_keyCount38 * 0x2c;
    animation->ours_keyFrames34 = dalloc(keyBytes);
    modelView->ours_animationMemory14 += keyBytes;
    keys = (ModelAnimKeyFrameView *)animation->ours_keyFrames34;

    for (i = 0; i < animation->ours_keyCount38; ++i) {
        pStream->Read(&keys[i].ours_time00, 4);
        pStream->Read(keys[i].ours_payload04, 12);
        pStream->Read(keys[i].ours_payload04 + 12, 12);
        pStream->ReadString(name, sizeof(name));
        keys[i].ours_string1c = model_AddToStringList(pModel, name);
        keys[i].ours_type20 = 0;
        // Native code leaves +21..+2b as returned by dalloc.
    }

    if (animation->ours_keyCount38) {
        // The observed helper derives +8/+c/+10 from the first 0x2c record.
        // These are offset labels only; their semantic field names are OURS.
        derived = animation->ours_dimensions08;
        for (i = 0; i < 3; ++i) {
            negA = -((float *)(keys[0].ours_payload04))[i];
            derived[i] = model_MaxNativeCompare_OURS(negA,
                ((float *)(keys[0].ours_payload04 + 12))[i]);
        }
    }

    // The native root call uses Model+0x48 and the embedded AnimNode at +0x40;
    // null parent is stored at AnimNode+0x2c. The first helper parameter is
    // the owning Model and is also passed unchanged by this source rendition.
    model_LoadAnimNode_36f60(pModel, animation,
        (AnimNodeAnimationView *)((char *)animation + 0x40), 0,
        (ModelNodeAnimationView *)((char *)pModel + 0x48), pStream);
}

// Client.exe 0x37220 (382 bytes). This preserves native cleanup order and
// accounting, including counter subtraction when the wrapper is cleaning a
// partially loaded model after an earlier failure.
void model_Destroy(Model *pModel)
{
    unsigned long i;
    ModelLoadView *p = (ModelLoadView *)pModel;
    ModelStringNodeCleanupView *stringNode, *nextStringNode;

    (void)model_NotifyModelRemoval_OURS((char *)pModel + 0x34, 0, 0);
    for (i = 0; i < p->ours_animationCountf8; ++i)
        model_TermAnimationRecord((ModelAnim_t *)&p->ours_animationsf4[i]);
    model_ReleaseNestedStorage((ModelCleanupView *)((char *)pModel + 0x48));

    stringNode = (ModelStringNodeCleanupView *)p->ours_stringsd4;
    while (stringNode) {
        nextStringNode = stringNode->ours_next00;
        dfree(stringNode);
        stringNode = nextStringNode;
    }

    if (p->ours_animationsf4) dfree(p->ours_animationsf4);
    if (p->ours_uvsa8) dfree(p->ours_uvsa8);
    if (p->ours_workac) dfree(p->ours_workac);
    if (p->ours_vertices98) dfree(p->ours_vertices98);
    if (p->ours_nodes80) dfree(p->ours_nodes80);
    if (p->ours_flaggedNodes88) dfree(p->ours_flaggedNodes88);
    if (p->ours_trianglesa4) dfree(p->ours_trianglesa4);
    if (p->ours_matricesc8) dfree(p->ours_matricesc8);
    if (p->ours_lodsc4) dfree(p->ours_lodsc4);
    if (p->ours_stripse4) dfree(p->ours_stripse4);
    if (p->ours_stripLengthsdc) dfree(p->ours_stripLengthsdc);
    if (p->ours_stripTrianglesec) dfree(p->ours_stripTrianglesec);

    // Client globals 0x490e60/0x490e64 are decremented before freeing Model.
    // On failed loads they may not have been incremented yet; this native
    // underflow behavior is retained as observed.
    g_ModelGeometryMemory -= p->ours_geometryMemory10;
    g_ModelAnimationMemory -= p->ours_animationMemory14;
    dfree(pModel);
}


// OURS complete shapes used by native transform accesses; other fields remain opaque.
struct ours_ModelNode38 {
 char ours_unknown00[0x2e]; unsigned char ours_flags_2e, ours_unknown2f;
 ours_ModelNode38 *ours_children; unsigned long ours_child_count_34;
};
struct ours_AnimKeyFrame1c { float ours_translation[3]; float ours_quaternion[4]; };
struct ours_AnimNode34 {
 ours_ModelNode38 *ours_model_node; void *ours_animation04, *ours_vertexData08;
 unsigned long ours_unknown0c; DVector ours_node_scale, ours_node_translation;
 ours_AnimKeyFrame1c *ours_keyframes; ours_AnimNode34 *ours_parent2c, *ours_children;
};
typedef char ModelLoadView_size_fc[(sizeof(ModelLoadView)==0xfc)?1:-1];
typedef char ModelLoadAnimationView_size_74[(sizeof(ModelLoadAnimationView)==0x74)?1:-1];
typedef char ours_AnimNode34_size_34[(sizeof(ours_AnimNode34)==0x34)?1:-1];
typedef char ours_ModelNode38_size_38[(sizeof(ours_ModelNode38)==0x38)?1:-1];
// OURS counter names; native defining TU uncertain, loader owns updates in both images.
unsigned long g_ModelGeometryMemory=0, g_ModelAnimationMemory=0;

// OURS: private offset views for the Client.exe 0x36730 / 0x36070 geometry
// routines. The comments describe only directly observed byte fields; these
// are not recovered original declarations.
struct ModelGeometryTablesViewOURS {
    char ours_pad00[0x98];
    unsigned char *ours_vertexRecords98;
    unsigned long ours_count9c;
    unsigned long ours_triangleCounta0;
    unsigned short *ours_triangleIndicesa4;
    unsigned char *ours_sourcePairsa8;
    unsigned char *ours_triangleWorkac;
    char ours_padb0[0x18];
    float *ours_matricesc8;
    char ours_padcc[0x28];
    unsigned char *ours_animationsf4;
};

// OURS: shared state at the observed Client.exe global offsets 0x490e90,
// 0x490e94, and 0x490ea0. The owning source unit remains unresolved.
unsigned long g_ModelTransformFrameA_OURS;
unsigned long g_ModelTransformFrameB_OURS;
float g_ModelTransformFraction_OURS;

// OURS: boundary to the unresolved 0x37940 recursive transform routine. The
// callee name and native declaration are not established by symbols.
struct ours_AnimNode34;
extern DMatrix *ours_InterpolateAnimNodesRecursive(
    ours_AnimNode34 *pAnimA40, ours_AnimNode34 *pAnimB40,
    DMatrix *pParentMatrix, DMatrix *pOutputCursor);

// OURS: ordinary-source rendering of the seven-argument wrapper at Client.exe
// 0x37870. Its first Model pointer is not read by the observed body. The two
// animation-record pointers, frame values, fraction and matrix destination are
// passed through as observed; +0x40 is a function-local offset, not a class
// declaration claim.
DMatrix *model_MakeTransforms(Model *pModel, void *pAnimA, void *pAnimB,
                              unsigned long frameA, unsigned long frameB,
                              float fraction, DMatrix *pOutputMatrices)
{
    DMatrix identity;
    unsigned long i;
    for (i = 0; i < 16; ++i)
        ((float *)&identity)[i] = 0.0f;
    identity.m[0][0] = 1.0f;
    identity.m[1][1] = 1.0f;
    identity.m[2][2] = 1.0f;
    identity.m[3][3] = 1.0f;

    g_ModelTransformFrameA_OURS = frameA;
    g_ModelTransformFrameB_OURS = frameB;
    g_ModelTransformFraction_OURS = fraction;

    return ours_InterpolateAnimNodesRecursive(
        (ours_AnimNode34 *)((unsigned char *)pAnimA + 0x40),
        (ours_AnimNode34 *)((unsigned char *)pAnimB + 0x40),
        &identity, pOutputMatrices);
}

// OURS: per-triangle vertex/coordinate table builder for Client.exe 0x36730.
// The source/keyframe names and meanings remain uncertain. Native evidence
// establishes 0x74-byte animation records, +0x34 keyframe data, 0x2c-byte
// selected records, 0x1c-byte vertex records, 0x40-byte matrices, three
// 16-bit indices per 10-byte triangle row, and six 32-bit outputs per row.
void model_GenerateGeometry(Model *pModel, unsigned long animationIndex,
                            unsigned long frameIndex)
{
    ModelGeometryTablesViewOURS *p = (ModelGeometryTablesViewOURS *)pModel;
    unsigned char *pAnimation;
    unsigned char *pKeyframe;
    unsigned char *pTriangleIndices;
    unsigned char *pVertexRecords;
    unsigned char *pMatrixBase;
    float *pOutput;
    unsigned long triangleCount;
    unsigned long triangle;

    pAnimation = (unsigned char *)p->ours_animationsf4 + animationIndex * 0x74;
    pKeyframe = *(unsigned char **)(pAnimation + 0x34) + frameIndex * 0x2c;
    model_MakeTransforms(pModel, pAnimation, pAnimation,
                         frameIndex, frameIndex, 0.0f, (DMatrix *)p->ours_matricesc8);

    pTriangleIndices = (unsigned char *)p->ours_triangleIndicesa4;
    pVertexRecords = p->ours_vertexRecords98;
    pMatrixBase = (unsigned char *)p->ours_matricesc8;
    pOutput = (float *)p->ours_triangleWorkac;
    triangleCount = p->ours_triangleCounta0;

    for (triangle = 0; triangle < triangleCount; ++triangle) {
        float point[3][3];
        unsigned long corner;
        unsigned char *pIndexRow = pTriangleIndices + triangle * 10;

        for (corner = 0; corner < 3; ++corner) {
            unsigned short vertexIndex =
                *(unsigned short *)(pIndexRow + corner * 2);
            unsigned char *pVertex = pVertexRecords + vertexIndex * 0x1c;
            unsigned char matrixIndex = pVertex[0x17];
            float *matrix = (float *)(pMatrixBase + matrixIndex * 0x40);
            float *v = (float *)pVertex;

            point[corner][0] = matrix[0] * v[0] + matrix[1] * v[1] +
                               matrix[2] * v[2] + matrix[3];
            point[corner][1] = matrix[4] * v[0] + matrix[5] * v[1] +
                               matrix[6] * v[2] + matrix[7];
            point[corner][2] = matrix[8] * v[0] + matrix[9] * v[1] +
                               matrix[10] * v[2] + matrix[11];
        }

        // OURS: the observed sign test is the signed XY area of the three
        // transformed points. Its downstream use is kept unnamed.
        {
            float area = (point[1][0] - point[0][0]) *
                         (point[2][1] - point[0][1]) -
                         (point[1][1] - point[0][1]) *
                         (point[2][0] - point[0][0]);
            unsigned long positiveArea = area > 0.0f;

            for (corner = 0; corner < 3; ++corner) {
                float first = (point[corner][0] - *(float *)(pKeyframe + 4)) /
                    (*(float *)(pKeyframe + 0x10) - *(float *)(pKeyframe + 4));
                float second = (point[corner][1] - *(float *)(pKeyframe + 8)) /
                    (*(float *)(pKeyframe + 0x14) - *(float *)(pKeyframe + 8));
                float encodedFirst = first * 0.5f;
                long firstInteger, secondInteger;
                unsigned long firstByte, secondByte;

                if (!positiveArea)
                    encodedFirst += 0.5f;
                encodedFirst *= 255.0f;
                firstInteger = (long)encodedFirst;
                secondInteger = (long)(second * 255.0f);
                firstByte = (unsigned long)firstInteger & 0xffUL;
                secondByte = (unsigned long)secondInteger & 0xffUL;

                pOutput[triangle * 6 + corner * 2] = (float)firstByte;
                pOutput[triangle * 6 + corner * 2 + 1] = (float)secondByte;
            }
        }
    }
}

// OURS: postprocesses the model's 0x1c-byte vertex records for Client.exe
// 0x36070. It copies three 8-byte source pairs per 10-byte triangle row into
// vertex offsets +0x0c/+0x10, then resolves the remaining records through the
// two 16-bit indices at each record's +0x18/+0x1a. Field meanings stay local.
void model_FinishGeometry(Model *pModel)
{
    unsigned char *p = (unsigned char *)pModel;
    unsigned long triangleCount = *(unsigned long *)(p + 0xa0);
    unsigned short *pIndices = *(unsigned short **)(p + 0xa4);
    unsigned char *pSourcePairs = *(unsigned char **)(p + 0xa8);
    unsigned char *pVertices = *(unsigned char **)(p + 0x98);
    unsigned long triangle;

    for (triangle = 0; triangle < triangleCount; ++triangle) {
        unsigned long corner;
        unsigned char *pIndexRow = (unsigned char *)pIndices + triangle * 10;
        for (corner = 0; corner < 3; ++corner) {
            unsigned short index = *(unsigned short *)(pIndexRow + corner * 2);
            unsigned char *pVertex = pVertices + index * 0x1c;
            *(float *)(pVertex + 0x0c) = *(float *)pSourcePairs;
            *(float *)(pVertex + 0x10) = *(float *)(pSourcePairs + 4);
            pSourcePairs += 8;
        }
    }

    {
        unsigned long index = *(unsigned long *)(p + 0x9c);
        unsigned long limit = *(unsigned long *)(p + 0x94);
        while (index < limit) {
            unsigned char *pVertex = pVertices + index * 0x1c;
            unsigned short firstIndex = *(unsigned short *)(pVertex + 0x18);
            unsigned char *pFirst = pVertices + firstIndex * 0x1c;
            *(float *)(pVertex + 0x0c) = *(float *)(pFirst + 0x0c);
            *(float *)(pVertex + 0x10) = *(float *)(pFirst + 0x10);
            ++index;
        }
    }
}

// OURS: all-node pointer-table fill for the 0x38-byte ModelNode view reached
// from Model+0x48. This is distinct from the strict 0x34-byte helper views.
void model_FillAllNodes(ModelFlaggedNodeOwnerView *owner,
                        ModelFlaggedNodeView *node, unsigned long *index)
{
    unsigned long i;
    unsigned long current = *index;
    *(unsigned short *)((unsigned char *)node + 0x2c) = (unsigned short)current;
    ((ModelFlaggedNodeView **)owner->ours_all_nodes80)[current] = node;
    *index = current + 1;

    i = 0;
    if (node->ours_child_count34 != 0) {
        do {
            ModelFlaggedNodeView *child = (ModelFlaggedNodeView *)
                ((unsigned char *)node->ours_children30 + i * 0x38);
            model_FillAllNodes(owner, child, index);
            ++i;
        } while (i < node->ours_child_count34);
    }
}

// OURS: creates the 0x38-byte ModelNode pointer table at Model+0x80.
// 0x37510 counts all nodes when its flagsOnly argument is zero; 0x37560 fills
// this table and stores each traversal index at node+0x2c.
void model_BuildAllNodeArray(Model *pModel)
{
    ModelFlaggedNodeOwnerView *owner = (ModelFlaggedNodeOwnerView *)pModel;
    unsigned long size;
    unsigned long index;

    if (owner->ours_all_nodes80) {
        dfree(owner->ours_all_nodes80);
        owner->ours_all_nodes80 = 0;
    }
    owner->ours_all_node_count84 =
        model_CountFlaggedNodes(&owner->ours_root48, 0);
    size = owner->ours_all_node_count84 * 4;
    owner->ours_all_nodes80 = dalloc(size);
    owner->ours_allocation10 += size;
    index = 0;
    model_FillAllNodes(owner, &owner->ours_root48, &index);
    *(unsigned long *)((unsigned char *)pModel + 0x90) =
        owner->ours_all_node_count84 >> 2;
    if (owner->ours_all_node_count84 & 3)
        ++*(unsigned long *)((unsigned char *)pModel + 0x90);
}

#include "quat_lt1.h"
// LT1 API-generation view: genuine Shogo ELF symbol
// quat_ConvertToMatrix__FR11DRotation_tR7DMatrix supplies this overload.
// NOLF-derived canonical quaternion algorithm retained, with released LT1 types.
// The distinct native model helper is Server14e40; float-array geometry helper8532
// retains its own binding. This is a source/ABI hypothesis, not a placement trick.
__inline void quat_ConvertToMatrix(DRotation &rotation, DMatrix &matrix)
{
	float *pQuat = (float *)&rotation;
	float (*mat)[4] = matrix.m;
	float s, xs, ys, zs, wx, wy, wz, xx, xy, xz, yy, yz, zz;

	// get the values for matrix calcuation...
	s = 2.0f / ((pQuat[0] * pQuat[0]) + (pQuat[1] * pQuat[1]) + 
		(pQuat[2] * pQuat[2]) + (pQuat[3] * pQuat[3]));

	xs = pQuat[0] * s;
	ys = pQuat[1] * s;
	zs = pQuat[2] * s;

	wx = pQuat[3] * xs;
	wy = pQuat[3] * ys;
	wz = pQuat[3] * zs;

	xx = pQuat[0] * xs;
	xy = pQuat[0] * ys;
	xz = pQuat[0] * zs;

	yy = pQuat[1] * ys;
	yz = pQuat[1] * zs;

	zz = pQuat[2] * zs;

	// Fill in matrix
	mat[0][0] = 1.0f - (yy + zz);
	mat[0][1] = xy - wz;
	mat[0][2] = xz + wy;
	
	mat[1][0] = xy + wz;
	mat[1][1] = 1.0f - (xx + zz);
	mat[1][2] = yz - wx;

	mat[2][0] = xz - wy;
	mat[2][1] = yz + wx;
	mat[2][2] = 1.0f - (xx + yy);

	mat[0][3] = mat[1][3] = mat[2][3] = mat[3][0] = mat[3][1] = mat[3][2] = 0.0f;
	mat[3][3] = 1.0f;
}
// Private ordinary-source fragment for Client.exe 0x37940 / Server.dll 0x14baf.
// Provenance: BINARY_DECOMPILED, guided by the pinned AVP2 transformmaker sibling.
// All `ours_` type, function, global, and member spellings below are invented labels.
// This fragment expects DVector.h, matrix_ops.h, and quat_lt1.h from the existing tree.

// Include the lead-owned common model-layout header before this fragment. Its
// invented views must keep these measured offsets (unclassified slots stay pad):
//   ours_AnimKeyFrame1c: translation +0x00 (3 floats), quaternion +0x0c (4 floats), stride 0x1c.
//   ours_AnimNode34: ModelNode* +0, DVector scale +0x10, DVector translation +0x1c,
//       keyframe pointer +0x28, parent pointer +0x2c, child-array pointer +0x30, stride 0x34.
//   ours_ModelNode38: flags +0x2e, child pointer +0x30, child count +0x34, stride 0x38.
// These `ours_` spellings and declarations are not asserted original class names.

extern unsigned long g_ModelTransformFrameA_OURS; // Client global 0x490e90; Server 0x4efd8
extern unsigned long g_ModelTransformFrameB_OURS; // Client global 0x490e94; Server 0x4efdc
extern float g_ModelTransformFraction_OURS;      // Client global 0x490ea0; Server 0x4efe8

DMatrix *ours_InterpolateAnimNodesRecursive(
    ours_AnimNode34 *ours_node_a,
    ours_AnimNode34 *ours_node_b,
    DMatrix *ours_parent_matrix,
    DMatrix *ours_output_cursor)
{
    // Client's two lazy local DVector objects are evidenced by the CRT callback
    // registrations at 0x37940 and their one-byte `ret` callbacks at 0x382d0/2e0.
    // The released _CVector<float> default constructor is empty; every component
    // is assigned before use below. Do not hand-code the compiler's lifetime path.
    static DVector ours_interpolated_node_scale;       // Client 0x490e80..0x490e88
    static DVector ours_interpolated_node_translation; // Client 0x490ea8..0x490eb0

    // Client stores these scratch values in static data (quat 0x490eb8, matrix
    // copy 0x490ec8); Server counterparts are 0x4f000 and 0x4f010.
    static DRotation ours_interpolated_rotation;
    static DMatrix ours_saved_current_matrix;

    ours_AnimKeyFrame1c *ours_key_a = ours_node_a->ours_keyframes + g_ModelTransformFrameA_OURS;
    ours_AnimKeyFrame1c *ours_key_b = ours_node_b->ours_keyframes + g_ModelTransformFrameB_OURS;
    DMatrix ours_local_matrix;

    quat_Slerp((float *)&ours_interpolated_rotation,
               ours_key_a->ours_quaternion,
               ours_key_b->ours_quaternion,
               g_ModelTransformFraction_OURS);
    quat_ConvertToMatrix(ours_interpolated_rotation, ours_local_matrix);

    ours_local_matrix.m[0][3] = ours_key_a->ours_translation[0] +
        (ours_key_b->ours_translation[0] - ours_key_a->ours_translation[0]) * g_ModelTransformFraction_OURS;
    ours_local_matrix.m[1][3] = ours_key_a->ours_translation[1] +
        (ours_key_b->ours_translation[1] - ours_key_a->ours_translation[1]) * g_ModelTransformFraction_OURS;
    ours_local_matrix.m[2][3] = ours_key_a->ours_translation[2] +
        (ours_key_b->ours_translation[2] - ours_key_a->ours_translation[2]) * g_ModelTransformFraction_OURS;

    // This is parent * local. Client expands this matrix product in the body;
    // Server 0x14baf calls its MatMul counterpart (Server RVA 0x8670).
    MatMul(ours_output_cursor, ours_parent_matrix, &ours_local_matrix);

    // Advance one 64-byte DMatrix, then let each child consume its full subtree.
    DMatrix *ours_next_output = ours_output_cursor + 1;
    ours_ModelNode38 *ours_model_node = ours_node_a->ours_model_node;
    unsigned int ours_child_index;
    for (ours_child_index = 0;
         ours_child_index < ours_model_node->ours_child_count_34;
         ++ours_child_index)
    {
        ours_next_output = ours_InterpolateAnimNodesRecursive(
            ours_node_a->ours_children + ours_child_index,
            ours_node_b->ours_children + ours_child_index,
            ours_output_cursor,
            ours_next_output);
    }

    // The native post-order branch is after all children. Bit 2 is observed;
    // its original semantic flag name is unresolved. It composes the interpolated
    // AnimNode +0x10 scale and +0x1c translation onto this node's output matrix.
    if (ours_model_node->ours_flags_2e & 4)
    {
        DMatrix ours_scale_translation;

        ours_interpolated_node_scale.x = ours_node_a->ours_node_scale.x +
            (ours_node_b->ours_node_scale.x - ours_node_a->ours_node_scale.x) * g_ModelTransformFraction_OURS;
        ours_interpolated_node_scale.y = ours_node_a->ours_node_scale.y +
            (ours_node_b->ours_node_scale.y - ours_node_a->ours_node_scale.y) * g_ModelTransformFraction_OURS;
        ours_interpolated_node_scale.z = ours_node_a->ours_node_scale.z +
            (ours_node_b->ours_node_scale.z - ours_node_a->ours_node_scale.z) * g_ModelTransformFraction_OURS;

        ours_interpolated_node_translation.x = ours_node_a->ours_node_translation.x +
            (ours_node_b->ours_node_translation.x - ours_node_a->ours_node_translation.x) * g_ModelTransformFraction_OURS;
        ours_interpolated_node_translation.y = ours_node_a->ours_node_translation.y +
            (ours_node_b->ours_node_translation.y - ours_node_a->ours_node_translation.y) * g_ModelTransformFraction_OURS;
        ours_interpolated_node_translation.z = ours_node_a->ours_node_translation.z +
            (ours_node_b->ours_node_translation.z - ours_node_a->ours_node_translation.z) * g_ModelTransformFraction_OURS;

        Mat_Identity(&ours_scale_translation);
        ours_scale_translation.m[0][0] = ours_interpolated_node_scale.x;
        ours_scale_translation.m[1][1] = ours_interpolated_node_scale.y;
        ours_scale_translation.m[2][2] = ours_interpolated_node_scale.z;
        ours_scale_translation.m[0][3] = ours_interpolated_node_translation.x;
        ours_scale_translation.m[1][3] = ours_interpolated_node_translation.y;
        ours_scale_translation.m[2][3] = ours_interpolated_node_translation.z;

        // MatMul's destination aliases its first input in the target call. The
        // native code copies the current matrix to static storage before multiplying.
        ours_saved_current_matrix = *ours_output_cursor;
        MatMul(ours_output_cursor, &ours_saved_current_matrix, &ours_scale_translation);
    }

    return ours_next_output;
}

typedef ModelAnim_t ModelAnim;
// BINARY_GUIDED ordinary-source candidate for Client.exe 0x382f0 / Server.dll
// 0x14f57. All record/field/helper names introduced here are OURS. The body is
// reconstructed from the static disassemblies; no oracle compile/search was run.
#include <string.h>
#include "bdefs.h"
#include "server_de.h"
#include "matrix_ops.h"
#include "quat_lt1.h"

struct OursNodeTransformFrame1c
{
    float ours_position[3];
    float ours_rotation[4];
};

struct OursNodeTransformAnimNode34
{
    void *ours_modelNode00;
    unsigned char ours_unknown04[0x24];
    OursNodeTransformFrame1c *ours_frames28;
    OursNodeTransformAnimNode34 *ours_parent2c;
    unsigned char ours_unknown30[4];
};

struct OursNodeTransformAnimTableView
{
    unsigned char ours_unknown00[0x3c];
    OursNodeTransformAnimNode34 **ours_nodes3c;
};

struct OursNodeTransformModelNodeView
{
    unsigned char ours_unknown00[0x2e];
    unsigned char ours_flags2e;
};

typedef char OursNodeTransformFrameSize[(sizeof(OursNodeTransformFrame1c) == 0x1c) ? 1 : -1];
typedef char OursNodeTransformAnimNodeSize[(sizeof(OursNodeTransformAnimNode34) == 0x34) ? 1 : -1];

extern unsigned long g_ModelTransformFrameA_OURS;
extern unsigned long g_ModelTransformFrameB_OURS;
extern float g_ModelTransformFraction_OURS;

// The original Shogo-supported declaration is void with these nine arguments.
// pModel is not read in either B2.1 image body.
void model_GetNodeTransform(Model *pModel, ModelAnim *pAnimA, ModelAnim *pAnimB,
                            DDWORD frameA, DDWORD frameB, float fraction,
                            DDWORD nodeIndex, DMatrix *pInstanceMatrix,
                            DMatrix *pOutputMatrix)
{
    OursNodeTransformAnimTableView *tableA;
    OursNodeTransformAnimTableView *tableB;
    OursNodeTransformAnimNode34 *nodeA;
    OursNodeTransformAnimNode34 *nodeB;
    OursNodeTransformModelNodeView *modelNodeA;
    DMatrix accumulated;

    (void)pModel;
    g_ModelTransformFrameA_OURS = frameA;
    g_ModelTransformFrameB_OURS = frameB;
    g_ModelTransformFraction_OURS = fraction;

    tableA = (OursNodeTransformAnimTableView *)pAnimA;
    tableB = (OursNodeTransformAnimTableView *)pAnimB;
    nodeA = tableA->ours_nodes3c[nodeIndex];
    nodeB = tableB->ours_nodes3c[nodeIndex];
    modelNodeA = (OursNodeTransformModelNodeView *)nodeA->ours_modelNode00;

    if (modelNodeA->ours_flags2e & 4)
    {
        float *affine = (float *)((unsigned char *)nodeB + 0x10);
        memset(&accumulated, 0, sizeof(accumulated));
        accumulated.m[0][0] = affine[0];
        accumulated.m[1][1] = affine[1];
        accumulated.m[2][2] = affine[2];
        accumulated.m[0][3] = affine[3];
        accumulated.m[1][3] = affine[4];
        accumulated.m[2][3] = affine[5];
        accumulated.m[3][3] = 1.0f;
    }
    else
    {
        Mat_Identity(&accumulated);
    }

    while (nodeA && nodeB)
    {
        OursNodeTransformModelNodeView *currentModelNodeA =
            (OursNodeTransformModelNodeView *)nodeA->ours_modelNode00;
        OursNodeTransformFrame1c *keyA;
        OursNodeTransformFrame1c *keyB;
        DRotation rotation;
        DMatrix pose;
        DMatrix composed;

        if ((currentModelNodeA->ours_flags2e & 4) && nodeA != nodeB)
        {
            keyA = nodeA->ours_frames28 + g_ModelTransformFrameA_OURS;
            keyB = keyA;
        }
        else
        {
            keyA = nodeA->ours_frames28 + g_ModelTransformFrameA_OURS;
            keyB = nodeB->ours_frames28 + g_ModelTransformFrameB_OURS;
        }

        quat_Slerp((float *)&rotation, keyA->ours_rotation, keyB->ours_rotation,
                   g_ModelTransformFraction_OURS);
        quat_ConvertToMatrix(rotation, pose);
        pose.m[0][3] = keyA->ours_position[0] +
            (keyB->ours_position[0] - keyA->ours_position[0]) *
            g_ModelTransformFraction_OURS;
        pose.m[1][3] = keyA->ours_position[1] +
            (keyB->ours_position[1] - keyA->ours_position[1]) *
            g_ModelTransformFraction_OURS;
        pose.m[2][3] = keyA->ours_position[2] +
            (keyB->ours_position[2] - keyA->ours_position[2]) *
            g_ModelTransformFraction_OURS;

        MatMul(&composed, &pose, &accumulated);
        accumulated = composed;
        nodeA = nodeA->ours_parent2c;
        nodeB = nodeB->ours_parent2c;
    }

    MatMul(pOutputMatrix, pInstanceMatrix, &accumulated);
}


void model_LoadGeometry(Model *, DStream *);
void model_LoadNode(Model *, OursModelNode38 *, DStream *);
void model_LoadAnimation(Model *, void *, DStream *);
void model_BuildAllNodeArray(Model *);
void model_GenerateGeometry(Model *, unsigned long, unsigned long);
void model_FinishGeometry(Model *);
void model_Destroy(Model *);

// Shogo-supported native name/signature. Header magic/sections come from the
// Blood II v6 stream; AVP2 v9-v12 provides ancestry only, not format substitution.
int model_InternalLoad(Model *pModel, DStream *pStream)
{
    char header[100], command[500];
    unsigned long i, size;
    unsigned short triangleIndex;
    ModelLoadView *p = (ModelLoadView *)pModel;
    ModelLoadAnimationView *anim;
    float minSquared, maxSquared;
    if (!model_SeekToSection(pStream, "Header")) return 0;
    pStream->ReadString(header, sizeof(header));
    if (strcmp(header, "MonolithExport Model File v6")) return 0;
    pStream->ReadString(command, sizeof(command));
    p->ours_commandsd0 = model_AddToStringList(pModel, command);
    model_ParseCommandString(pModel);
    if (!model_SeekToSection(pStream, "Geometry")) return 0;
    pStream->Read(p->ours_min18, 12);
    pStream->Read(p->ours_max24, 12);
    model_LoadGeometry(pModel, pStream);
    if (!model_SeekToSection(pStream, "Nodes")) return 0;
    model_LoadNode(pModel, (OursModelNode38 *)p->ours_root48, pStream);
    model_BuildAllNodeArray(pModel);
    model_BuildFlaggedNodeArray((ModelFlaggedNodeOwnerView *)pModel);
    model_ResizeAnimArrayStorage((ModelAnimArrayStorageView *)pModel);
    if (!model_SeekToSection(pStream, "Animation")) return 0;
    *pStream >> p->ours_animationCountf8;
    size = p->ours_animationCountf8 * sizeof(ModelLoadAnimationView);
    p->ours_animationsf4 = (ModelLoadAnimationView *)dalloc(size);
    memset(p->ours_animationsf4, 0, size);
    p->ours_animationMemory14 += size;
    for (i=0; i < p->ours_animationCountf8; ++i) {
        anim = &p->ours_animationsf4[i];
        model_LoadAnimation(pModel, anim, pStream);
        model_BuildNodePointerArray((ModelNodeArrayCountView *)pModel,
                                  (ModelNodeArrayOwnerView *)anim);
        model_BuildAnimNodeTable((ModelAnimNodeOwnerView *)pModel,
                                (ModelAnimNodeTableView *)anim);
    }
    size = p->ours_triangleCounta0 * 24;
    p->ours_workac = dalloc(size);
    p->ours_geometryMemory10 += size;
    model_GenerateGeometry(pModel, 0, 0);
    p->ours_min18[0] = p->ours_min18[1] = p->ours_min18[2] = 200.0f;
    p->ours_max24[0] = p->ours_max24[1] = p->ours_max24[2] = -200.0f;
    for (i=0; i < p->ours_animationCountf8; ++i) {
        anim = &p->ours_animationsf4[i];
        p->ours_min18[0] = DMIN(p->ours_min18[0], anim->ours_min18[0]);
        p->ours_min18[1] = DMIN(p->ours_min18[1], anim->ours_min18[1]);
        p->ours_min18[2] = DMIN(p->ours_min18[2], anim->ours_min18[2]);
        p->ours_max24[0] = DMAX(p->ours_max24[0], anim->ours_max24[0]);
        p->ours_max24[1] = DMAX(p->ours_max24[1], anim->ours_max24[1]);
        p->ours_max24[2] = DMAX(p->ours_max24[2], anim->ours_max24[2]);
    }
    minSquared = p->ours_min18[0]*p->ours_min18[0] + p->ours_min18[1]*p->ours_min18[1] + p->ours_min18[2]*p->ours_min18[2];
    maxSquared = p->ours_max24[0]*p->ours_max24[0] + p->ours_max24[1]*p->ours_max24[1] + p->ours_max24[2]*p->ours_max24[2];
    p->ours_radius30 = (float)sqrt(DMAX(minSquared, maxSquared));
    if (model_SeekToSection(pStream, "AnimDims")) {
        for (i=0; i < p->ours_animationCountf8; ++i)
            pStream->Read(p->ours_animationsf4[i].ours_dimensions08, 12);
    }
    if (model_SeekToSection(pStream, "TriStrips")) {
        *pStream >> p->ours_stripIndexCounte8;
        size = p->ours_stripIndexCounte8 * 2;
        p->ours_stripse4 = (unsigned short *)dalloc(size);
        pStream->Read(p->ours_stripse4, size);
        *pStream >> p->ours_stripCounte0;
        size = p->ours_stripCounte0 * 4;
        p->ours_stripLengthsdc = (unsigned long *)dalloc(size);
        pStream->Read(p->ours_stripLengthsdc, size);
        *pStream >> p->ours_stripTriangleCountf0;
        p->ours_stripTrianglesec = (void **)dalloc(p->ours_stripTriangleCountf0 * 4);
        for (i=0; i < p->ours_stripTriangleCountf0; ++i) {
            *pStream >> triangleIndex;
            p->ours_stripTrianglesec[i] = p->ours_trianglesa4 + triangleIndex * 5;
        }
        for (i=0; i < p->ours_baseVertexCount9c; ++i) {
            pStream->Read(p->ours_vertices98 + i*28 + 12, 4);
            pStream->Read(p->ours_vertices98 + i*28 + 16, 4);
        }
    }
    model_FinishGeometry(pModel);
    return 1;
}

// OURS public-wrapper name; native Shogo name still uncertain. Failure cleanup
// intentionally keeps the original counter subtraction even before success.
Model *model_Load(DStream *pStream)
{
    Model *pModel = (Model *)model_Construct();
    if (!model_InternalLoad(pModel, pStream)) { model_Destroy(pModel); return 0; }
    if (pStream->ErrorStatus() != 0) { model_Destroy(pModel); return 0; }
    ModelLoadView *p = (ModelLoadView *)pModel;
    g_ModelGeometryMemory += p->ours_geometryMemory10;
    g_ModelAnimationMemory += p->ours_animationMemory14;
    return pModel;
}
