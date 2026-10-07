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
