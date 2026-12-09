#pragma once

#include "Core/IArchitecture.h"
#include "Core/IFormatParser.h"
#include "Core/Target.h"

namespace TitaniumDecompiler {
class JVMArchitecture : public IArchitecture {
public:
    JVMArchitecture() = default;

    ArchInfo GetInfo() const override {
        return ArchInfo{
            .id = ArchId::JVM,
            .name = "JVM",
            .addressBits = 32,
            .littleEndian = false,
        };
    }

    std::unique_ptr<IDisassembler> CreateDisassembler(
        const IFormatParser& parser) const override;
    std::unique_ptr<ILifter> CreateLifter(
        const IFormatParser& parser) const override;
    std::unique_ptr<IDisassemblyFormatter> CreateFormatter(
        const IFormatParser& parser) const override;
};
}  // namespace TitaniumDecompiler
