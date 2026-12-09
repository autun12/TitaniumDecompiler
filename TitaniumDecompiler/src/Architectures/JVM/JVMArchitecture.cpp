#include "JVMArchitecture.h"

#include "Architectures/JVM/JVMDisassembler.h"
#include "Core/IFormatParser.h"
#include "FileFormats/JVM/JVMFormatParser.h"
#include "Formatting/Disassembly/JVMFormatter.h"

namespace TitaniumDecompiler {

std::unique_ptr<IDisassembler> JVMArchitecture::CreateDisassembler(
    const IFormatParser& parser) const {
    const auto& jvmParser = static_cast<const JVMFormatParser&>(parser);
    return std::make_unique<JVMDisassembler>(
        jvmParser.GetClassFile().m_ConstantPool);
}

std::unique_ptr<ILifter> JVMArchitecture::CreateLifter(
    const IFormatParser& parser) const {
    return nullptr;
}

std::unique_ptr<IDisassemblyFormatter> JVMArchitecture::CreateFormatter(
    const IFormatParser& parser) const {
    const auto& jvmParser = static_cast<const JVMFormatParser&>(parser);
    return std::make_unique<JVMFormatter>(
        jvmParser.GetClassFile().m_ConstantPool);
}
}  // namespace TitaniumDecompiler
