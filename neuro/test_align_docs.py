import tempfile
import unittest
from pathlib import Path

from align_docs import ALIGN_DIM, encode, samples, train
from engine import NeuroEngine


class AlignDocsTest(unittest.TestCase):
    def test_encoder_width_is_stable(self):
        self.assertEqual(ALIGN_DIM, len(encode("daemon", "daemon: running")))

    def test_train_separates_running_and_idle_daemon(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / "align.weights"
            train(80, out)
            engine = NeuroEngine()
            engine.load(out)
            aligned = engine.forward(encode(*samples()[0][:2]))
            idle = engine.forward(encode(*samples()[1][:2]))
            self.assertGreater(aligned, idle)
