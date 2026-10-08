from pathlib import Path
import json,hashlib
r=Path.cwd();d=r/'candidates/region-lead-7';h='recon/engine/DE/Shared/world_geometry_data.h'
(r/h).write_bytes(b'// Native Server42334 is shared by geometry quaternion and homogeneous matrix helpers.\r\n// Client retains separate native literal data. Exact original name/linkage unknown (OURS).\r\n#ifndef WORLD_GEOMETRY_DATA_H_OURS\r\n#define WORLD_GEOMETRY_DATA_H_OURS\r\nextern const float g_WorldGeometryOne_OURS;\r\n#endif\r\n')
# These genuine native common-data views are inactive in every old source consumer.
# Only the two native Server owner contexts select them in the candidate source.
f='recon/libs/lt1quat/quat_lt1.h';s=(r/f).read_bytes().decode('latin1');anchor='\t// Fill in matrix\r\n'
decl='''#ifdef __WORLD_GEOMETRY_DATA__
    extern const float g_WorldGeometryOne_OURS;
#endif
'''.replace('\n','\r\n')
s=s.replace(anchor,decl+anchor,1)
for lhs,rhs in [('mat[0][0]','yy + zz'),('mat[1][1]','xx + zz'),('mat[2][2]','xx + yy')]:
 old='\t'+lhs+' = 1.0f - ('+rhs+');'
 new='#ifdef __WORLD_GEOMETRY_DATA__\r\n\t'+lhs+' = g_WorldGeometryOne_OURS - ('+rhs+');\r\n#else\r\n'+old+'\r\n#endif'
 assert old in s;s=s.replace(old,new,1)
(r/f).write_bytes(s.encode('latin1'))
f='recon/libs/appheaders/matrix_ops.h';s=(r/f).read_bytes().decode('latin1');old='\t\tfloat one_over_w = 1.0f / (pMat->m[3][0]*pSrc->x + pMat->m[3][1]*pSrc->y + pMat->m[3][2]*pSrc->z + pMat->m[3][3]);'
new='''#ifdef __WORLD_GEOMETRY_DATA__
        extern const float g_WorldGeometryOne_OURS;
        float one_over_w = g_WorldGeometryOne_OURS / (pMat->m[3][0]*pSrc->x + pMat->m[3][1]*pSrc->y + pMat->m[3][2]*pSrc->z + pMat->m[3][3]);
#else
'''.replace('\n','\r\n')+old+'\r\n#endif'
assert old in s;s=s.replace(old,new,1);(r/f).write_bytes(s.encode('latin1'))
edits=[]
def add(f,new):
 raw=(r/f).read_bytes();edits.append({'file':f,'base_sha256':hashlib.sha256(raw).hexdigest(),'old':raw.decode('latin1'),'new':new})
guard='#ifndef DE_CLIENT_COMPILE\r\n#define __WORLD_GEOMETRY_DATA__ // Native Server shared homogeneous/quaternion arithmetic datum.\r\n#endif\r\n'
f='recon/engine/units/engine_avp2/de_objects.cpp';s=(r/f).read_bytes().decode('latin1');s=s.replace('#include <string.h>',guard+'#include <string.h>',1)
c=Path('candidates/region-lead-6/frontier-low/polygrid-add/obj_AddPolyGridToLeaves.cpp').read_text();c=c[c.index('void obj_AddPolyGridToLeaves('):].replace('\n','\r\n')
old='void obj_AddPolyGridToLeaves(WorldBsp_t *pWorldBsp, PolyGrid *pGrid);';assert old in s;s=s.replace(old,c,1);s=s.replace('// Full AddPolyGrid body remains in the complete private candidate: unchanged gate rejects its\r\n// homogeneous helper because of a protected cross-TU float-constant binding conflict.','// Native complete PolyGrid insertion; Server homogeneous datum identity shared with geometry.');add(f,s)
f='recon/engine/DE/Shared/geomroutines_includes.cpp';s=(r/f).read_bytes().decode('latin1');s=s.replace('#include <math.h>',guard+'#include <math.h>',1);s+='\r\n#ifndef DE_CLIENT_COMPILE\r\n#include "world_geometry_data.h"\r\nextern const float g_WorldGeometryOne_OURS = 1.0f;\r\n#endif\r\n';add(f,s)
(d/'polygrid-patch.json').write_text(json.dumps({'edits':edits},indent=1)+'\n')
p=r/'recon/provenance.json';v=json.loads(p.read_text());v['files'][h]={'origin':'BINARY_DECOMPILED native read-only Server geometry datum identity','reconstruction_notes':[{'worker':'region-lead-7','evidence':'Native Serverquat8532 fld42334 and homogeneous8884 fdivr42334; Clientpoly inline references own7f84c. Original identifier/linkage unknown; OURS extern const float. No unit migration or alias weakening.'}]}
for f in ['recon/libs/lt1quat/quat_lt1.h','recon/libs/appheaders/matrix_ops.h']:v['files'][f].setdefault('reconstruction_notes',[]).append({'worker':'region-lead-7','evidence':'Native Server common1.0 arithmetic datum identity exposed only in genuine geometry/polygrid owner views; all old contexts remain literal by default. Matrix/quaternion final identity-store constants unchanged; native arithmetic references share42334. Client separatepool not unified.'})
p.write_text(json.dumps(v,indent=1)+'\n')
c={'version':1,'kind':'cluster','id':'region-lead-7-polygrid-context','sources':[e['file']for e in edits],'members':[],'class':'PolyGrid complete source and native Server geometry datum identity','new_evidence':'NativeServer8884 andquat8532 independently read42334; Clientpolyreadsown7f84c. Existing accepteddeObjects transformcontext now uses genuine geometry helper declaration rather than duplicate quaternion body. NativeAVP2de_nodes eightcorners +-127, dims170174,leaf164.','next_discriminator':'One complete current-TU compile with real shared Server datum, preserve every old math/object strict; no placement/flag/declaration count family.'}
(r/'recon/knowledge/regions/region-lead-7-polygrid-context.json').write_text(json.dumps(c,indent=1)+'\n')
meta={'lane':'region-lead-7','family':c['class'],'prediction':'Complete667Client/282Server source compiles without old protected common-data conflict or strict losses.','falsifier':'Any protected loss or shareddata/layout/nativeflow contradiction.','new_evidence':c['new_evidence']}
(d/'polygrid-round.json').write_text(json.dumps(meta,indent=1)+'\n');(d/'polygrid-claim.json').write_text(json.dumps({'lane':'region-lead-7','next_discriminator':meta['family']},indent=1)+'\n')
