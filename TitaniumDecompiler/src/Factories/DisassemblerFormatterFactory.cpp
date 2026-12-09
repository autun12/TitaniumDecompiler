#include "DisassemblerFormatterFactory.h"

#include <memory>

#include "ArchRegistry.h"
#include "IArchitecture.h"
#include "TitaniumLogger/Logger/Log.h"

namespace TitaniumDecompiler {

std::unique_ptr<IDisassemblyFormatter>
DisassemblerFormatterFactory::CreateForParser(const IFormatParser& parser) {
    const IArchitecture* arch = ArchRegistry::Find(parser.GetTarget().arch);
    if (!arch) {
        TD_DECOMP_ERROR("No dissasmbly architecture registered for id");
        return nullptr;
    }
    return arch->CreateFormatter(parser);
}
}  // namespace TitaniumDecompiler
