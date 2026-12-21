"""Neutral first-party BareList source closure, with the normal core gate plus linked game checks."""
import json, subprocess, sys
from pathlib import Path
import agentlib as A
import scratch as S
import knowledge as K
import transaction as T
import build as historical
import build_barelist as BL
import build_ltguimgr as GUI
import mktree
import measure
import pecompare as PC
import objcompare as OC
import ledgercheck as L

LIBRARY_ORACLE='assets/blood2src/Misc/BareList.lib'
LIBRARY_SHA='0ed535883444bf5a0d99060385c14899185f3e65bd4e5f18129d3a386e066bcb'
HEADER_SHA='54df1e6d2f9dcd852bd76ce605fa369bb5407bac41deb91566c7a45ed88cc3b3'
METHODS={
 '?InsertFirst@CBareList@@QAEXPAVCBareListItem@@@Z':48,
 '?InsertLast@CBareList@@QAEXPAVCBareListItem@@@Z':48,
 '?InsertAfter@CBareList@@QAEXPAVCBareListItem@@0@Z':64,
 '?InsertBefore@CBareList@@QAEXPAVCBareListItem@@0@Z':64,
 '?Delete@CBareList@@QAEXPAVCBareListItem@@@Z':64}


def game_inputs():
    paths=[]
    for folder in (Path(A.suites.input_path('assets/blood2src')), A.ROOT / mktree.GAME,
                   A.ROOT / A.suites.source_component('ltguimgr'),
                   *(A.ROOT / d for sources in mktree.HEADERS.values() for d in sources)):
        paths.extend(p for p in folder.rglob('*') if p.is_file())
    paths.extend(Path(measure.target_oracle(t[4], True)) for t in measure.TARGETS)
    return {str(p.resolve()):A.image_identity(p) for p in paths}


def object_proof(path):
    oracle=Path(A.suites.input_path(LIBRARY_ORACLE))
    if A.sha(oracle.read_bytes())!=LIBRARY_SHA: raise RuntimeError('BareList oracle identity differs')
    members=OC.load(str(oracle))
    if len(members)!=1 or OC.base(members[0][0])!='barelist.obj': raise RuntimeError('Unexpected library member inventory')
    facts=OC.compare_objects(members[0][1],Path(path).read_bytes())
    code={r['key']:r['size_ref'] for r in facts['rows'] if r['class']=='code'}
    if code!=METHODS or any(r['status']!='EXACT' for r in facts['rows'] if r['class'] in ('code','data','meta')):
        raise RuntimeError('BareList code/data/relocations/directives differ from the authentic library')
    # objcompare retains parsed compiler objects for its interactive diagnostics.
    # Keep every public comparison fact; those internal objects are not receipts.
    return {key:value for key,value in facts.items() if key!='_objs'}


def game_build(root, use_source=True):
    root=Path(root).resolve();out=root/'game-check';out.mkdir()
    tree=out/'tree'
    if tree.exists() or not tree.resolve().is_relative_to(root): raise RuntimeError('Game tree is not fresh private storage')
    mktree.make(tree,root=root)
    library=None
    if use_source and (root/BL.SOURCE).exists():
        if A.sha((root/BL.HEADER).read_bytes())!=HEADER_SHA:
            raise RuntimeError('BareList header ABI differs')
        library=BL.build(root,out/'barelist')
        library['proof']=object_proof(library['object'])
        # Only the disposable materialized dependency is replaced, using fresh
        # compiler/lib output. The oracle archive never feeds candidate linking.
        (tree/'Misc/BareList.lib').write_bytes(Path(library['library']).read_bytes())
    gui=out/'ltgui'
    if gui.exists() or not gui.resolve().is_relative_to(root): raise RuntimeError('GUI output is not fresh private storage')
    if GUI.build(str(tree),str(gui),'msvc5_rtm',GUI.FLAGS,'b2_21',quiet=True):
        raise RuntimeError('Source LTGUI build failed')
    reports={}
    for name,project,cfg,outname,oracle in measure.TARGETS:
        oracle=measure.target_oracle(oracle,True)
        dest=out/name
        args=[project,cfg,'--tc','msvc5_sp3','--dx','dx6sdk','--src',str(tree),'--out',str(dest),'--map']
        if project=='cshell': args+=['--lib-first',str(gui)]
        if historical.main(args): raise RuntimeError('Game baseline/candidate build failed: '+name)
        image=dest/outname;mp=image.with_suffix('.map');js=dest/'compare.json'
        args=[sys.executable,str(A.SCRIPTS/'pecompare.py'),str(oracle),str(image),'--json',str(js)]
        if project!='cres': args+=['--map',str(mp)]
        p=subprocess.run(args,cwd=A.ROOT,capture_output=True,text=True,errors='replace')
        (dest/'comparison.log').write_text(p.stdout+p.stderr)
        if p.returncode: raise RuntimeError('Game verification failed: '+name+' '+p.stdout+p.stderr)
        rep=json.loads(js.read_text())
        facts=PC.compare_functions(PC.Image(str(oracle)),PC.Image(str(image)),str(mp)) if project!='cres' else []
        reports[name]={'image':str(image),'report':rep,'facts':facts}
    return {'images':reports,'library':library}


