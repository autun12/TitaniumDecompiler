#pragma once

#include <stdint.h>

#include <string_view>

namespace TitaniumDecompiler {

enum class FormatId : uint8_t { Unknown, JvmClassFile };

enum class ArchId : uint8_t { Unknown, JVM };

// What one loaded file identifies itself as. Produced by IFormatParser from the
// container header (e_machine, class-file magic, ...) and used as the key for
// looking up an IArchitecture in the registry.
struct Target {
    FormatId format = FormatId::Unknown;
    ArchId arch = ArchId::Unknown;
    uint8_t addressBits = 0;
    bool littleEndian = false;
};

// Immutable descriptor of an architecture implementation. One instance per
// ArchId, shared by every program, exactly like a processor module / Ghidra
// Language / Binary Ninja Architecture. It deliberately says nothing about the
// file format that produced the bytes.
struct ArchInfo {
    ArchId id = ArchId::Unknown;
    std::string_view name{};
    uint8_t addressBits = 0;
    bool littleEndian = false;

    // Pair this architecture with the container format that selected it.
    Target WithFormat(FormatId format) const {
        return Target{format, id, addressBits, littleEndian};
    }
};

}  // namespace TitaniumDecompiler
