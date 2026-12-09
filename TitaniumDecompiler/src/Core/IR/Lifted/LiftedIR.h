#pragma once

#include "Core/Types.h"
#include "Instruction.h"

namespace TitaniumDecompiler::Lifted {

struct BasicBlock {
    BlockId id = InvalidBlockId;
    std::vector<Instruction> instructions;
};
}  // namespace TitaniumDecompiler::Lifted
