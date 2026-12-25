/* This file is part of the dynarmic project.
 * SPDX-License-Identifier: 0BSD
 */

#pragma once

#include <mcl/stdint.hpp>

namespace Dynarmic::FP {

class FPCR;
class FPSR;

u16 FPSqrt16(u16 operand, FPCR fpcr, FPSR& fpsr);

}  // namespace Dynarmic::FP
