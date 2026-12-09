#include "CFGFormatter.h"

#include <format>
#include <sstream>

namespace TitaniumDecompiler {
std::string CFGFormatter::FormatCFG(
    const CFG& cfg, const std::vector<DecodedInsn>& instructions) {
    std::ostringstream out;

    out << "CFG\n";

    for (const BasicBlock& block : cfg.Blocks) {
        out << std::format("BB{} [0x{:04X} - 0x{:04X})\n", block.Id,
                           block.StartAddr, block.EndAddr);

        out << "    Instructions:\n";

        for (InstructionId instructionId : block.Instructions) {
            if (instructionId >= instructions.size()) continue;

            const DecodedInsn& instruction = instructions[instructionId];

            out << "        "
                << m_DisassemblyFormatter.FormatInstruction(instruction)
                << '\n';
        }

        out << "    Successors: ";

        if (block.Successors.empty()) {
            out << '-';
        } else {
            for (size_t i = 0; i < block.Successors.size(); ++i) {
                if (i > 0) out << ", ";

                out << "BB" << block.Successors[i];
            }
        }

        out << '\n';

        out << "    Predecessors: ";

        if (block.Predecessors.empty()) {
            out << '-';
        } else {
            for (size_t i = 0; i < block.Predecessors.size(); ++i) {
                if (i > 0) out << ", ";

                out << "BB" << block.Predecessors[i];
            }
        }

        out << "\n\n";
    }

    return out.str();
}
}  // namespace TitaniumDecompiler
