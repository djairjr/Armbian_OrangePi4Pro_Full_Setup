#!/usr/bin/env python3
"""Generates one-change-at-a-time float16 shader variants (v_<name>.comp) for the vendor f16sop field study.
a = v[i], c = v[i+32], d = v[i+16] (all float16)."""
V = {
 "add": "a + c", "add_swap": "c + a", "sub": "a - c", "rsub": "c - a", "negadd": "-a + c", "addneg": "a + (-c)",
 "add_k": "a + float16_t(0.5)", "add_same": "a + a", "add_abs": "abs(a) + c", "add_sat": "clamp(a + c, float16_t(0.0), float16_t(1.0))",
 "mul": "a * c", "mul_swap": "c * a", "mul_k": "a * float16_t(0.5)", "mul_neg": "-a * c", "mul_abs": "abs(a) * c", "mul_sat": "clamp(a * c, float16_t(0.0), float16_t(1.0))",
 "mad": "a * c + d", "mad_sub": "a * c - d", "mad_nmul": "-(a * c) + d", "mad_abs": "abs(a) * c + d", "mad_k": "a * c + float16_t(0.5)", "mad_swap": "c * a + d",
 "mad_negc": "a * (-c) + d", "sat": "clamp(a, float16_t(0.0), float16_t(1.0))", "abs": "abs(a)", "negabs": "-abs(a)",
}
HEAD = """#version 450
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_shader_16bit_storage : require
layout(local_size_x = 32) in;
layout(std430, binding = 0) buffer B { float16_t v[]; } b;
void main() {
    uint i = gl_GlobalInvocationID.x;
    float16_t a = b.v[i], c = b.v[i + 32], d = b.v[i + 16];
    b.v[i + 64] = %s;
}
"""
for n, e in V.items():
    open(f"f16_v_{n}.comp", "w").write(HEAD % e)
print(len(V), "variants")
