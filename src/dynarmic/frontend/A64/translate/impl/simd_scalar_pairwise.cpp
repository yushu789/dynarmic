/* This file is part of the dynarmic project.
 * Copyright (c) 2018 MerryMage
 * SPDX-License-Identifier: 0BSD
 */

#include "dynarmic/frontend/A64/translate/impl/impl.h"

namespace Dynarmic::A64 {
namespace {
template<typename Operation>
bool FPPairwise(TranslatorVisitor& v, size_t esize, Vec Vn, Vec Vd, Operation fn) {
#if !defined(_M_X64) && !defined(__x86_64__)
    if (esize == 16) {
        return v.UnallocatedEncoding();
    }
#endif
    const IR::U128 operand = v.V(128, Vn);
    const IR::UAny lhs = v.ir.VectorGetElement(esize, operand, 0);
    const IR::UAny rhs = v.ir.VectorGetElement(esize, operand, 1);
    v.V_scalar(esize, Vd, (v.ir.*fn)(lhs, rhs));
    return true;
}
}  // Anonymous namespace

bool TranslatorVisitor::ADDP_pair(Imm<2> size, Vec Vn, Vec Vd) {
    if (size != 0b11) {
        return ReservedValue();
    }

    const IR::U64 operand1 = ir.VectorGetElement(64, V(128, Vn), 0);
    const IR::U64 operand2 = ir.VectorGetElement(64, V(128, Vn), 1);
    const IR::U128 result = ir.ZeroExtendToQuad(ir.Add(operand1, operand2));
    V(128, Vd, result);
    return true;
}

bool TranslatorVisitor::FADDP_pair_1(Vec Vn, Vec Vd) {
    return FPPairwise(*this, 16, Vn, Vd, &IREmitter::FPAdd);
}

bool TranslatorVisitor::FADDP_pair_2(bool size, Vec Vn, Vec Vd) {
    return FPPairwise(*this, size ? 64 : 32, Vn, Vd, &IREmitter::FPAdd);
}

bool TranslatorVisitor::FMAXNMP_pair_1(Vec Vn, Vec Vd) {
    return FPPairwise(*this, 16, Vn, Vd, &IREmitter::FPMaxNumeric);
}

bool TranslatorVisitor::FMAXNMP_pair_2(bool sz, Vec Vn, Vec Vd) {
    return FPPairwise(*this, sz ? 64 : 32, Vn, Vd, &IREmitter::FPMaxNumeric);
}

bool TranslatorVisitor::FMAXP_pair_1(Vec Vn, Vec Vd) {
    return FPPairwise(*this, 16, Vn, Vd, &IREmitter::FPMax);
}

bool TranslatorVisitor::FMAXP_pair_2(bool sz, Vec Vn, Vec Vd) {
    return FPPairwise(*this, sz ? 64 : 32, Vn, Vd, &IREmitter::FPMax);
}

bool TranslatorVisitor::FMINNMP_pair_1(Vec Vn, Vec Vd) {
    return FPPairwise(*this, 16, Vn, Vd, &IREmitter::FPMinNumeric);
}

bool TranslatorVisitor::FMINNMP_pair_2(bool sz, Vec Vn, Vec Vd) {
    return FPPairwise(*this, sz ? 64 : 32, Vn, Vd, &IREmitter::FPMinNumeric);
}

bool TranslatorVisitor::FMINP_pair_1(Vec Vn, Vec Vd) {
    return FPPairwise(*this, 16, Vn, Vd, &IREmitter::FPMin);
}

bool TranslatorVisitor::FMINP_pair_2(bool sz, Vec Vn, Vec Vd) {
    return FPPairwise(*this, sz ? 64 : 32, Vn, Vd, &IREmitter::FPMin);
}
}  // namespace Dynarmic::A64
