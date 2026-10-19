"""OURS: executable frame-packet model, no source/object manipulation."""
from pathlib import Path
import json
p=Path(__file__).resolve().parent
results={}
for name in ['winner','r2-declaration-control','r2-output-ownership','r2-tail-ownership']:
    packets=json.loads((p/(name+'-r2-packets.json')).read_text())
    pre=[v for v in packets if 'INLINE_' in v['name'] or v['name'].endswith('ab_p_1')]
    cursor=max(v['offset']+v['size'] for v in pre)
    observations=[]
    for v in sorted([v for v in packets if v not in pre],key=lambda x:x['first_id']):
        residue,mod=map(int,v['align'].split(' MOD ')); cursor+=(residue-cursor)%mod
        observations.append({'name':v['name'],'first_id':v['first_id'],'predicted':cursor,'observed':v['offset'],'matches':cursor==v['offset']})
        cursor+=v['size']
    results[name]={'preallocated_prefix':max(v['offset']+v['size'] for v in pre),'fixed_packets':len(observations),'all_predicted_offsets_match':all(x['matches'] for x in observations),'predicted_auto_end':cursor,'observations':observations}
    print(name,results[name]['fixed_packets'],'matches',results[name]['all_predicted_offsets_match'],'prefix',hex(results[name]['preallocated_prefix']),'end',hex(cursor))
(p/'r2-model-validation.json').write_text(json.dumps(results,indent=1))
