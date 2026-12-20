import tempfile
import unittest
from pathlib import Path

from engine import NeuroEngine
from split_samples import encode, label_local, read_samples
from train_split import train

ROOT = Path(__file__).resolve().parent


class SplitTrainTest(unittest.TestCase):
    def test_recorded_labels_follow_the_exit_threshold(self):
        rows = read_samples(ROOT / "samples.csv")
        self.assertGreaterEqual(len(rows), 6)
        for token, entropy, label in rows:
            self.assertEqual(label_local(entropy), label)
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

    def test_relu_head_roundtrips_through_saved_weights(self):
        engine = NeuroEngine()
        engine.create_relu([2, 4, 1], seed=3)
        before = engine.forward(encode(1, 0.10))
        with tempfile.TemporaryDirectory() as tmp:
            weights = Path(tmp) / "relu.weights"
            engine.save(weights)
            loaded = NeuroEngine()
            loaded.load(weights)
            after = loaded.forward(encode(1, 0.10))
        self.assertAlmostEqual(before, after, places=5)


if __name__ == "__main__":
    unittest.main()
