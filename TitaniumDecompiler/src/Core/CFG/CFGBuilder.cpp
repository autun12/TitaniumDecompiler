#include "CFGBuilder.h"

#include <algorithm>
#include <unordered_map>

#include "Core/Types.h"

namespace TitaniumDecompiler {
CFG CFGBuilder::Build(const std::vector<DecodedInsn>& instructions) {
    CFG cfg;
    if (instructions.empty()) return cfg;

    auto leaders = FindLeaders(instructions);

    std::sort(leaders.begin(), leaders.end());
    cfg.Blocks = BuildBlocks(instructions, leaders);

    if (!cfg.Blocks.empty()) cfg.EntryBlock = cfg.Blocks.front().Id;

    BuildEdges(instructions, cfg.Blocks);

    return cfg;
}

std::vector<InstructionId> CFGBuilder::FindLeaders(
    const std::vector<DecodedInsn>& instructions) {
    std::vector<InstructionId> leaders;
    if (instructions.empty()) return leaders;

    std::unordered_map<uint64_t, InstructionId> addressToInstruction;
    for (InstructionId i = 0;
         i < static_cast<InstructionId>(instructions.size()); ++i) {
        addressToInstruction.emplace(instructions[i].address, i);
    }

    // first instruction is always a leader
    leaders.push_back(0);

    for (InstructionId i = 0;
         i < static_cast<InstructionId>(instructions.size()); ++i) {
        const DecodedInsn& instruction = instructions[i];

        // Branch targets.
        for (const auto& operand : instruction.operands) {
            if (operand.type != OperandType::BranchTarget) continue;

            const auto it = addressToInstruction.find(operand.rawValue);

            if (it != addressToInstruction.end()) {
                leaders.push_back(it->second);
            }
        }

        // Instruction following a control-flow instruction.
        if (instruction.controlFlow != ControlFlowType::None &&
            instruction.controlFlow != ControlFlowType::Call &&
            i + 1 < instructions.size()) {
            leaders.push_back(i + 1);
        }
    }

    std::sort(leaders.begin(), leaders.end());
    leaders.erase(std::unique(leaders.begin(), leaders.end()), leaders.end());

    return leaders;
}

std::vector<BasicBlock> CFGBuilder::BuildBlocks(
    const std::vector<DecodedInsn>& instructions,
    const std::vector<InstructionId>& leaders) {
    std::vector<BasicBlock> blocks;

    for (size_t i = 0; i < leaders.size(); ++i) {
        const InstructionId start = leaders[i];

        const InstructionId end =
            (i + 1 < leaders.size())
                ? leaders[i + 1]
                : static_cast<InstructionId>(instructions.size());

        BasicBlock block;
        block.Id = static_cast<BlockId>(blocks.size());
        block.StartAddr = instructions[start].address;

        for (InstructionId instruction = start; instruction < end;
             ++instruction) {
            block.Instructions.push_back(instruction);
        }

        const InstructionId last = end - 1;
        block.EndAddr = instructions[last].address + instructions[last].length;
        blocks.push_back(std::move(block));
    }

    return blocks;
}

void CFGBuilder::BuildEdges(const std::vector<DecodedInsn>& instructions,
                            std::vector<BasicBlock>& blocks) {
    // Map block start address → block ID.
    std::unordered_map<uint64_t, BlockId> addressToBlock;

    for (const BasicBlock& block : blocks) {
        addressToBlock[block.StartAddr] = block.Id;
    }

    for (size_t i = 0; i < blocks.size(); ++i) {
        BasicBlock& block = blocks[i];

        const InstructionId lastId = block.Instructions.back();

        const DecodedInsn& instruction = instructions[lastId];

        const bool hasFallthrough = i + 1 < blocks.size();

        switch (instruction.controlFlow) {
            case ControlFlowType::None:
                if (hasFallthrough) {
                    AddEdge(block, blocks[i + 1]);
                }
                break;

            case ControlFlowType::ConditionalBranch: {
                // Branch edge(s).
                for (uint64_t target : GetBranchTargets(instruction)) {
                    auto it = addressToBlock.find(target);

                    if (it != addressToBlock.end()) {
                        AddEdge(block, blocks[it->second]);
                    }
                }

                // Conditional branches also fall through.
                if (hasFallthrough) {
                    AddEdge(block, blocks[i + 1]);
                }

                break;
            }

            case ControlFlowType::UnconditionalBranch: {
                for (uint64_t target : GetBranchTargets(instruction)) {
                    auto it = addressToBlock.find(target);

                    if (it != addressToBlock.end()) {
                        AddEdge(block, blocks[it->second]);
                    }
                }

                break;
            }

            case ControlFlowType::Switch: {
                for (uint64_t target : GetBranchTargets(instruction)) {
                    auto it = addressToBlock.find(target);

                    if (it != addressToBlock.end()) {
                        AddEdge(block, blocks[it->second]);
                    }
                }

                break;
            }

            case ControlFlowType::Return:
            case ControlFlowType::Throw:
                // No successors.
                break;

            case ControlFlowType::Call:
                // Depends on how you model calls.
                //
                // Usually a call has a fallthrough edge because
                // execution continues after the call.
                if (hasFallthrough) {
                    AddEdge(block, blocks[i + 1]);
                }
                break;

            case ControlFlowType::IndirectBranch:
                // Cannot necessarily determine the target statically.
                break;
        }
    }
}

void CFGBuilder::AddEdge(BasicBlock& from, BasicBlock& to) {
    if (std::find(from.Successors.begin(), from.Successors.end(), to.Id) ==
        from.Successors.end()) {
        from.Successors.push_back(to.Id);
    }

    if (std::find(to.Predecessors.begin(), to.Predecessors.end(), from.Id) ==
        to.Predecessors.end()) {
        to.Predecessors.push_back(from.Id);
    }
}

std::vector<uint64_t> CFGBuilder::GetBranchTargets(
    const DecodedInsn& instruction) const {
    std::vector<uint64_t> targets;

    for (const auto& operand : instruction.operands) {
        if (operand.type != OperandType::BranchTarget) continue;

        targets.push_back(operand.rawValue);
    }

    return targets;
}
}  // namespace TitaniumDecompiler
