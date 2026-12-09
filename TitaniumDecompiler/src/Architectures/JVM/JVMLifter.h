#pragma once

#include "Core/Disassembly/DecodedInsn.h"
#include "Core/ILifter.h"

namespace TitaniumDecompiler {
class JVMLifter : public ILifter {
public:
    // bool Lift(const CFG& cfg, Lifted::Function& output) override;

private:
    // bool LiftInstruction(const DecodedInsn& instruction,
    //                      Lifted::BasicBlock& block);
};
}  // namespace TitaniumDecompiler
