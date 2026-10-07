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
