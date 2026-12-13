#!/usr/bin/env python3
"""Third batch of float16 variants for the vendor f16sop study, driven by Imagination's F16SOP reference
(docs.imgtec.com, PowerVR Instruction Set Reference, F16SOP):  j = (a*e) jop (b*f),  k = (c*g) kop (d*h),
jop in {add, sub, min, max, rsub, mad}, .NEG on a..d, .ONEMINUS on e..h, z = min(s1, 1 - s0), elements .E0/.E1.
Each variant tests one prediction.  Operands: p..w = v[(i&7) + 8*k], k = 0..7 (inputs 0..63, output at i+64)."""
HEAD = """#version 450
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_shader_16bit_storage : require
layout(local_size_x = 32) in;
layout(std430, binding = 0) buffer B { float16_t v[]; } b;
layout(std430, binding = 0) buffer B2 { f16vec2 v2[]; } b2;
void main() {
    uint i = gl_GlobalInvocationID.x;
    uint j = i & 7u;
    float16_t p = b.v[j], q = b.v[j + 8u], r = b.v[j + 16u], s = b.v[j + 24u];
    float16_t t = b.v[j + 32u], u = b.v[j + 40u], w = b.v[j + 48u], x = b.v[j + 56u];
    f16vec2 pq = b2.v2[j], rs = b2.v2[j + 8u];
    b.v[i + 64u] = %s;
}
"""
H1 = "float16_t(1.0)"
V = {
 # jop selection (prediction: add=0 sub=1 min=2 max=3 rsub=4 in byte 4 bits 2:0)
 "pq_rs_add": "p*q + r*s", "pq_rs_sub": "p*q - r*s", "pq_rs_rsub": "r*s - p*q",
 "pq_rs_min": "min(p*q, r*s)", "pq_rs_max": "max(p*q, r*s)",
 # .NEG per operand a..d (prediction: byte 8 bits 0..3 in the order a,b,c,d)
 "neg_a": "(-p)*q + r*s", "neg_b": "p*q + (-r)*s", "neg_e": "p*(-q) + r*s", "neg_f": "p*q + r*(-s)",
 # abs per operand (prediction: byte 9 bits)
 "abs_p": "abs(p)*q + r*s", "abs_q": "p*abs(q) + r*s", "abs_r": "p*q + abs(r)*s", "abs_s": "p*q + r*abs(s)",
 # .ONEMINUS per multiplier e..h (prediction: selector value changes, 9 = zero.oneminus)
 "om_q": "p*(1.0hf - q) + r*s", "om_s": "p*q + r*(1.0hf - s)", "om_p_only": "(1.0hf - p)*q + r*s",
 "om_pq": "p*(1.0hf - q) + r*(1.0hf - s)",
 # z = min(s1, 1 - s0)
 "z_min": "p * min(q, 1.0hf - r)",
 # six distinct sources (S0..S5) in one group
 "six": "p*q + r*s + t*u",
 "five": "p*q + r*s + t",
 "four_reg_only": "p*q + r*s",
 # output clamp on each side
 "sat_pq_rs": "clamp(p*q + r*s, 0.0hf, 1.0hf)",
 # elements E0 / E1 of a packed register
 "e0e1_a": "pq.x * rs.y + rs.x * pq.y", "e0_only": "pq.x * rs.x + pq.x", "e1_only": "pq.y * rs.y + pq.y",
 "e1_add": "pq.y + rs.x", "e1_mul": "pq.y * rs.x",
 # mad form (jop == mad: a*e+v)
 "mad_vwxy": "p*q + r", "mad_two": "p*q + r + s*t",
 # constants as multipliers and addends
 "k_mul_add": "p*0.5hf + r*s", "k_two_terms": "p*2.0hf + q*0.5hf", "k_one": "p + q",
}
for n, e in V.items():
    open(f"f16_x_{n}.comp", "w").write(HEAD % e)
print(len(V), "variants")
