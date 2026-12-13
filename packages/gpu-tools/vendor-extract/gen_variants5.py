#!/usr/bin/env python3
"""Fifth batch: (1) the element selector. A 32-bit word holding two halves is loaded once (uint) and unpacked, so both
halves sit in ONE register and the element used is known (x = low half, y = high half). (2) the modifiers of the z term
(ZABS, ZCLAMP in Imagination's Instruction Modifiers table): z = min(s1, 1 - s0) with abs / clamp on its operands."""
HEAD = """#version 450
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_shader_16bit_storage : require
#extension GL_AMD_gpu_shader_half_float : require
layout(local_size_x = 32) in;
layout(std430, binding = 0) buffer B { float16_t v[]; } b;
layout(std430, binding = 0) buffer B2 { uint w[]; } b2;
void main() {
    uint i = gl_GlobalInvocationID.x;
    uint j = i & 7u;
    float16_t p = b.v[j], q = b.v[j + 8u], r = b.v[j + 16u], s = b.v[j + 24u];
    f16vec2 h = unpackFloat2x16(b2.w[j + 4u]);
    f16vec2 g = unpackFloat2x16(b2.w[j + 12u]);
"""
S = {
 "el_x_add":  "b.v[i + 64u] = h.x + p;",
 "el_y_add":  "b.v[i + 64u] = h.y + p;",
 "el_x_mad":  "b.v[i + 64u] = h.x * p + q;",
 "el_y_mad":  "b.v[i + 64u] = h.y * p + q;",
 "el_xy_mul": "b.v[i + 64u] = h.x * h.y;",
 "el_xy_mad": "b.v[i + 64u] = h.x * g.y + g.x * h.y;",
 "z_abs_q":   "b.v[i + 64u] = p * min(abs(q), 1.0hf - r);",
 "z_abs_r":   "b.v[i + 64u] = p * min(q, 1.0hf - abs(r));",
 "z_sat_q":   "b.v[i + 64u] = p * min(clamp(q, 0.0hf, 1.0hf), 1.0hf - r);",
 "z_sat_r":   "b.v[i + 64u] = p * min(q, 1.0hf - clamp(r, 0.0hf, 1.0hf));",
}
for n, st in S.items():
    open(f"f16_z_{n}.comp", "w").write(HEAD + "    " + st + "\n}\n")
print(len(S), "variants")
