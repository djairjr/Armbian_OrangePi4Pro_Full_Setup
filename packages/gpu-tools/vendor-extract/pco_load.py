"""Loads the PCO ISA definitions (pco_isa.py, pco_map.py) of a Mesa tree and records what the decoder needs:
the field mappings of every bit_struct and, for every group_map, its header values and encoded ops per phase."""
import os, sys

PCO_DIR = os.environ.get("PCO_DIR", "/srv/OrangePi4Pro/mesa-rebase/mesa-a18/src/imagination/pco")
sys.path.insert(0, PCO_DIR)
sys.dont_write_bytecode = True

import pco_pygen_common as C

_orig_bit_struct = C.bit_struct
def _bit_struct(name, bit_set, field_mappings, data=None):
    bs = _orig_bit_struct(name, bit_set, field_mappings, data)
    bs.mappings = field_mappings
    return bs
C.bit_struct = _bit_struct

import pco_isa  # noqa: E402  (must come after the patch)

GM_LOG = []
src = open(os.path.join(PCO_DIR, "pco_map.py")).read()
hdr = "def group_map(op, hdr, enc_ops, srcs=[], iss=[], dests=[]):\n"
assert hdr in src
src = src.replace(hdr, hdr + "   GM_LOG.append((op.name, hdr[0].bsname, [(k, v) for k, v in hdr[1]], list(enc_ops)))\n")
ns = {"GM_LOG": GM_LOG, "__name__": "pco_map_exec"}
exec(compile(src, "pco_map.py", "exec"), ns)
ENCODE_MAPS = ns["encode_maps"]
