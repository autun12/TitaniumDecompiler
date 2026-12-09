#pragma once

#include "CFG.h"
#include "Core/Types.h"

namespace TitaniumDecompiler {
class CFGNormalizer {
public:
    CFG Normalize(const CFG& cfg);

private:
    void RemoveUnreachableBlocks(CFG& cfg);
    void RemoveDuplicateEdges(CFG& cfg);
    void RemoveEmptyBlocks(CFG& cfg);
    void MergeLinearBlocks(CFG& cfg);
    std::vector<BlockId> ResolveEmptyBlock(const CFG& cfg,
                                           BlockId blockId) const;
    void RebuildBlockIds(CFG& cfg);
};
}  // namespace TitaniumDecompiler
