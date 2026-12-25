/* This file is part of the dynarmic project.
 * SPDX-License-Identifier: 0BSD
 */

#pragma once

#include <mcl/stdint.hpp>

namespace Dynarmic::FP {

class FPCR;
class FPSR;

u16 FPAdd(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr);
u16 FPSub(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr);
u16 FPMul(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr);
u16 FPMulX(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr);
u16 FPDiv(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr);
u16 FPMax(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr);
u16 FPMin(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr);
u16 FPMaxNumeric(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr);
u16 FPMinNumeric(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr);

}  // namespace Dynarmic::FP
