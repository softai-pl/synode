import tempfile
import unittest
from pathlib import Path

from engine import NeuroEngine
from split_samples import encode, label_local
from train_split import train


class SplitTrainTest(unittest.TestCase):
    def test_fixture_labels_follow_the_exit_threshold(self):
        self.assertEqual(1.0, label_local(0.10))
        self.assertEqual(0.0, label_local(0.90))

    def test_trained_head_scores_local_above_remote(self):
        with tempfile.TemporaryDirectory() as tmp:
            weights = Path(tmp) / "split.weights"
            train(80, weights)
            engine = NeuroEngine()
            engine.load(weights)
            local = engine.forward(encode(1, 0.10))
            remote = engine.forward(encode(3, 0.90))
            self.assertGreater(local, remote)


if __name__ == "__main__":
    unittest.main()
