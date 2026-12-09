#pragma once

// Public umbrella header.
//
// It may only expose the format- and architecture-independent Core
// interfaces. Concrete format/architecture headers (file formats, parsers,
// disassemblers, lifters) must be included directly by the code that needs
// them; the concrete implementations live behind the factories in
// //TitaniumDecompiler/src/Factories.
#include "Core/FormatFactory.h"
#include "Core/IFormatParser.h"
#include "Core/Types.h"
