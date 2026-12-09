#pragma once

#include <vector>

#include "Core/Types.h"

namespace TitaniumDecompiler {
struct CFG {
    std::vector<BasicBlock> Blocks;
    BlockId EntryBlock = InvalidBlockId;
};
}  // namespace TitaniumDecompiler
