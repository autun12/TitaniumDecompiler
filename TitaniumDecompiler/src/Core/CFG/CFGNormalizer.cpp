#include "CFGNormalizer.h"

#include <algorithm>
#include <queue>
#include <unordered_set>

#include "Core/Types.h"

namespace TitaniumDecompiler {
CFG CFGNormalizer::Normalize(const CFG& input) {
    CFG cfg = input;
    RemoveUnreachableBlocks(cfg);
    RemoveDuplicateEdges(cfg);
    RemoveEmptyBlocks(cfg);
    MergeLinearBlocks(cfg);
    return cfg;
}

void CFGNormalizer::RemoveUnreachableBlocks(CFG& cfg) {
    if (cfg.Blocks.empty() || cfg.EntryBlock == InvalidBlockId) {
        return;
    }

    std::unordered_set<BlockId> reachable;
    std::queue<BlockId> worklist;

    worklist.push(cfg.EntryBlock);

    while (!worklist.empty()) {
        const BlockId id = worklist.front();
        worklist.pop();

        if (!reachable.insert(id).second) continue;

        const BasicBlock& block = cfg.Blocks[id];

        for (BlockId successor : block.Successors) worklist.push(successor);
    }

    std::vector<BasicBlock> newBlocks;
    newBlocks.reserve(reachable.size());

    std::vector<BlockId> remap(cfg.Blocks.size(), InvalidBlockId);

    for (const BasicBlock& block : cfg.Blocks) {
        if (!reachable.contains(block.Id)) continue;

        const BlockId newId = static_cast<BlockId>(newBlocks.size());

        remap[block.Id] = newId;

        BasicBlock newBlock = block;
        newBlock.Id = newId;

        newBlocks.push_back(std::move(newBlock));
    }

    // Remap edges.
    for (BasicBlock& block : newBlocks) {
        for (BlockId& successor : block.Successors)
            successor = remap[successor];

        for (BlockId& predecessor : block.Predecessors)
            predecessor = remap[predecessor];
    }

    cfg.EntryBlock = remap[cfg.EntryBlock];
    cfg.Blocks = std::move(newBlocks);
}

void CFGNormalizer::RemoveDuplicateEdges(CFG& cfg) {
    for (BasicBlock& block : cfg.Blocks) {
        std::sort(block.Successors.begin(), block.Successors.end());

        block.Successors.erase(
            std::unique(block.Successors.begin(), block.Successors.end()),
            block.Successors.end());

        std::sort(block.Predecessors.begin(), block.Predecessors.end());

        block.Predecessors.erase(
            std::unique(block.Predecessors.begin(), block.Predecessors.end()),
            block.Predecessors.end());
    }
}

void CFGNormalizer::RemoveEmptyBlocks(CFG& cfg) {
    if (cfg.Blocks.empty()) return;

    std::vector<bool> remove(cfg.Blocks.size(), false);

    for (const BasicBlock& block : cfg.Blocks) {
        if (block.Id == cfg.EntryBlock) continue;

        if (block.Instructions.empty()) remove[block.Id] = true;
    }

    bool hasEmptyBlocks = std::any_of(remove.begin(), remove.end(),
                                      [](bool value) { return value; });

    if (!hasEmptyBlocks) return;

    std::vector<BlockId> remap(cfg.Blocks.size(), InvalidBlockId);

    std::vector<BasicBlock> newBlocks;
    newBlocks.reserve(cfg.Blocks.size());

    for (const BasicBlock& block : cfg.Blocks) {
        if (remove[block.Id]) continue;

        const BlockId newId = static_cast<BlockId>(newBlocks.size());

        remap[block.Id] = newId;

        BasicBlock newBlock = block;
        newBlock.Id = newId;
        newBlock.Predecessors.clear();
        newBlock.Successors.clear();

        newBlocks.push_back(std::move(newBlock));
    }

    // Rebuild successors.
    for (const BasicBlock& oldBlock : cfg.Blocks) {
        if (remove[oldBlock.Id]) continue;

        BasicBlock& newBlock = newBlocks[remap[oldBlock.Id]];

        for (BlockId successor : oldBlock.Successors) {
            const auto resolved = ResolveEmptyBlock(cfg, successor);

            for (BlockId target : resolved) {
                if (target == oldBlock.Id) continue;

                newBlock.Successors.push_back(remap[target]);
            }
        }
    }

    // Rebuild predecessors from successors.
    for (BasicBlock& block : newBlocks) {
        std::sort(block.Successors.begin(), block.Successors.end());

        block.Successors.erase(
            std::unique(block.Successors.begin(), block.Successors.end()),
            block.Successors.end());

        for (BlockId successor : block.Successors) {
            newBlocks[successor].Predecessors.push_back(block.Id);
        }
    }

    cfg.EntryBlock = remap[cfg.EntryBlock];
    cfg.Blocks = std::move(newBlocks);
}

std::vector<BlockId> CFGNormalizer::ResolveEmptyBlock(const CFG& cfg,
                                                      BlockId blockId) const {
    std::vector<BlockId> result;

    std::vector<BlockId> worklist;
    std::unordered_set<BlockId> visited;

    worklist.push_back(blockId);

    while (!worklist.empty()) {
        const BlockId current = worklist.back();
        worklist.pop_back();

        if (!visited.insert(current).second) continue;

        const BasicBlock& block = cfg.Blocks[current];

        if (!block.Instructions.empty()) {
            result.push_back(current);
            continue;
        }

        for (BlockId successor : block.Successors)
            worklist.push_back(successor);
    }

    return result;
}

void CFGNormalizer::MergeLinearBlocks(CFG& cfg) {
    if (cfg.Blocks.empty()) {
        return;
    }

    bool changed = true;

    while (changed) {
        changed = false;

        for (BlockId i = 0; i < static_cast<BlockId>(cfg.Blocks.size()); ++i) {
            BasicBlock& block = cfg.Blocks[i];

            if (block.Successors.size() != 1) continue;

            const BlockId successor = block.Successors[0];

            if (successor == block.Id) continue;

            BasicBlock& next = cfg.Blocks[successor];

            if (next.Predecessors.size() != 1) continue;

            block.Instructions.insert(block.Instructions.end(),
                                      next.Instructions.begin(),
                                      next.Instructions.end());

            block.EndAddr = next.EndAddr;
            block.Successors = next.Successors;

            for (BlockId nextSuccessor : next.Successors) {
                auto& predecessors = cfg.Blocks[nextSuccessor].Predecessors;

                for (BlockId& predecessor : predecessors) {
                    if (predecessor == next.Id) {
                        predecessor = block.Id;
                    }
                }
            }

            cfg.Blocks.erase(cfg.Blocks.begin() + next.Id);

            RebuildBlockIds(cfg);

            changed = true;
            break;
        }
    }
}

void CFGNormalizer::RebuildBlockIds(CFG& cfg) {
    std::vector<BlockId> remap(cfg.Blocks.size());

    for (BlockId i = 0; i < static_cast<BlockId>(cfg.Blocks.size()); ++i) {
        remap[i] = i;
        cfg.Blocks[i].Id = i;
    }

    for (BasicBlock& block : cfg.Blocks) {
        for (BlockId& successor : block.Successors) {
            successor = remap[successor];
        }

        for (BlockId& predecessor : block.Predecessors) {
            predecessor = remap[predecessor];
        }

        cfg.EntryBlock = remap[cfg.EntryBlock];
    }
}
}  // namespace TitaniumDecompiler
