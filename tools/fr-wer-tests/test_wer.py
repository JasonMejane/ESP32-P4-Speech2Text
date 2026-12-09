"""Unit tests for the fork's tools/eval/wer.py: French normalizer, scoring, bootstrap CIs, output."""
import contextlib
import io
import json
import os
import random
import sys
import tempfile
import unittest

import evalpath
import wer

WORKTREE = os.path.dirname(os.path.dirname(evalpath.EVAL))
MLS_DEV = os.path.join(WORKTREE, "data", "mls-french-dev")
MLS_DEV_RUNS = [os.path.join(WORKTREE, "build", "wer", "mls-french-dev_%s.tsv" % m) for m in ("int", "int+beam4")]

class FrenchNormalizerTest(unittest.TestCase):
    def test_lowers_accented_capitals(self):
        self.assertEqual(wer.fr("École ÉTÉ"), ["école", "été"])

    def test_expands_ligatures(self):
        self.assertEqual(wer.fr("sœur Cœur nævus"), ["soeur", "coeur", "naevus"])

    def test_curly_and_straight_apostrophes_are_equal(self):
        self.assertEqual(wer.fr("l’homme"), wer.fr("l'homme"))
        self.assertEqual(wer.fr("lʼhomme"), wer.fr("l'homme"))

    def test_splits_elisions_after_apostrophe(self):
        self.assertEqual(wer.fr("l'homme qu'il aujourd'hui"), ["l'", "homme", "qu'", "il", "aujourd'", "hui"])

    def test_spaced_elision_equals_joined(self):
        self.assertEqual(wer.fr("l' homme"), wer.fr("l'homme"))

    def test_drops_quote_apostrophes(self):
        self.assertEqual(wer.fr("'bonjour' dit-il"), ["bonjour", "dit", "il"])
        self.assertEqual(wer.fr("« 'Oui', l'homme »"), ["oui", "l'", "homme"])
        self.assertEqual(wer.fr("' seul"), ["seul"])

    def test_spaced_elision_after_qu_equals_joined(self):
        self.assertEqual(wer.fr("jusqu' ici qu' il aujourd' hui"), wer.fr("jusqu'ici qu'il aujourd'hui"))

    def test_keeps_non_elision_apostrophes_whole(self):
        self.assertEqual(wer.fr("grand'mère entr'acte"), ["grand'mère", "entr'acte"])
        self.assertEqual(wer.fr("grand' mère entr' acte"), ["grand", "mère", "entr", "acte"])

    def test_splits_elisions_in_compounds(self):
        self.assertEqual(wer.fr("presqu'île lorsqu'il chef-d'œuvre donne-m'en c'est-à-dire"),
                         ["presqu'", "île", "lorsqu'", "il", "chef", "d'", "oeuvre", "donne", "m'", "en",
                          "c'", "est", "à", "dire"])

    def test_splits_hyphens_and_dashes(self):
        self.assertEqual(wer.fr("dit-elle est‐ce — non – oui"), ["dit", "elle", "est", "ce", "non", "oui"])

    def test_french_typography_punctuation(self):
        self.assertEqual(wer.fr("« Quoi ? » dit-il ; non… oui !"), ["quoi", "dit", "il", "non", "oui"])

    def test_nfd_equals_nfc(self):
        self.assertEqual(wer.fr("été"), wer.fr("été"))

    def test_keeps_accents(self):
        self.assertNotEqual(wer.fr("où"), wer.fr("ou"))
        self.assertNotEqual(wer.fr("à"), wer.fr("a"))

    def test_keeps_digits(self):
        self.assertEqual(wer.fr("Les 3 mousquetaires"), ["les", "3", "mousquetaires"])

    def test_underscore_is_a_separator(self):
        self.assertEqual(wer.fr("a_b"), ["a", "b"])

    def test_empty_and_blank(self):
        self.assertEqual(wer.fr(""), [])
        self.assertEqual(wer.fr(" \t  "), [])

    def test_idempotent(self):
        for s in ["« L’Homme, dit-il, s'en va » aujourd'hui", "sœur ' l' x", "Où ÉTÉ -- 12",
                  "grand'mère grand' mère entr'acte entr' presqu'île chef-d'œuvre donne-m'en 3-4"]:
            self.assertEqual(wer.fr(" ".join(wer.fr(s))), wer.fr(s))
            self.assertEqual(wer.fr_whole(" ".join(wer.fr_whole(s))), wer.fr_whole(s))

    @unittest.skipUnless(os.path.exists(MLS_DEV), "needs data/mls-french-dev and its runs in the worktree")
    def test_idempotent_on_mls_dev(self):
        texts = list(json.load(open(os.path.join(MLS_DEV, "refs.json"), encoding="utf-8")).values())
        for run in MLS_DEV_RUNS:
            texts += list(wer.read_run(run).values())
        for f in (wer.fr, wer.fr_whole):
            self.assertEqual([s for s in texts if f(" ".join(f(s))) != f(s)], [])

    def test_whole_words_keep_hyphens_between_letters_or_digits(self):
        self.assertEqual(wer.fr_whole("3-4 a-2 x- -y"), ["3-4", "a-2", "x", "y"])
        self.assertEqual(wer.fr("3-4"), ["3", "4"])

    def test_whole_words_keep_elisions_and_hyphens(self):
        self.assertEqual(wer.fr_whole("L’Homme dit-il, aujourd'hui : « 'Oui' » — non -x-"),
                         ["l'homme", "dit-il", "aujourd'hui", "oui", "non", "x"])

    def test_whole_words_split_give_the_french_words(self):
        for s in ["« L’Homme, dit-il, s'en va » aujourd'hui", "'bonjour' jusqu' ici", "a--b c-"]:
            self.assertEqual(wer.fr(" ".join(wer.fr_whole(s))), wer.fr(s))

    def test_unaccent(self):
        self.assertEqual(wer.unaccent("où"), "ou")
        self.assertEqual(wer.unaccent("garçon"), "garcon")
        self.assertEqual(wer.unaccent("l'été"), "l'ete")


