#pragma once

#include <stdint.h>

#include <limits>
#include <string>
#include <vector>

namespace TitaniumDecompiler {
struct Symbol {
    std::string Name;
    std::string ParentScope;
    uint64_t Address;
    size_t Size;
    bool IsFunction;
};

struct Section {
    std::string Name;
    uint64_t VirtualAddress;
    std::vector<uint8_t> Bytes;
    bool IsExecutable;
};

struct MetadataRow {
    uint32_t Index;
    std::string Kind;
    std::string Details;
    std::string RawRepresentation;
};

struct MetadataTable {
    std::string TableName;
    std::vector<std::string> ColumnHeaders;
    std::vector<MetadataRow> Rows;
};

using InstructionId = uint32_t;
using BlockId = uint32_t;

constexpr InstructionId InvalidInstructionId =
    std::numeric_limits<InstructionId>::max();
constexpr BlockId InvalidBlockId = std::numeric_limits<BlockId>::max();

struct BasicBlock {
    BlockId Id;
    uint64_t StartAddr;
    uint64_t EndAddr;

    std::vector<InstructionId> Instructions;
    std::vector<BlockId> Successors;
    std::vector<BlockId> Predecessors;
};
}  // namespace TitaniumDecompiler
