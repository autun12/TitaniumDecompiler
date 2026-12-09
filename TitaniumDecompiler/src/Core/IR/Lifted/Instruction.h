#pragma once

#include <stdint.h>

#include <limits>

namespace TitaniumDecompiler::Lifted {

using ValueId = uint32_t;
constexpr ValueId InvalidValueId = std::numeric_limits<ValueId>::max();

struct Instruction {};
}  // namespace TitaniumDecompiler::Lifted
