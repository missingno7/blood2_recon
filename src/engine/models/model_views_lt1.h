// RECONSTRUCTED SOURCE -- NOT original Monolith source.
// OURS: shared views for model_construct.cpp and model_ops.cpp from the LT1
// model reconstruction. Model_t and ModelAnim_t are declared by the includer.
// Reconstructed names, file boundary and include order are hypotheses.
#ifndef MODEL_VIEWS_LT1_H
#define MODEL_VIEWS_LT1_H

struct ModelNodeStorageView;

extern void model_ReleaseNodeTreeStorage(ModelNodeStorageView *);
extern BOOL cp_Parse(char *pCommand, char **pNewCommandPos, char *argBuffer,
                     char **argPointers, int *nArgs);

#include "matrix_ops.h"
// Recovered v6 loader context. Model meanings/names not supplied by symbols are OURS.
// ModelNode38 and AnimNode34 are separate native records, never one hybrid type.
#include <math.h>

struct ModelAnimKeyFrameView;
struct ModelLoadAnimationView {
    char *ours_name00;
    unsigned long ours_unknown04;
    DVector ours_dimensions08;
    void *ours_flaggedNodes14;
    DVector ours_min18, ours_max24;
    float ours_radius30;
    ModelAnimKeyFrameView *ours_keyFrames34;
    unsigned long ours_keyCount38;
    void *ours_nodes3c;
    char ours_root40[0x34];
};
struct ModelLoadView {
    char ours_unknown00[8];
    void *ours_self08;
    char *ours_filename0c;
    unsigned long ours_geometryMemory10, ours_animationMemory14;
    DVector ours_min18, ours_max24;
    float ours_radius30;
    Nexus ours_nexus34; // +0x34: released basetypes_de.h Nexus (leech head + user data)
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

extern char *model_AddToStringList(Model *pModel, char *pString); // Shogo symbol, medium confidence.

// OURS: fixed-width vertex bytes used by model geometry helper 0x36960.
// The first 12 bytes are read as a block; +0x0c..+0x13 are left untouched here.
struct OursModelVertex28
{
    float ours_positionOrVector00[3]; // +0x00..+0x0b; geometric role inferred, not named natively.
    float ours_u0c;                  // OURS: assigned by the native default-coordinate pass.
    float ours_v10;                  // OURS: assigned by the native default-coordinate pass.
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

// OURS: per-triangle vertex/coordinate table builder for Client.exe 0x36730.
// The source/keyframe names and meanings remain uncertain. Native evidence
// establishes 0x74-byte animation records, +0x34 keyframe data, 0x2c-byte
// selected records, 0x1c-byte vertex records, 0x40-byte matrices, three
// 16-bit indices per 10-byte triangle row, and six 32-bit outputs per row.
// BINARY_GUIDED function-local key bounds view. All field names are OURS.
struct OursGeometryKeyBounds2c {
    unsigned long ours_time00;
    DVector ours_min04, ours_max10;
    char ours_other1c[0x10];
};
typedef char OursGeometryKeyBoundsSize[(sizeof(OursGeometryKeyBounds2c)==0x2c)?1:-1];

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

extern void model_TermAnimationRecord(ModelAnim_t *); // Client 0x38a70; OURS helper identity.
struct ModelCleanupView;
extern void model_ReleaseNestedStorage(ModelCleanupView *); // Existing helper for Client 0x373a0.
extern unsigned long g_ModelGeometryMemory;           // OURS label for Client data 0x490e60.
extern unsigned long g_ModelAnimationMemory;          // OURS label for Client data 0x490e64.

// KeyFrame2c view: field offsets agree with AnimKeyFrame in animtracker.cpp.
// Raw +4..+1b payload meaning is not established by this loader.
typedef void (*ModelAnimKeyCallbackView)(AnimTracker_t *, ModelAnimKeyFrameView *);
struct ModelAnimKeyFrameView {
    unsigned long ours_time00;
    DVector ours_min04, ours_max10; // OURS bound names; authentic twelve-byte vector API.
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

// OURS: shared operations declaration used by the loader.
DMatrix *model_MakeTransforms(Model *pModel, void *pAnimA, void *pAnimB,
                              unsigned long frameA, unsigned long frameB,
                              float fraction, DMatrix *pOutputMatrices);

void *model_Construct();
void model_Destroy(Model *pModel);

#endif // MODEL_VIEWS_LT1_H
