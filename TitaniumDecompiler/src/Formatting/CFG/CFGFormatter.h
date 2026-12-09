#pragma once

#include <string>
#include <vector>

#include "Core/CFG/CFG.h"
#include "Core/Disassembly/DecodedInsn.h"
#include "Formatting/CFG/ICFGFormatter.h"
#include "Formatting/Disassembly/IDisassemblerFormatter.h"

namespace TitaniumDecompiler {
class CFGFormatter : public ICFGFormatter {
public:
    explicit CFGFormatter(IDisassemblyFormatter& disassemblyFormatter)
        : m_DisassemblyFormatter(disassemblyFormatter) {}

    std::string FormatCFG(
        const CFG& cfg, const std::vector<DecodedInsn>& instructions) override;

private:
    IDisassemblyFormatter& m_DisassemblyFormatter;
};
}  // namespace TitaniumDecompiler
