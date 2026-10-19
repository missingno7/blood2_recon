"""Small offline checks: signed ordering, exact ties, crowding arithmetic."""
import unittest
import alloc_common as F
import costs

class ModelTests(unittest.TestCase):
    def test_signed(self):
        self.assertEqual(F.signed(0xffffffff),-1)
        self.assertEqual(F.signed(0x80000000),-2147483648)
    def test_crowding(self):
        self.assertEqual(costs.block_deltas(4,3,{1:2,2:0},[1,2,3]),{1:24,2:0,3:-12})
    def test_newest_first(self):
        q=[dict(lr=1,priority=-1,tie_40=7),dict(lr=2,priority=-2,tie_40=8)]
        n=dict(lr=3,priority=-1,tie_40=7)
        self.assertEqual([r['lr'] for r in F.colour.insert_priority(n,q)],[3,1,2])

if __name__=='__main__':unittest.main()
