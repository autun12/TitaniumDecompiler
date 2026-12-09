#pragma once

#include <vector>

#include "CFG.h"
#include "Core/Disassembly/DecodedInsn.h"
#include "Core/Types.h"

namespace TitaniumDecompiler {
class CFGBuilder {
public:
    CFG Build(const std::vector<DecodedInsn>& instructions);

private:
    std::vector<InstructionId> FindLeaders(
        const std::vector<DecodedInsn>& instructions);

    std::vector<BasicBlock> BuildBlocks(
        const std::vector<DecodedInsn>& instructions,
        const std::vector<InstructionId>& leaders);

    void BuildEdges(const std::vector<DecodedInsn>& instructions,
                    std::vector<BasicBlock>& blocks);

    void AddEdge(BasicBlock& from, BasicBlock& to);

    std::vector<uint64_t> GetBranchTargets(
        const DecodedInsn& instruction) const;
};
}  // namespace TitaniumDecompiler
