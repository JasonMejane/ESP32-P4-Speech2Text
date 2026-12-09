"""Puts the fork's tools/eval on sys.path, so the tests import wer.py and get_mls.py from it.

PIEASR_EVAL overrides the default: the french-wer worktree next to this repo.
"""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
DEFAULT = os.path.normpath(os.path.join(HERE, "..", "..", "..", "pieasr-worktrees", "french-wer", "tools", "eval"))
EVAL = os.environ.get("PIEASR_EVAL", DEFAULT)
if EVAL not in sys.path:
    sys.path.insert(0, EVAL)
