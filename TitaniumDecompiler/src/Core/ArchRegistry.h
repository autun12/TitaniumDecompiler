#pragma once

#include <memory>
#include <vector>

#include "Core/IArchitecture.h"
#include "Core/Target.h"

namespace TitaniumDecompiler {
// Process wide table of architecture implementations. Only one instance per
// ArchId; the registry owns it. Keyed by ArchId, never by a display string.

class ArchRegistry {
public:
    static void Register(std::unique_ptr<IArchitecture> arch) {
        if (!arch) return;
        const ArchId id = arch->GetInfo().id;
        for (auto& entry : Table()) {
            if (entry->GetInfo().id == id) {
                entry = std::move(arch);
                return;
            }
        }
        Table().push_back(std::move(arch));
    }

    static const IArchitecture* Find(ArchId id) {
        for (const auto& entry : Table()) {
            if (entry->GetInfo().id == id) {
                return entry.get();
            }
        }

        return nullptr;
    }

    static std::vector<const IArchitecture*> All() {
        std::vector<const IArchitecture*> out;
        for (const auto& entry : Table()) {
            out.push_back(entry.get());
        }
        return out;
    }

private:
    static std::vector<std::unique_ptr<IArchitecture>>& Table() {
        static std::vector<std::unique_ptr<IArchitecture>> table;
        return table;
    }
};
}  // namespace TitaniumDecompiler

void EnsureBuiltinTargetsRegistered();
