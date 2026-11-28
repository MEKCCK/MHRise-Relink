#include "shader_recompiler/frontend/maxwell/translate/impl/impl.h"

#include <array>
#include <cassert>
#include <cstdio>
#include <cstdlib>

namespace {
class UnusedEnvironment final : public Shader::Environment {
public:
    u64 ReadInstruction(u32) override { std::abort(); }
    u32 ReadCbufValue(u32, u32) override { std::abort(); }
    Shader::TextureType ReadTextureType(u32) override { std::abort(); }
    Shader::TexturePixelFormat ReadTexturePixelFormat(u32) override { std::abort(); }
    bool IsTexturePixelFormatInteger(u32) override { std::abort(); }
    u32 ReadViewportTransformState() override { std::abort(); }
    u32 TextureBoundBuffer() const override { std::abort(); }
    u32 LocalMemorySize() const override { std::abort(); }
    u32 SharedMemorySize() const override { std::abort(); }
    std::array<u32, 3> WorkgroupSize() const override { std::abort(); }
    bool HasHLEMacroState() const override { std::abort(); }
    std::optional<Shader::ReplaceConstant> GetReplaceConstBuffer(u32, u32) override {
        std::abort();
    }
    void Dump(u64, u64) override { std::abort(); }
};

using Visitor = Shader::Maxwell::TranslatorVisitor;
using Shader::IR::Opcode;

void check(void (Visitor::*translate)(u64), u64 instruction, bool integer_negation) {
    UnusedEnvironment env;
    Shader::ObjectPool<Shader::IR::Inst> pool;
    Shader::IR::Block block{pool};
    Visitor visitor{env, block};
    (visitor.*translate)(instruction);
    unsigned negations = 0;
    unsigned conversions = 0;
    for (const auto& inst : block) {
        negations += inst.GetOpcode() == Opcode::INeg32;
        if (integer_negation) {
            assert(inst.GetOpcode() != Opcode::FPNeg32);
            assert(inst.GetOpcode() != Opcode::SelectF32);
            if (inst.GetOpcode() == Opcode::ConvertF32S32) {
                assert(inst.Arg(0).Inst()->GetOpcode() == Opcode::INeg32);
                ++conversions;
            }
        }
    }
    assert(negations == unsigned(integer_negation));
    assert(!integer_negation || conversions == 1);
}
} // namespace

int main() {
    // F32.S32.RN.NEG, destination R0; register R2 / immediate 2 / cbuf offset 8.
    constexpr u64 base = (2ull << 8) | (2ull << 10) | (1ull << 13) |
                         (2ull << 20) | (1ull << 45);
    for (auto translate : {&Visitor::I2F_reg, &Visitor::I2F_cbuf, &Visitor::I2F_imm}) {
        check(translate, base, true);
        check(translate, base & ~(1ull << 45), false); // No negation.
        check(translate, base | (1ull << 49), false); // Absolute value.
        check(translate, base & ~(1ull << 13), false); // Unsigned input.
        for (u64 rounding : {1ull, 2ull, 3ull}) {
            check(translate, base | (rounding << 39), false);
        }
        for (u64 format : {0ull, 1ull, 3ull}) {
            check(translate, (base & ~(3ull << 10)) | (format << 10), false);
        }
        check(translate, (base & ~(3ull << 8)) | (3ull << 8), false); // F64 output.
    }
    std::puts("I2F negation: all operand sources and modifier boundaries passed");
}
