
#include <memory>
#include <mutex>

#include "Architectures/JVM/JVMArchitecture.h"
#include "Core/ArchRegistry.h"
namespace {

void RegisterBuiltins() {
    static std::once_flag once;
    std::call_once(once, [] {
        TitaniumDecompiler::ArchRegistry::Register(
            std::make_unique<TitaniumDecompiler::JVMArchitecture>());
    });
}
}  // namespace

void EnsureBuiltinTargetsRegistered() { RegisterBuiltins(); }
