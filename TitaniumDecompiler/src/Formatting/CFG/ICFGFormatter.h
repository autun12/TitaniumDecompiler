#pragma once

#include <string>
#include <vector>

#include "Core/CFG/CFG.h"
#include "Core/Disassembly/DecodedInsn.h"

namespace TitaniumDecompiler {
class ICFGFormatter {
public:
    virtual ~ICFGFormatter() = default;

    virtual std::string FormatCFG(
        const CFG& cfg, const std::vector<DecodedInsn>& instructions) = 0;
};
}  // namespace TitaniumDecompiler
