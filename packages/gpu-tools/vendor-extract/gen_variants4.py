#!/usr/bin/env python3
"""Fourth batch: (1) .ONEMINUS in positions that do not commute with another term, (2) both outputs j and k used
(f16vec2 result), which needs more than four sources (S4, S5).  Operands p..x = v[(i&7) + 8*k], k = 0..7."""
LOADS = """    uint i = gl_GlobalInvocationID.x;
    uint j = i & 7u;
    float16_t p = b.v[j], q = b.v[j + 8u], r = b.v[j + 16u], s = b.v[j + 24u];
    float16_t t = b.v[j + 32u], u = b.v[j + 40u], w = b.v[j + 48u], x = b.v[j + 56u];
"""
HEAD = """#version 450
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_shader_16bit_storage : require
layout(local_size_x = 32) in;
layout(std430, binding = 0) buffer B { float16_t v[]; } b;
layout(std430, binding = 0) buffer B2 { f16vec2 v2[]; } b2;
void main() {
""" + LOADS
S = {  # name: statement(s) storing the result
 "om_mad":   "b.v[i + 64u] = p*(1.0hf - q) + r;",
 "om_mad_b": "b.v[i + 64u] = (1.0hf - p)*q + r;",
 "om_mad_c": "b.v[i + 64u] = p*q + (1.0hf - r);",
 "om_mul":   "b.v[i + 64u] = p*(1.0hf - q);",
 "jk_add":   "b2.v2[32u + (i & 31u)] = f16vec2(p + q, r + s);",
 "jk_mul":   "b2.v2[32u + (i & 31u)] = f16vec2(p * q, r * s);",
 "jk_mad":   "b2.v2[32u + (i & 31u)] = f16vec2(p*q + r, s*t + u);",
 "jk_four":  "b2.v2[32u + (i & 31u)] = f16vec2(p*q + r*s, t*u + w*x);",
 "jk_sat":   "b2.v2[32u + (i & 31u)] = clamp(f16vec2(p*q + r, s*t + u), 0.0hf, 1.0hf);",
 "jk_sub":   "b2.v2[32u + (i & 31u)] = f16vec2(p*q - r, s*t - u);",
}
for n, st in S.items():
    open(f"f16_y_{n}.comp", "w").write(HEAD + "    " + st + "\n}\n")
print(len(S), "variants")
