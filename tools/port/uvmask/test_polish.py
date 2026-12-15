import sys
import unittest
from pathlib import Path

import numpy as np

sys.path.insert(0, str(Path(__file__).resolve().parent))
from polish_uv import ATLAS, clean


class PolishTests(unittest.TestCase):
    def setUp(self):
        self.regions = np.zeros(ATLAS, np.int32)
        self.regions[10:15, 10:15] = 1
        self.weights = np.zeros((*ATLAS, 8), np.uint8)
        self.weights[10:15, 10:15, 0] = 255
        self.weights[12, 12, :2] = [210, 45]
        self.base = np.full(ATLAS, 128, np.uint8)
        self.base[12, 12] = 64
        self.source = np.full((2, *ATLAS, 3), 100, np.uint8)
        self.source[:, 12, 12] = 50
        self.palette = np.full((2, 8, 3), 100, np.float32)

    def apply_filter(self):
        clean(self.weights, self.base, self.regions, self.regions != 0,
              self.palette, self.source)

    def test_removes_speckle_preserves_relief(self):
        self.apply_filter()
        self.assertEqual(self.weights[12, 12, 0], 255)
        self.assertEqual(self.weights[12, 12].sum(), 255)
        self.assertEqual(self.base[12, 12], 64)

    def test_no_votes_across_islands_or_shared_uv(self):
        for region in (-1, 2):
            self.regions[12, 12] = region
            self.apply_filter()
            self.assertEqual(self.weights[12, 12, 1], 45)

    def test_preserves_thin_seam(self):
        self.weights[11:14, 12, :2] = [45, 210]
        self.apply_filter()
        self.assertEqual(self.weights[12, 12, 1], 210)

    def test_second_skin_can_veto_change(self):
        self.palette[1, 1] = 255
        self.source[1, 12, 12] = 64
        self.apply_filter()
        self.assertEqual(self.weights[12, 12, 1], 45)


if __name__ == "__main__":
    unittest.main()
