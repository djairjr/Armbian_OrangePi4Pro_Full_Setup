#!/usr/bin/env python3
"""Second batch of float16 variants for the vendor f16sop field study: operand kinds and expression shapes.
a = v[i], c = v[i+32], d = v[i+16] (registers from storage); k0/k1 = push constants; s = shared memory."""
HEAD = """#version 450
#extension GL_EXT_shader_explicit_arithmetic_types_float16 : require
#extension GL_EXT_shader_16bit_storage : require
layout(local_size_x = 32) in;
layout(std430, binding = 0) buffer B { float16_t v[]; } b;
layout(push_constant) uniform P { float16_t k0; float16_t k1; } p;
shared float16_t s[32];
void main() {
    uint i = gl_GlobalInvocationID.x;
    float16_t a = b.v[i], c = b.v[i + 32], d = b.v[i + 16];
    float16_t k0 = p.k0, k1 = p.k1;
    s[i & 31u] = c; barrier();
    float16_t sh = s[(i + 1u) & 31u];
    b.v[i + 64] = %s;
}
"""
V = {}
for n, k in [("0","0.0"),("1","1.0"),("2","2.0"),("m1","-1.0"),("q","0.25"),("3","3.0"),("t","0.1"),("h","100.0"),("big","65504.0"),("tiny","0.00006103515625")]:
    V["addk_"+n] = f"a + float16_t({k})"
    V["mulk_"+n] = f"a * float16_t({k})"
V.update({
 "add_push": "a + k0", "mul_push": "a * k0", "mad_push1": "a * k0 + c", "mad_push2": "a * c + k0", "mad_push3": "a * k0 + k1",
 "add_shared": "a + sh", "mul_shared": "a * sh", "mad_shared1": "a * sh + c", "mad_shared2": "a * c + sh",
 "add_pushshared": "k0 + sh", "mad_3kinds": "a * k0 + sh",
 "mad_kk": "a * float16_t(2.0) + float16_t(3.0)", "mad_k_reg": "a * float16_t(2.0) + c",
 "chain_addadd": "(a + c) + d", "chain_addmul": "(a + c) * d", "chain_muladd2": "a * c + d * a", "chain_mulmul": "a * c * d",
 "sq": "a * a", "sq_add": "a * a + c", "sub_same": "a - a", "mad_same": "a * a + a",
 "fma_fn": "fma(a, c, d)", "mix_fn": "mix(a, c, d)", "mad_negd": "a * c - d * a",
 "add_sat_neg": "clamp(-a + c, float16_t(0.0), float16_t(1.0))", "mad_sat_abs": "clamp(abs(a) * c + d, float16_t(0.0), float16_t(1.0))",
 "negmad": "-(a * c + d)", "absmad": "abs(a * c + d)", "mad_absd": "a * c + abs(d)", "mad_negabsd": "a * c - abs(d)",
 "mad_absall": "abs(a) * abs(c) + abs(d)", "mad_negall": "-a * -c + -d",
})
for n, e in V.items():
    open(f"f16_w_{n}.comp", "w").write(HEAD % e)
print(len(V), "variants")