class EditsTest(unittest.TestCase):
    def test_cases(self):
        self.assertEqual(wer.edits([], []), 0)
        self.assertEqual(wer.edits(["a", "b"], ["a", "b"]), 0)
        self.assertEqual(wer.edits(["a", "b"], ["a", "c"]), 1)
        self.assertEqual(wer.edits(["a", "b"], ["a", "x", "b"]), 1)
        self.assertEqual(wer.edits(["a", "b", "c"], ["a", "c"]), 1)
        self.assertEqual(wer.edits([], ["a", "b"]), 2)
        self.assertEqual(wer.edits(["a", "b"], []), 2)


class ScoreTest(unittest.TestCase):
    def test_counts_per_clip_over_common_ids(self):
        refs = {"s1-a": "a b c d", "s1-b": "x", "s2-a": "y z"}
        run = {"s1-a": "a b c d", "s1-b": "q", "zz": "a"}
        ids, errs, lens = wer.score(refs, run, str.split)
        self.assertEqual((ids, errs, lens), (["s1-a", "s1-b"], [0, 1], [4, 1]))

    def test_corpus_rate_is_sum_over_sum(self):
        ids, errs, lens = wer.score({"a": "w w w w", "b": "w"}, {"a": "w w w w", "b": "v"}, str.split)
        self.assertAlmostEqual(100.0 * sum(errs) / sum(lens), 20.0)

    def test_read_run_keys_by_clip_name(self):
        with tempfile.TemporaryDirectory() as d:
            p = os.path.join(d, "r.tsv")
            with open(p, "w", encoding="utf-8") as f:
                f.write("set/1089-1-0000.f32\t1.2 s\thello\nx/1_2_3.f32\t0.5 s\t\n")
            self.assertEqual(wer.read_run(p), {"1089-1-0000": "hello", "1_2_3": ""})

    def test_speakers_flags_under_ten(self):
        self.assertEqual(wer.speakers(["%d-1-0" % k for k in range(9)]), "9 speakers, too few: unreliable")
        self.assertEqual(wer.speakers(["%d-1-0" % k for k in range(10)]), "10 speakers")
        self.assertEqual(wer.speakers(["%d-1-%d" % (k, j) for k in range(10) for j in range(3)]), "10 speakers")

    def test_speakers_singular(self):
        self.assertEqual(wer.speakers(["1-1-0", "1-1-1"]), "1 speaker, too few: unreliable")

    def test_speaker_is_the_id_prefix(self):
        self.assertEqual(wer.speaker("1089-134686-0000"), "1089")
        self.assertEqual(wer.speaker("1591_1028_000000"), "1591")
        self.assertEqual(wer.speaker("abc"), "abc")


