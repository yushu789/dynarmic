/* This file is part of the dynarmic project.
 * SPDX-License-Identifier: 0BSD
 */

#include "dynarmic/common/fp/op/FPSqrt.h"

#include "dynarmic/common/fp/info.h"
#include "dynarmic/common/fp/process_exception.h"
#include "dynarmic/common/fp/process_nan.h"
#include "dynarmic/common/fp/unpacked.h"

namespace Dynarmic::FP {

u16 FPSqrt16(u16 operand, FPCR fpcr, FPSR& fpsr) {
    using Info = FPInfo<u16>;
    const auto [type, sign, value] = FPUnpack(operand, fpcr, fpsr);
    if (type == FPType::SNaN || type == FPType::QNaN) {
        return FPProcessNaN(type, operand, fpcr, fpsr);
    }
    if (type == FPType::Zero) {
        return Info::Zero(sign);
    }
    if (sign) {
        FPProcessException(FPExc::InvalidOp, fpcr, fpsr);
        return Info::DefaultNaN();
    }
    if (type == FPType::Infinity) {
        return operand;
    }

    // Bring the exponent to an even value and compute the root through its
    // first discarded bit. Its integer remainder supplies the sticky bit.
    constexpr size_t fraction_bits = Info::explicit_mantissa_width;
    constexpr size_t root_fraction_bits = fraction_bits + 1;
    const int odd_exponent = value.exponent & 1;
    const u32 significand = static_cast<u32>(value.mantissa >> (normalized_point_position - fraction_bits));
    const u32 radicand = significand << (2 * root_fraction_bits - fraction_bits + odd_exponent);
    u32 root = 0;
    for (u32 bit = 1u << root_fraction_bits; bit != 0; bit >>= 1) {
        const u32 candidate = root | bit;
        if (candidate * candidate <= radicand) {
            root = candidate;
        }
    }
    const u64 root_with_sticky = (root << 1) | (root * root != radicand);
    return FPRound<u16>(ToNormalized(false, (value.exponent - odd_exponent) / 2 - static_cast<int>(root_fraction_bits + 1), root_with_sticky), fpcr, fpsr);
}

}  // namespace Dynarmic::FP
