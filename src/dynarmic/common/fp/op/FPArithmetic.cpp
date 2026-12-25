/* This file is part of the dynarmic project.
 * SPDX-License-Identifier: 0BSD
 */

#include "dynarmic/common/fp/op/FPArithmetic.h"

#include "dynarmic/common/fp/info.h"
#include "dynarmic/common/fp/process_exception.h"
#include "dynarmic/common/fp/process_nan.h"
#include "dynarmic/common/fp/unpacked.h"

namespace Dynarmic::FP {
namespace {

using Half = FPInfo<u16>;
constexpr int fraction_bits = static_cast<int>(Half::explicit_mantissa_width);
constexpr int subnormal_exponent = Half::exponent_min - fraction_bits;

u16 Invalid(FPCR fpcr, FPSR& fpsr) {
    FPProcessException(FPExc::InvalidOp, fpcr, fpsr);
    return Half::DefaultNaN();
}

u64 Significand(const FPUnpacked& value) {
    return value.mantissa >> (normalized_point_position - fraction_bits);
}

template<bool subtract>
u16 Add(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr) {
    const auto [lhs_type, lhs_sign, lhs_value] = FPUnpack(lhs, fpcr, fpsr);
    const auto [rhs_type, rhs_sign, rhs_value] = FPUnpack(rhs, fpcr, fpsr);
    if (const auto nan = FPProcessNaNs(lhs_type, rhs_type, lhs, rhs, fpcr, fpsr)) {
        return *nan;
    }

    const bool rhs_result_sign = rhs_sign != subtract;
    if (lhs_type == FPType::Infinity) {
        if (rhs_type == FPType::Infinity && lhs_sign != rhs_result_sign) {
            return Invalid(fpcr, fpsr);
        }
        return Half::Infinity(lhs_sign);
    }
    if (rhs_type == FPType::Infinity) {
        return Half::Infinity(rhs_result_sign);
    }

    // Every finite half is an integer multiple of the smallest subnormal.
    // Their sum in those units fits in a signed 64-bit integer.
    const auto scaled = [](const FPUnpacked& op, bool sign) {
        constexpr int point = static_cast<int>(normalized_point_position) + subnormal_exponent;
        const s64 magnitude = static_cast<s64>(op.mantissa >> (point - op.exponent));
        return sign ? -magnitude : magnitude;
    };
    const s64 result = scaled(lhs_value, lhs_sign) + scaled(rhs_value, rhs_result_sign);
    if (result == 0) {
        const bool matching_zeros = lhs_type == FPType::Zero && rhs_type == FPType::Zero && lhs_sign == rhs_result_sign;
        return Half::Zero(matching_zeros ? lhs_sign : fpcr.RMode() == RoundingMode::TowardsMinusInfinity);
    }
    const u64 magnitude = static_cast<u64>(result < 0 ? -result : result);
    return FPRound<u16>(ToNormalized(result < 0, subnormal_exponent, magnitude), fpcr, fpsr);
}

template<bool extended>
u16 Multiply(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr) {
    const auto [lhs_type, lhs_sign, lhs_value] = FPUnpack(lhs, fpcr, fpsr);
    const auto [rhs_type, rhs_sign, rhs_value] = FPUnpack(rhs, fpcr, fpsr);
    if (const auto nan = FPProcessNaNs(lhs_type, rhs_type, lhs, rhs, fpcr, fpsr)) {
        return *nan;
    }

    const bool sign = lhs_sign != rhs_sign;
    const bool infinity = lhs_type == FPType::Infinity || rhs_type == FPType::Infinity;
    const bool zero = lhs_type == FPType::Zero || rhs_type == FPType::Zero;
    if (infinity && zero) {
        if constexpr (extended) {
            return 0x4000 | Half::Zero(sign);  // Signed 2.0
        }
        return Invalid(fpcr, fpsr);
    }
    if (infinity) {
        return Half::Infinity(sign);
    }
    if (zero) {
        return Half::Zero(sign);
    }

    const u64 product = Significand(lhs_value) * Significand(rhs_value);
    const int exponent = lhs_value.exponent + rhs_value.exponent - 2 * fraction_bits;
    return FPRound<u16>(ToNormalized(sign, exponent, product), fpcr, fpsr);
}

template<bool maximum, bool numeric>
u16 MinMax(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr) {
    const auto [lhs_type, lhs_sign, lhs_value] = FPUnpack(lhs, fpcr, fpsr);
    const auto [rhs_type, rhs_sign, rhs_value] = FPUnpack(rhs, fpcr, fpsr);
    const u16 lhs_number = lhs_type == FPType::Zero ? Half::Zero(lhs_sign) : lhs;
    const u16 rhs_number = rhs_type == FPType::Zero ? Half::Zero(rhs_sign) : rhs;

    if constexpr (numeric) {
        const auto is_number = [](FPType type) { return type != FPType::QNaN && type != FPType::SNaN; };
        if (lhs_type == FPType::QNaN && is_number(rhs_type)) {
            return rhs_number;
        }
        if (rhs_type == FPType::QNaN && is_number(lhs_type)) {
            return lhs_number;
        }
    }
    if (const auto nan = FPProcessNaNs(lhs_type, rhs_type, lhs, rhs, fpcr, fpsr)) {
        return *nan;
    }

    // This orders numeric encodings from -infinity to +infinity, with
    // negative zero before positive zero as required by min and max.
    const auto ordered = [](u16 bits) {
        return static_cast<u16>(bits & Half::sign_mask ? ~bits : bits | Half::sign_mask);
    };
    const bool lhs_first = ordered(lhs_number) < ordered(rhs_number);
    return lhs_first != maximum ? lhs_number : rhs_number;
}

}  // namespace

u16 FPAdd(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr) {
    return Add<false>(lhs, rhs, fpcr, fpsr);
}

u16 FPSub(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr) {
    return Add<true>(lhs, rhs, fpcr, fpsr);
}

u16 FPMul(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr) {
    return Multiply<false>(lhs, rhs, fpcr, fpsr);
}

u16 FPMulX(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr) {
    return Multiply<true>(lhs, rhs, fpcr, fpsr);
}

u16 FPDiv(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr) {
    const auto [lhs_type, lhs_sign, lhs_value] = FPUnpack(lhs, fpcr, fpsr);
    const auto [rhs_type, rhs_sign, rhs_value] = FPUnpack(rhs, fpcr, fpsr);
    if (const auto nan = FPProcessNaNs(lhs_type, rhs_type, lhs, rhs, fpcr, fpsr)) {
        return *nan;
    }

    const bool sign = lhs_sign != rhs_sign;
    const bool lhs_infinite = lhs_type == FPType::Infinity;
    const bool rhs_infinite = rhs_type == FPType::Infinity;
    const bool lhs_zero = lhs_type == FPType::Zero;
    const bool rhs_zero = rhs_type == FPType::Zero;
    if ((lhs_infinite && rhs_infinite) || (lhs_zero && rhs_zero)) {
        return Invalid(fpcr, fpsr);
    }
    if (lhs_infinite) {
        return Half::Infinity(sign);
    }
    if (rhs_zero) {
        FPProcessException(FPExc::DivideByZero, fpcr, fpsr);
        return Half::Infinity(sign);
    }
    if (lhs_zero || rhs_infinite) {
        return Half::Zero(sign);
    }

    // Keep guard bits for a quotient between 1/2 and 2. Fold its remainder
    // into a sticky bit so the shared rounding path also handles subnormals.
    constexpr int quotient_fraction_bits = fraction_bits + 2;
    const u64 dividend = Significand(lhs_value) << quotient_fraction_bits;
    const u64 divisor = Significand(rhs_value);
    const u64 quotient = ((dividend / divisor) << 1) | (dividend % divisor != 0);
    const int exponent = lhs_value.exponent - rhs_value.exponent - quotient_fraction_bits - 1;
    return FPRound<u16>(ToNormalized(sign, exponent, quotient), fpcr, fpsr);
}

u16 FPMax(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr) {
    return MinMax<true, false>(lhs, rhs, fpcr, fpsr);
}

u16 FPMin(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr) {
    return MinMax<false, false>(lhs, rhs, fpcr, fpsr);
}

u16 FPMaxNumeric(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr) {
    return MinMax<true, true>(lhs, rhs, fpcr, fpsr);
}

u16 FPMinNumeric(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr) {
    return MinMax<false, true>(lhs, rhs, fpcr, fpsr);
}

}  // namespace Dynarmic::FP