def reference_ci(errs, lens, groups, b=1000, seed=0):
    """Percentile bootstrap written independently: n clusters drawn with replacement, 2.5 % cut on each side."""
    totals = {}
    for g, e, n in zip(groups, errs, lens):
        totals.setdefault(g, [0, 0])
        totals[g][0] += e
        totals[g][1] += n
    clusters, rnd, rates = list(totals.values()), random.Random(seed), []
    for _ in range(b):
        drawn = [clusters[int(rnd.random() * len(clusters))] for _ in clusters]
        rates.append(100.0 * sum(c[0] for c in drawn) / max(sum(c[1] for c in drawn), 1))
    rates.sort()
    cut = b // 40
    return rates[cut], rates[b - 1 - cut]


# Worked example: 20 one-word clips, 10 wrong. A resample's WER is Binomial(20, 1/2) / 20, whose 2.5 % and 97.5 %
# quantiles are 6 and 14 (P(X <= 5) = 2.1 %, P(X <= 6) = 5.8 %): 30 % and 70 %. A 50 % interval gives about 40 to
# 60 %, a resample of 10 clips 20 to 80 %, the min and max about 5 to 95 %. B = 20000 resamples, so the bootstrap's own
# noise can't move a bound by one step (at B = 1000 it can: 25 % with seed 0).
HALF_WRONG = [1] * 10 + [0] * 10
# The same 20 outcomes as 20 speakers of 2 clips each: speakers resampled, Binomial(20, 1/2) / 20 again (30 to 70 %);
# the 40 clips resampled, Binomial(40, 1/2) / 40 (35 to 65 %).
SPEAKER_ERRS = [e for e in HALF_WRONG for _ in range(2)]
SPEAKERS = ["s%d" % (k // 2) for k in range(40)]


class BootstrapTest(unittest.TestCase):
    errs, lens = [0, 1, 2, 0, 3, 1, 0, 0, 5, 1], [10, 8, 12, 9, 11, 10, 7, 10, 13, 10]

    def test_binomial_worked_example(self):
        self.assertEqual(wer.ci(HALF_WRONG, [1] * 20, b=20000), (30.0, 70.0))

    def test_speakers_resampled_not_clips(self):
        self.assertEqual(wer.ci(SPEAKER_ERRS, [1] * 40, SPEAKERS, b=20000), (30.0, 70.0))
        self.assertEqual(wer.ci(SPEAKER_ERRS, [1] * 40, b=20000), (35.0, 65.0))

    def test_paired_difference_worked_example(self):
        # run A wrong on 10 one-word clips that run B gets right, both right elsewhere: A - B is HALF_WRONG
        diff = [a - b for a, b in zip(HALF_WRONG, [0] * 20)]
        self.assertEqual(wer.ci(diff, [1] * 20, b=20000), (30.0, 70.0))
        self.assertEqual(wer.ci([-d for d in diff], [1] * 20, b=20000), (-70.0, -30.0))

    def test_matches_reference(self):
        rnd = random.Random(7)
        for seed in range(3):
            errs = [rnd.randrange(6) - (3 if seed == 2 else 0) for _ in range(30)]
            lens = [rnd.randrange(1, 15) for _ in range(30)]
            groups = ["s%d" % rnd.randrange(8) for _ in range(30)]
            self.assertEqual(wer.ci(errs, lens, seed=seed), reference_ci(errs, lens, range(30), seed=seed))
            self.assertEqual(wer.ci(errs, lens, groups, seed=seed), reference_ci(errs, lens, groups, seed=seed))
            self.assertEqual(wer.ci(errs, lens, b=200), reference_ci(errs, lens, range(30), b=200))

    def test_deterministic_with_seed(self):
        self.assertEqual(wer.ci(self.errs, self.lens, seed=3), wer.ci(self.errs, self.lens, seed=3))
        self.assertNotEqual(wer.ci(self.errs, self.lens, seed=3), wer.ci(self.errs, self.lens, seed=4))

    def test_contains_point_estimate(self):
        lo, hi = wer.ci(self.errs, self.lens)
        self.assertLessEqual(lo, 100.0 * sum(self.errs) / sum(self.lens))
        self.assertGreaterEqual(hi, 100.0 * sum(self.errs) / sum(self.lens))
        self.assertLess(lo, hi)

    def test_no_errors_gives_zero_interval(self):
        self.assertEqual(wer.ci([0] * 5, [3] * 5), (0.0, 0.0))

    def test_identical_runs_give_zero_paired_difference(self):
        diff = [a - b for a, b in zip(self.errs, self.errs)]
        self.assertEqual(wer.ci(diff, self.lens), (0.0, 0.0))

    def test_one_cluster_per_clip_equals_clip_bootstrap(self):
        groups = ["g%d" % k for k in range(len(self.errs))]
        self.assertEqual(wer.ci(self.errs, self.lens, groups), wer.ci(self.errs, self.lens))

    def test_clusters_sum_their_clips(self):
        # two speakers with identical totals: every resample has the same rate
        self.assertEqual(wer.ci([1, 0, 0, 1], [2, 3, 3, 2], ["a", "a", "b", "b"]), (20.0, 20.0))

    def test_resample_without_words_counts_zero(self):
        self.assertEqual(wer.ci([0], [0]), (0.0, 0.0))


REFS = {"1089-1-0000": "HELLO WORLD", "1089-1-0001": "IT'S A TEST-CASE", "121-2-0000": "MR SMITH PAID TEN DOLLARS",
        "121-2-0001": "MISSING ONE"}
RUN_A = "x/1089-1-0000.f32\t1.0 s\thello world\nx/1089-1-0001.f32\t1.0 s\tits a test case\n" \
        "x/121-2-0000.f32\t1.0 s\tmister smith paid $10\n"
RUN_B = "x/1089-1-0000.f32\t1.0 s\thello word\nx/1089-1-0001.f32\t1.0 s\tit's a test case\n" \
        "x/121-2-0000.f32\t1.0 s\tmister smith paid 10 dollars\n"
DIFF = """a.tsv vs b.tsv: 3 texts differ
  1089-1-0000
    A: hello world
    B: hello word
  1089-1-0001
    A: its a test case
    B: it's a test case
  121-2-0000
    A: mister smith paid $10
    B: mister smith paid 10 dollars
"""
# the output of upstream's wer.py (1687a66) on these files
UPSTREAM = {
    "plain": "normalization: plain\n"
             "a.tsv                                    WER 36.364 % (4 / 11 words), 3 clips, 1 missing\n"
             "b.tsv                                    WER 27.273 % (3 / 11 words), 3 clips, 1 missing\n" + DIFF,
    "whisper": "normalization: whisper\n"
               "a.tsv                                    WER 18.182 % (2 / 11 words), 3 clips, 1 missing\n"
               "b.tsv                                    WER 9.091 % (1 / 11 words), 3 clips, 1 missing\n" + DIFF,
}


class MainTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.d = self.tmp.name
        self.write("refs.json", json.dumps(REFS))
        self.write("a.tsv", RUN_A)
        self.write("b.tsv", RUN_B)

    def tearDown(self):
        self.tmp.cleanup()

    def write(self, name, text):
        with open(os.path.join(self.d, name), "w", encoding="utf-8") as f:
            f.write(text)

    def run_main(self, *args):
        argv = ["wer.py", "--refs", os.path.join(self.d, "refs.json")] + list(args)
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            old, sys.argv = sys.argv, argv
            try:
                wer.main()
            finally:
                sys.argv = old
        return out.getvalue()

    def runs(self):
        return [os.path.join(self.d, "a.tsv"), os.path.join(self.d, "b.tsv")]

    def test_plain_and_whisper_output_unchanged(self):
        for norm, expected in UPSTREAM.items():
            self.assertEqual(self.run_main("--norm", norm, *self.runs()), expected)

    def test_default_norm_is_whisper(self):
        self.assertEqual(self.run_main(*self.runs()), UPSTREAM["whisper"])

    def test_ci_adds_lines_deterministically(self):
        out = self.run_main("--norm", "plain", "--ci", *self.runs())
        self.assertEqual(out, self.run_main("--norm", "plain", "--ci", *self.runs()))
        lines = out.splitlines()
        self.assertEqual(lines[1], UPSTREAM["plain"].splitlines()[1])
        self.assertRegex(lines[2], r"^  95 % CI [\d.]+ to [\d.]+ % \(clips\), [\d.]+ to [\d.]+ % "
                                   r"\(2 speakers, too few: unreliable\)$")
        self.assertRegex(out, r"a\.tsv vs b\.tsv: 3 texts differ, WER difference \+9\.091 %, 95 % CI "
                              r"-?[\d.]+ to -?[\d.]+ % \(clips\), -?[\d.]+ to -?[\d.]+ % "
                              r"\(2 speakers, too few: unreliable\)\n")

    def test_ci_values_clips_and_speakers(self):
        # SPEAKER_ERRS as runs: A wrong on both clips of speakers s0 to s9, B right everywhere
        ids = ["%s-1-%d" % (g, k) for k, g in enumerate(SPEAKERS)]
        self.write("refs.json", json.dumps({i: "OUI" for i in ids}))
        self.write("a.tsv", "".join("%s.f32\t1 s\t%s\n" % (i, "NON" if e else "OUI")
                                    for i, e in zip(ids, SPEAKER_ERRS)))
        self.write("b.tsv", "".join("%s.f32\t1 s\tOUI\n" % i for i in ids))
        lines = self.run_main("--norm", "plain", "--ci", "--show", "0", *self.runs()).splitlines()
        clips = reference_ci(SPEAKER_ERRS, [1] * 40, range(40))
        speakers = reference_ci(SPEAKER_ERRS, [1] * 40, SPEAKERS)
        self.assertNotEqual(clips, speakers)   # (35, 65) and (25, 70) with seed 0
        bounds = "%.2f to %.2f %% (clips), %.2f to %.2f %% (20 speakers)" % (clips + speakers)
        self.assertEqual(lines[2], "  95 % CI " + bounds)
        self.assertEqual(lines[4], "  95 % CI 0.00 to 0.00 % (clips), 0.00 to 0.00 % (20 speakers)")
        self.assertEqual(lines[5], "a.tsv vs b.tsv: 20 texts differ, WER difference +50.000 %, 95 % CI " + bounds)

    def test_fr_adds_accent_free_wer_and_cer(self):
        self.write("refs.json", json.dumps({"1_1_1": "où est l'été", "1_1_2": "à demain"}))
        self.write("a.tsv", "1_1_1.f32\t1 s\tou est l’ete\n1_1_2.f32\t1 s\tà demain\n")
        out = self.run_main("--norm", "fr", os.path.join(self.d, "a.tsv"))
        self.assertEqual(out.splitlines()[0], "normalization: fr")
        self.assertIn("WER 33.333 % (2 / 6 words), 2 clips", out)
        # whole words: "où est l'été" and "à demain", 2 of 5 wrong;
        # characters: "où est l' été" and "à demain", 21, 3 substituted
        self.assertIn("  WER with elisions and hyphens whole 40.000 %, without accents 0.000 %, CER 14.286 %", out)

    def test_fr_whole_words_wer(self):
        self.write("refs.json", json.dumps({"1_1_1": "l'homme dit-il"}))
        self.write("a.tsv", "1_1_1.f32\t1 s\tL’homme dit il.\n")
        out = self.run_main("--norm", "fr", os.path.join(self.d, "a.tsv"))
        self.assertIn("WER 0.000 % (0 / 4 words)", out)
        self.assertIn("  WER with elisions and hyphens whole 100.000 %,", out)

    def test_whisper_missing_package_message(self):
        saved = sys.modules.get("whisper_normalizer.english")
        sys.modules["whisper_normalizer.english"] = None
        try:
            with self.assertRaises(SystemExit) as e:
                self.run_main(*self.runs())
            self.assertIn("pip install whisper-normalizer", str(e.exception))
        finally:
            if saved is None:
                del sys.modules["whisper_normalizer.english"]
            else:
                sys.modules["whisper_normalizer.english"] = saved


if __name__ == "__main__":
    unittest.main()
