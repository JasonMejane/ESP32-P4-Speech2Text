"""Unit tests for the fork's tools/eval/get_mls.py, on a tiny parquet made here (no real data, no network)."""
import contextlib
import io
import json
import os
import sys
import tempfile
import unittest
from unittest import mock

import numpy as np
import pyarrow as pa
import pyarrow.parquet as pq
import soundfile as sf

import evalpath  # noqa: F401
import get_mls

ROWS = [("1591_1028_000000", "cependant il envoya chercher le pêcheur", 0.1),
        ("1591_1028_000001", "l'homme dit-il", -0.2),
        ("577_394_000002", "sœur", 0.3)]


def wav(value, sr=16000, n=1600, fmt="WAV"):
    b = io.BytesIO()
    sf.write(b, np.full(n, value, dtype="float32"), sr, format=fmt, subtype="FLOAT" if fmt == "WAV" else None)
    return b.getvalue()


def parquet(rows, sr=16000):
    audio = [{"bytes": wav(v, sr), "path": i + ".opus"} for i, _, v in rows]
    t = pa.table({"audio": audio, "transcript": [s for _, s, _ in rows], "speaker_id": [i.split("_")[0] for i, _, _ in rows],
                  "id": [i for i, _, _ in rows]})
    b = io.BytesIO()
    pq.write_table(t, b)
    return b.getvalue()


class GetMlsTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.d = self.tmp.name
        self.out = os.path.join(self.d, "out")

    def tearDown(self):
        self.tmp.cleanup()

    def run_main(self, *args):
        old, sys.argv = sys.argv, ["get_mls.py", "--out", self.out] + list(args)
        try:
            with contextlib.redirect_stdout(io.StringIO()) as out:
                get_mls.main()
        finally:
            sys.argv = old
        return out.getvalue()

    def local(self, rows, sr=16000):
        p = os.path.join(self.d, "x.parquet")
        with open(p, "wb") as f:
            f.write(parquet(rows, sr))
        return p

    def refs(self):
        return json.load(open(os.path.join(self.out, "refs.json"), encoding="utf-8"))

    def test_writes_clips_and_refs(self):
        out = self.run_main("--parquet", self.local(ROWS))
        self.assertEqual(self.refs(), {i: s for i, s, _ in ROWS})
        x = np.fromfile(os.path.join(self.out, "1591_1028_000001.f32"), dtype="<f4")
        self.assertEqual(len(x), 1600)
        self.assertTrue(np.allclose(x, -0.2))
        self.assertIn("3 clips", out)

    def test_limit(self):
        self.run_main("--parquet", self.local(ROWS), "--limit", "2")
        self.assertEqual(list(self.refs()), ["1591_1028_000000", "1591_1028_000001"])
        self.assertEqual(sorted(f for f in os.listdir(self.out) if f.endswith(".f32")),
                         ["1591_1028_000000.f32", "1591_1028_000001.f32"])

    def test_refuses_another_rate(self):
        with self.assertRaises(AssertionError):
            self.run_main("--parquet", self.local(ROWS[:1], sr=8000))

    def test_default_out_folder(self):
        self.assertEqual(get_mls.default_out("french", "dev"), os.path.join(get_mls.DATA, "mls-french-dev"))

    def test_url_is_pinned(self):
        self.assertEqual(get_mls.url("french", "test"),
                         "https://huggingface.co/datasets/facebook/multilingual_librispeech/resolve/"
                         "2e83e61823b4c47dcbcb1980bb88601274127609/french/test-00000-of-00001.parquet")

    def test_downloads_when_no_local_file(self):
        data = parquet(ROWS[:1])
        response = mock.MagicMock()
        response.__enter__.return_value = io.BytesIO(data)
        with mock.patch("urllib.request.urlopen", return_value=response) as urlopen:
            self.run_main("--split", "test")
        self.assertEqual(urlopen.call_args[0][0], get_mls.url("french", "test"))
        self.assertEqual(list(self.refs()), ["1591_1028_000000"])


if __name__ == "__main__":
    unittest.main()
