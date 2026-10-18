"""OURS: measured-input replay; no compiler, debugger or oracle files needed."""
import hashlib,json
from pathlib import Path
import unittest
import x87,physical,counter,c2trace

import gzip
FIXTURE=json.loads(gzip.decompress((Path(__file__).parent/'fixtures/x87.json.gz').read_bytes()))

class X87EvidenceTests(unittest.TestCase):
    def test_all_residue_lowering_inputs(self):
        rows=FIXTURE['arithmetic'];self.assertEqual(len(rows),559)
        for row in rows:
            calls=[list(v) for v in x87.predict_binary(row['left'],row['right'],row['stack'])]
            self.assertEqual(calls,row['calls'])
            op=row['op']
            for call in calls:
                if call[0]=='reverse':op=x87.predict_opcode(op,*call[1:])
            self.assertEqual(op,row['after_opcode'])
        self.assertTrue(all(r['unperturbed_functions_equal'] for r in FIXTURE['sources']))

    def test_physical_states_descriptors_and_exchanges(self):
        rows=FIXTURE['physical'];self.assertEqual(len(rows),689)
        for row in rows:
            predicted=physical.model(row['before'])
            self.assertEqual(predicted['stack'],row['stack'])
            self.assertEqual(predicted['descriptors'],{int(k):v for k,v in row['descriptors'].items()})
            self.assertEqual(predicted['fxch'],row['fxch'])
            for event in row['placements']:
                anchor=next(n['address'] for n in event['previous_chain']
                    if (n['type']&0xf000==0x4000 or n['kind']==13) and n['op']!=0x138)
                self.assertEqual(event['actual_previous'],anchor)
                self.assertEqual(event['actual_next'],event['old_next'])
                self.assertEqual(event['opcode'],0x5f)
                self.assertEqual(set(event['registers']),{31,31+event['index']})

    def test_spill_victims_from_inputs(self):
        self.assertGreaterEqual(len(FIXTURE['spills']),8)
        for row in FIXTURE['spills']:
            self.assertEqual(x87.predict_spill_plan(row),row['observed'])

    def test_locked_rotation_keys_and_code(self):
        text=FIXTURE['rotation_lock_text'];lock=json.loads(text);measured=FIXTURE['rotation_validation']
        self.assertEqual(hashlib.sha256(text.encode()).hexdigest(),measured['lock_sha256'])
        self.assertEqual(len(measured['rows']),16)
        for expected,actual in zip(lock['predictions'],measured['rows']):
            k=expected['k'];keys=[counter.evaluate(lock[s],k+1,k+1) for s in ('a','b')]
            self.assertEqual(keys,expected['keys']);self.assertIn(keys,actual['observed_keys'])
            self.assertEqual(expected['bytes_at_7b'],actual['observed_bytes'])

    def test_locked_smove_keys_and_entire_function(self):
        text=FIXTURE['smove_lock_text'];lock=json.loads(text);measured=FIXTURE['smove_validation']
        self.assertEqual(hashlib.sha256(text.encode()).hexdigest(),measured['lock_sha256'])
        self.assertEqual(len(measured['rows']),20)
        for expected,actual in zip(lock['predictions'],measured['rows']):
            k=expected['k'];keys=[counter.evaluate(lock[s],0,k) for s in ('a','b')]
            self.assertEqual(keys,expected['keys']);self.assertIn(keys,actual['observed_keys'])
            native=keys[0]<keys[1]
            self.assertEqual(native,expected['native'])
            code=FIXTURE['smove_code_hashes']['reversed' if native else 'baseline']
            self.assertEqual(code,actual['measured_function_sha256'])

    def test_isolated_causal_changes_and_equality_control(self):
        name='?ic_UncompressSuperRotation@@YAXPADPAV?$_CVector@M@@1@Z'
        expected={5368:[[124,0,1],[126,9,8]],5392:[[165,0,192],[167,201,8]]}
        for event,diffs in expected.items():
            row=FIXTURE['causal'][str(event)]
            self.assertEqual(row['hits'],1);self.assertEqual(row['changed_functions'],[name])
            self.assertEqual(row['differences'],{name:diffs})
        self.assertEqual(FIXTURE['causal']['5382']['changed_functions'],[])

    def test_current_top_alias_and_cli(self):
        l=dict(resident=True,alias=10);r=dict(resident=True,alias=20)
        self.assertEqual(x87.predict_binary(l,r,dict(top_alias=20)),[('reverse',1,1)])
        self.assertEqual(x87.predict_binary(l,r,dict(top_alias=10)),[('reverse',0,1),('swap',)])
        args=c2trace.build_parser().parse_args(['x87','capture','Function','--physical'])
        self.assertTrue(args.physical)

    def test_reverse_opcode_boundaries(self):
        expected=[(0x47,1,0,0x48),(0x47,1,1,0x4d),(0x47,0,1,0x4e),
                  (0x49,1,0,0x4a),(0x49,1,1,0x4f),(0x49,0,1,0x50)]
        for op,reverse,pop,result in expected:self.assertEqual(x87.predict_opcode(op,reverse,pop),result)
        with self.assertRaises(ValueError):x87.predict_opcode(0x123,0,0)

if __name__=='__main__':unittest.main()