def game_guard(before,after):
    bad=[]
    if set(before['images'])!=set(after['images']) or len(before['images'])!=len(measure.TARGETS):
        return ['Incomplete game target inventory']
    for name,b in before['images'].items():
        c=after['images'][name]
        if PC.normalized(PC.Image(b['image']))!=PC.normalized(PC.Image(c['image'])):
            bad.append(name+': linked image differs beyond existing timestamp/checksum normalization')
        bs=b['report'].get('functions',{}).get('status',{});cs=c['report'].get('functions',{}).get('status',{})
        bf={(r[0],r[1]):r for r in b['facts']};cf={(r[0],r[1]):r for r in c['facts']}
        for key,status in bs.items():
            if status not in A.STRICT: continue
            if A.RANK.get(cs.get(key),0)<A.RANK[status]: bad.append(name+': strict class regressed '+key)
        for key,r in bf.items():
            if bs.get(key[0]+'|'+key[1]) in A.STRICT and (key not in cf or r[3:5]!=cf[key][3:5]):
                bad.append(name+': native extent/owner regressed '+str(key))
    return bad


def promote(winner,allow_neutral=False):
    import promote as P
    if not allow_neutral: raise ValueError('BareList source closure adds no core ledger claim; use --allow-neutral')
    A.ensure_consistent()
    source=Path(winner).read_bytes()
    metadata={'kind':'first-party-source-library','library':'BareList','source':BL.SOURCE,
              'header':BL.HEADER,'header_sha256':HEADER_SHA,
              'oracle':LIBRARY_ORACLE,'oracle_sha256':LIBRARY_SHA,'methods':METHODS,
              'source_build':'scripts/build_barelist.py','linked_targets':[t[0] for t in measure.TARGETS],
              'classification':'SIBLING_SOURCE_GUIDED_AND_LIBRARY_OBJECT_MATCHED',
              'limits':'No new engine/renderer/driver ledger claim; original library functions absent from linked peers remain library proof only.'}
    manifest=A.suites.manifest_path('barelist').relative_to(A.ROOT).as_posix()
    payload={BL.SOURCE:source,manifest:(json.dumps(metadata,indent=1)+'\n').encode()}
    with A.exclusive(A.LOCK):
        if A.RECOVERY_LOCK.exists(): raise RuntimeError('Publication recovery is in progress')
        inputs=A.canonical_inputs();external=game_inputs();ledger=L.load()
        old=(A.ROOT/BL.SOURCE).read_bytes() if (A.ROOT/BL.SOURCE).exists() else b''
        library_dirs = A.suites.migrated_directories(A.suites.LEGACY_SOURCE_DIRS[-2], A.ROOT)
        A.acceptance_syntax({BL.SOURCE: (old, source)},
                            configurations=lambda _: {'BareList.lib': A.suites.input_path(LIBRARY_ORACLE)},
                            macro_dirs=[*(A.ROOT / directory for directory in library_dirs),
                                        Path(A.suites.input_path('assets/blood2src/Misc')),
                                        *A.syntax_include_dirs([('msvc5_sp3', 'dx6sdk')])])
        if A.sha((A.ROOT/BL.HEADER).read_bytes())!=HEADER_SHA:
            raise RuntimeError('BareList header changed')
        with S.tree(label='library-base') as broot:
            B=S.build(broot)
            if B['rc'] or L.compare(L.expand(ledger),B['status']): raise RuntimeError('Fresh core baseline failed')
            # Always retain the authentic dependency in the baseline, including
            # neutral maintenance after the source has already been published.
            BG=game_build(broot,use_source=False)
            with S.tree(overrides=payload,label='library-cand') as croot:
                C=S.build(croot)
                bad=P.protect(B['status'],C['status'],{})+L.compare(L.expand(ledger),C['status'])
                if C['rc'] or bad: raise RuntimeError('Core candidate refused: '+str(bad[:20]))
                CG=game_build(croot)
                bad=game_guard(BG,CG)
                if bad: raise RuntimeError('Linked game candidate refused: '+str(bad[:20]))
                with S.tree(overrides=payload,label='library-repro') as rroot:
                    R=S.build(rroot)
                    if (R['rc'] or P.reproducibility_status(C['status'])!=P.reproducibility_status(R['status']) or
                            not P.same_object_inventory(C['objects'],R['objects'])):
                        raise RuntimeError('Normal core stored-source reproducibility failed')
                    RG=game_build(rroot)
                    bad=game_guard(CG,RG)
                    if bad: raise RuntimeError('Linked stored-source reproducibility failed: '+str(bad[:20]))
                    if not P.same_object(CG['library']['object'],RG['library']['object']):
                        raise RuntimeError('Stored source BareList object is not reproducible')
                if A.canonical_inputs()!=inputs or game_inputs()!=external:
                    raise RuntimeError('Canonical/game build inputs changed during library gate')
                report={'kind':'library','scope':BL.SOURCE,'source_sha256':A.sha(source),
                        'result':'PROMOTED BareList source closure; zero new core strict claims',
                        'baseline':{m:{'strict':sum(r['status'] in A.STRICT for r in s['results'])} for m,s in B['status'].items()},
                        'game_images':{n:{'baseline_strict':sum(v in A.STRICT for v in b['report'].get('functions',{}).get('status',{}).values()),
                                          'candidate_strict':sum(v in A.STRICT for v in CG['images'][n]['report'].get('functions',{}).get('status',{}).values()),
                                          'unchanged_linked_image_except_timestamps':True} for n,b in BG['images'].items()},
                        'library_object':CG['library']['proof'],'protected_failures':[],
                        'gate':'Three clean all-eight core builds plus all-eight linked released-game builds per round; full neutral-image equality and strict owner/native extent/class preservation.',
                        'publish':list(payload),'limits':'Historical source closure for BareList only; not full game/playability or portable closure.'}
                changes=[(rel,(A.ROOT/rel).read_bytes() if (A.ROOT/rel).exists() else None,data) for rel,data in payload.items()]
                A.json_bytes(report)  # Fail before publication if reporting cannot be serialized.
                T.publish(changes)
                path=K.write_receipt({'version':1,'kind':'library-promotion','lane':'barelist-integrator','report':report})
                report['result_file']=str(path)
                return report
