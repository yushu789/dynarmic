/* This file is part of the dynarmic project.
 * Copyright (c) 2019 MerryMage
 * SPDX-License-Identifier: 0BSD
 */

#pragma once

#include <mcl/stdint.hpp>

namespace Dynarmic::FP {

class FPCR;
class FPSR;

template<typename FPT>
bool FPCompareEQ(FPT lhs, FPT rhs, FPCR fpcr, FPSR& fpsr);

bool FPCompareGE(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr);

bool FPCompareGT(u16 lhs, u16 rhs, FPCR fpcr, FPSR& fpsr);

}  // namespace Dynarmic::FP
