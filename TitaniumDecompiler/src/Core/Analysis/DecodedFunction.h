#pragma once

#include <string>
#include <vector>

#include "Core/CFG/CFG.h"
#include "Core/Disassembly/DecodedInsn.h"

namespace TitaniumDecompiler {

struct DecodedFunction {
    std::string name;

    std::vector<DecodedInsn> instructions;
    CFG cfg;
};
}  // namespace TitaniumDecompiler
