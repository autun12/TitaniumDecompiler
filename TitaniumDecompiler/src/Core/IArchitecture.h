#pragma once

#include <memory>

#include "Core/Disassembly/IDisassembler.h"
#include "Core/IFormatParser.h"
#include "Core/ILifter.h"
#include "Core/Target.h"
#include "Formatting/Disassembly/IDisassemblerFormatter.h"

namespace TitaniumDecompiler {

// An architecture implementation (processor module / Ghidra Language / Binary
// Ninja Architecture). The registry owns exactly one instance per ArchId; it is
// stateless and shared by every loaded program.
//
// Per-file state (sections, constant pools, symbol tables) must never be stored
// here. It is supplied through the IFormatParser passed to the Create* methods,
// which hand back objects bound to that one file.
class IArchitecture {
public:
    virtual ~IArchitecture() = default;

    // Fixed identity of this implementation. Use WithFormat() to build the
    // Target of a file this architecture was selected for.
    virtual ArchInfo GetInfo() const = 0;

    // Implementations downcast the parser to their own format type inside the
    // architecture module and return nullptr when the pair does not match
    // (a registry/format mismatch), never dereference blindly.
    virtual std::unique_ptr<IDisassembler> CreateDisassembler(
        const IFormatParser& parser) const = 0;
    virtual std::unique_ptr<ILifter> CreateLifter(
        const IFormatParser& parser) const = 0;
    virtual std::unique_ptr<IDisassemblyFormatter> CreateFormatter(
        const IFormatParser& parser) const = 0;
};

}  // namespace TitaniumDecompiler
