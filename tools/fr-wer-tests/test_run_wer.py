"""Tests for the fork's tools/eval/run_wer.sh: the warning on a normalizer of the other language. A fake cmake stops
the script right after it, so nothing is built."""
import os
import subprocess
import tempfile
import unittest

import evalpath

RUN_WER = os.path.join(evalpath.EVAL, "run_wer.sh")


class RunWerNormTest(unittest.TestCase):
    def run_script(self, **env):
        with tempfile.TemporaryDirectory() as d:
            fake = os.path.join(d, "cmake")
            with open(fake, "w") as f:
                f.write("#!/bin/sh\nexit 3\n")
            os.chmod(fake, 0o755)
            base = {k: v for k, v in os.environ.items() if k not in ("NORM", "PIEASR_LANG")}
            env = dict(base, PATH=d + os.pathsep + os.environ["PATH"], **env)
            r = subprocess.run(["bash", RUN_WER, d], env=env, capture_output=True, text=True)
        self.assertEqual(r.returncode, 3)
        return r.stderr

    def test_french_with_whisper_warns(self):
        self.assertIn("warning: NORM=whisper", self.run_script(PIEASR_LANG="fr", NORM="whisper"))

    def test_english_with_fr_warns(self):
        self.assertIn("warning: NORM=fr", self.run_script(PIEASR_LANG="en", NORM="fr"))

    def test_defaults_and_matching_norms_do_not_warn(self):
        for env in [{}, {"PIEASR_LANG": "fr"}, {"NORM": "plain"}, {"PIEASR_LANG": "fr", "NORM": "fr"}]:
            self.assertNotIn("warning", self.run_script(**env), env)


if __name__ == "__main__":
    unittest.main()
