#include "DisassemblerFactory.h"

#include <memory>

#include "ArchRegistry.h"
#include "Disassembly/IDisassembler.h"
#include "IArchitecture.h"
#include "TitaniumLogger/Logger/Log.h"

namespace TitaniumDecompiler {

std::unique_ptr<IDisassembler> DisassemblerFactory::CreateForParser(
    const IFormatParser& parser) {
    const IArchitecture* arch = ArchRegistry::Find(parser.GetTarget().arch);
    if (!arch) {
        TD_DECOMP_ERROR("No architecture registered for id");
        return nullptr;
    }
    return arch->CreateDisassembler(parser);
}
}  // namespace TitaniumDecompiler
