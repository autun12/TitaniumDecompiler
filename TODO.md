# TODO 

## Clean up source directories
[ ] - Split up the Core directory so that it is just a container directory
[ ] - Create a factory directory that contains the factory interfaces.

## Type clean up
[ ] - Create aliases for Address and other types.

## Create lifter for JVM
[ ] - Create a lifter for the JVM decoded instructions to be turned into a architecture specific IR.

## Semantic IR
[ ] - Create the semantic IR that is generic enough for all architectures.
[ ] - It should lift any Architecture specific IR into the semantic IR that is generic enough for the SSA/High level IR 

---

# Architecture-Agnostic Roadmap

Audit of `TitaniumDecompiler/` at the point where only the JVM is supported.
Goal: a native binary (ELF/PE/Mach-O, x86-64/AArch64) can be added by writing a
new `FileFormats/<FMT>` and `Architectures/<ISA>` module, with **no changes to
`Core/`**.

Guiding rule: `Core/` may not include anything from `FileFormats/` or
`Architectures/`. Only the composition root (the factories) may know concrete
format/architecture types.

Target layering:

```
FileFormats/    containers  -> ELF, PE, MachO, JVM (class/jar)
Architectures/  ISAs        -> JVM, X86_64, AArch64
Core/           everything format/ISA independent
Core/Factories/ the only place that names concrete formats/architectures
```

---

## P0 - Break the JVM dependency out of Core (blocks everything else)

- [x] Remove the JVM deps from `Core/BUILD.bazel`. It depended on
      `//Architectures/JVM:jvm`, `//FileFormats/JVM:jvm_format` and
      `//Formatting/Disassembly:jvm_disassembler_formatter`, so "core" could
      not build or be tested without the JVM. `Core` is now a header-only
      interface package; the implementations live in `src/Factories`.
- [x] Move the three factory implementations out of `Core/` into the now
      populated `src/Factories/` directory (this is what the first two TODOs
      above anticipate). The headers stay in `Core/` as the interfaces:
      - `Core/FormatFactory.cpp` hard-codes `JVMFormatParser`.
      - `Core/DisassemblerFactory.cpp` hard-codes `JVMDisassembler` and
        `static_cast`s the parser to `JVMFormatParser`.
      - `Core/DisassemblerFormatterFactory.cpp` hard-codes `JVMFormatter` and
        `static_cast`s the parser again.
      Keep only the interfaces in `Core/`.
- [ ] Replace the `GetFormatName() == "JVM ClassFile"` + `static_cast` dispatch
      with explicit registration: each format module registers
      `{magic probe, parser factory}` and each architecture module registers
      `{ISA id, disassembler/ lifter/ formatter factories}`. No string
      comparison, no downcast.
- [x] Stop the umbrella header from leaking the JVM.
      `src/TitaniumDecompiler.h` now includes only `Core/` interfaces
      (`FormatFactory`, `IFormatParser`, `Types`); the JVM parser/constant-pool/
      disassembler includes and the direct JVM deps on the umbrella Bazel
      target are gone. Concrete implementations reach the binary through
      `src/Factories:factories`, which is the composition root.
- [x] Fix the Bazel dependency cycle introduced by the current layout:
      `Core:core` -> `Architectures/JVM:jvm` -> `Core/IR/Lifted:lifted_ir`
      -> `Core:core`. `lifted_ir` now depends on `Core:headers` instead of
      `Core:core`.
- [x] `Core/IR/Lifted/BUILD.bazel` listed `ILifter.h`, which does not exist
      in that directory (it lives in `Core/ILifter.h`). Replaced with the real
      headers (`Opcode.h`, `Operand.h`).
- [ ] Quarantine the legacy JVM decompiler. `src/TitaniumDecompiler/Decompiler/`
      (`Decompiler.h`, `Codegen.h/.cpp`, `SSA.h`, `AST.h`, `MethodParser`,
      `DomHelper`, ...) is entirely JVM-specific and is not part of the new
      pipeline (it is commented out of the build). Move it under
      `FileFormats/JVM/` (or `Architectures/JVM/`) so it cannot be mistaken for
      shared code.
- [ ] Collapse the duplicate models that currently coexist, or native support
      will have two of everything:
      - `Core/Types.h::BasicBlock` vs `TitaniumDecompiler/Disassembler/...`
        `BasicBlock` (the latter's header is fully commented out but its `.cpp`
        still exists).
      - `Core/CFG/CFG.h::CFG` vs `TitaniumDecompiler/Disassembler/CFG.h::CFG`.
      - `Core/Disassembly/DecodedInsn.h::DecodedInsn` vs
        `FileFormats/JVM/Instruction.h::Insn`.
      - Two disassemblers: `Architectures/JVM/JVMDisassembler` (new) and
        `TitaniumDecompiler/Disassembler/JVMDisassembler` (legacy).
    Keep one model (`DecodedInsn` / `Core/CFG::CFG`) and delete the rest.

## P1 - Separate "file format" from "architecture"

Right now they are the same thing: the format name selects the disassembler.
A single ELF file can be x86-64, AArch64, RISC-V, etc., so this must be split.

- [ ] Introduce a `Target` concept: `{ FileFormat id, Architecture id }`, where
      the format decides the architecture (e.g. from `e_machine`,
      `IMAGE_FILE_HEADER.Machine`, `LC_BUILD_VERSION`/`cputype`).
- [ ] Extend `IFormatParser` beyond `Load/CanParse/GetFormatName/GetSections/
      GetSymbols` to expose what a native frontend needs:
      - [ ] `GetEntryPoints()` / `GetImageBase()` and per-section
            virtual-address ranges (today `JVMFormatParser::GetSections` sets
            `VirtualAddress = 0` for *every* method, so all functions overlap
            at address 0; native needs real VAs / RVAs).
      - [ ] `GetRelocations()` and `GetImports()`/`GetExports()` (ELF relocs,
            PE imports, Mach-O stubs/bindings). `Symbol` alone is not enough
            for native call/address resolution.
      - [ ] Optional `GetFunctionRanges()` or "is this address code?" so the
            pipeline does not have to guess executable extents.
      - [ ] Multi-image/container support: a JAR holds many class files and a
            Mach-O universal binary holds several slices. `GetSections()` /
            `GetSymbols()` return one flat list, so a container cannot be
            represented. Model `IImage` (or `IModule`) and return
            `std::vector<Image>`, each with its own architecture.
- [ ] Make probing able to pick the architecture, not just the format:
      `FormatFactory::CreateParserForFile` reads 16 bytes and calls
      `CanParse`; a parser should return a probe *confidence* plus the detected
      architecture, and the app should be able to override the guess.
- [ ] Give `Section` the fields native formats need:
      - [ ] `IsWritable` (today only `IsExecutable`),
      - [ ] `FileOffset` / `Size` separate from `VirtualAddress`,
      - [ ] `Alignment`,
      - [ ] optional `Address`/`Offset` for non-loaded sections.
- [ ] Fill in `Symbol` properly. `JVMFormatParser::GetSymbols` creates
      `Symbol sym;` and only sets `Name`/`IsFunction`, leaving `Address`,
      `Size` and `ParentScope` uninitialised (indeterminate values, and nothing
      downstream can symbolise a target). Define the contract: every symbol has
      a VA (or explicitly `kInvalidAddress`), a size (0 = unknown) and a scope.
- [ ] Bring `JarFileParser` under `IFormatParser` (or make the container layer
      a peer interface). Today `Loader` handles `.class`/`.jar` by file
      extension outside the format abstraction, which cannot generalise.

## P2 - Give the decoder an architecture-independent contract

- [ ] Define an `ArchitectureInfo` / `ITargetInfo` descriptor, owned by each
      architecture module and passed to the generic layers. It must carry at
      least:
      - [ ] endianness (there is currently no little-endian reader at all:
            `MemoryStreamReader` and `FileStreamReader` both derive from
            `BigEndianStreamReader`; x86/ARM-LE need LE),
      - [ ] pointer/address width (32/64) and register width,
      - [ ] instruction alignment / fixed vs variable length / min-max length
            (x86 max 15 bytes, JVM 1-5+, AArch64 fixed 4),
      - [ ] register file: count, names, aliases (`rax`/`eax`/`ax`), flags
            register,
      - [ ] calling conventions and argument registers,
      - [ ] stack direction and stack pointer,
      - [ ] whether delay slots exist (MIPS/SPARC), branch delay semantics,
      - [ ] whether the ISA is stack-based (JVM) or register-based.
- [ ] Fix and formalise `IDisassembler`. A `bool` + `DecodedInsn` is not enough:
      - [ ] return a status `{ Ok, Truncated, InvalidOpcode }` plus bytes
            consumed, so a variable-length decoder can resynchronise (x86) and
            callers can tell "end of buffer" from "bad bytes",
      - [ ] guarantee forward progress: `JVMInstructionDecoder` returns `true`
            with `length == 0` for `wide` (0xC4), so
            `JVMDisassembler::DisassembleBlock` loops forever on that opcode.
            Enforce `length > 0` on success (a contract test belongs here),
      - [ ] `DecodeWide` in `JVMInstructionDecoder.cpp` has no `return`
            statement at all (falls off the end - UB), and `wide` operands are
            never decoded,
      - [ ] allow the decoder to receive a read-only memory view with a base
            address (for reading jump tables / literals that live outside the
            instruction stream) instead of a `std::span` that stops at the
            current block,
      - [ ] expose a max-instruction-length query so callers can size buffers.
- [ ] Balance the interface: `IDisassembler` currently has both
      `DecodeInstruction` and `DisassembleBlock` as pure virtual, but
      `DisassembleBlock` is trivially derivable from `DecodeInstruction` and is
      duplicated in `JVMDisassembler`. Move it to a non-virtual base
      implementation.

## P3 - Widen the decoded-instruction model

`DecodedInsn`/`DecodedOperand` are only rich enough for a stack machine whose
operands are all integers.

- [ ] `DecodedOperand` needs real register and memory payloads:
      - [ ] register: register class (GPR/FP/vector/segment/flags) + index +
            width, not just `OperandType::Register` with a raw integer,
      - [ ] memory: `{segment, base, index, scale, displacement, access width}`
            (x86 `[rbp-0x18]`, AArch64 `[x0, #8]!`),
      - [ ] immediate: value + width + signedness,
      - [ ] PC-relative vs absolute branch target,
      - [ ] operand access (read/write/read-write) and implicit operands
            (e.g. x86 `mul` reads/writes `rax`/`rdx`; flags clobbers).
      Today `rawValue` is also left uninitialised by the default constructor
      (`uint64_t rawValue;`).
- [ ] `DecodedInsn` needs:
      - [ ] a stable, architecture-scoped opcode id/enum instead of matching on
            the `mnemonic` string,
      - [ ] the raw encoded bytes (needed for `.byte` output of invalid bytes,
            re-encoding, and relocation-aware printing),
      - [ ] the operand width / instruction suffix semantics,
      - [ ] an owning architecture/target id, so mixed-architecture input
            cannot be silently misinterpreted,
      - [ ] optional per-instruction metadata hook (prefixes, `rep`, condition
            code, `lock`, `bnd`) instead of hiding them in the mnemonic string,
      - [ ] the function/image it belongs to (see address model below).
- [ ] Decide the address model once and use it everywhere:
      - [ ] `using Address = uint64_t;` plus distinct `FileOffset`, `RVA`,
            `VA` aliases (this is the existing "Type clean up" TODO),
      - [ ] strong typedefs for `InstructionId` / `BlockId` so they cannot be
            mixed (they are currently plain `uint32_t` and are silently
            interchangeable with indices),
      - [ ] state whether `DecodedInsn::address` is an image VA, a
            section-relative offset, or a function-relative offset. JVM currently
            uses function-relative (each method starts at 0), which is exactly
            what breaks cross-function symbolisation.

## P4 - Make the CFG format/ISA neutral and lossless

- [ ] Add edge kinds. `BasicBlock` stores bare `Successors`/`Predecessors`, so
      the pipeline cannot distinguish fallthrough, taken/not-taken, call,
      tail-call and exception edges. Introduce `struct Edge { BlockId target;
      EdgeKind kind; }` (or parallel vectors).
- [ ] Preserve exception/landing-pad edges. The JVM exception table is
      available in the class file (`ExceptionRangeCFG`, `Code.exceptionTable`)
      but the new pipeline drops it entirely: `JVMFormatParser` exposes only
      flat code bytes and `CFGBuilder` has no exception edges. Native needs the
      same mechanism for `try`/`catch`, SEH (`__try`/`__except`) and
      `personality`/LSDA ranges.
- [ ] Extend `ControlFlowType`. It has no `TailCall`, `Syscall`, `Interrupt`,
      `NoReturn` (e.g. `abort`, `exit`, `__stack_chk_fail`) or
      "computed/indirect switch with table metadata". `CFGBuilder::BuildEdges`
      currently gives every `Call` a fallthrough edge, which is wrong for
      tail calls and noreturn calls.
- [ ] Make switch handling explicit. `DecodedInsn` encodes `tableswitch` as a
      flat sequence of `BranchTarget`/`Immediate` operands
      (`JVMInstructionDecoder::DecodeTableSwitch`), so a consumer must know the
      layout by convention. Add a structured switch operand (case value ->
      target, default) that both JVM and native jump tables can produce.
- [ ] Handle non-contiguous / overlapping functions. `CFGBuilder` maps branch
      targets only to instruction addresses inside the supplied vector and
      drops targets it cannot find; `CFGNormalizer::MergeLinearBlocks` assumes
      a linear layout. Native has hot/cold splits, identical-code folding and
      overlapping functions.
- [ ] Fix `CFGNormalizer`'s `BlockId == vector index` assumption before adding
      targets with many blocks; `cfg.Blocks[id]` is used in
      `RemoveUnreachableBlocks` and `ResolveEmptyBlock`.
- [ ] Fix `CFGNormalizer::MergeLinearBlocks` / `RebuildBlockIds`: the block is
      erased with `cfg.Blocks.begin() + next.Id` (id-as-index), then
      `RebuildBlockIds` builds `remap` sized to the *new* block count but
      indexes it with *old* successor/predecessor ids, so ids past the erased
      block are out of range / remapped to themselves. Architecturally neutral,
      but it will misbehave on larger native functions.
- [ ] Decide the model for calls in the CFG: intraprocedural CFG with call
      nodes (current) vs. a call graph layered on top. A native decompiler needs
      both; nothing in `Core/` represents a call graph today.
- [ ] Single-entry assumption: `CFG` has one `EntryBlock`. Native functions may
      have multiple entry points (aliases, `--entry`, hand-written asm). Either
      allow a vector of entries or document the restriction and split such
      functions at load time.

## P5 - Build the lifted and semantic IR (currently empty)

- [ ] `Core/IR/Lifted` is a stub: `Instruction` is `struct Instruction {};`,
      `Opcode.h` and `Operand.h` are empty files, `LiftedIR.h` only has
      `BasicBlock`, and `Architectures/JVM/Lifted/` is an empty directory.
      Define the real model:
      - [ ] `Module` -> `Function` -> `BasicBlock` -> `Instruction`,
      - [ ] values: `ValueId`, virtual registers, temporaries, constants,
            memory, flags,
      - [ ] an opcode set that is the *same* shape for every ISA (see next
            item), plus an "architecture escape hatch" for unmodelled
            instructions (intrinsic / opaque op with raw operands),
      - [ ] types on values and on memory accesses (see P7),
      - [ ] metadata: source address, original instruction id (for
            round-tripping / showing asm next to decompiled output).
- [ ] Restore the commented-out `ILifter` contract. Today it only has
      `GetArchitectureName()`; the `Lift(...)` signature is commented out and
      `JVMLifter` does not override `GetArchitectureName`, so it is still an
      abstract class with an empty `.cpp`. Define:
      - [ ] `Lift(const DecodedFunction&, Lifted::Function&)` (or per-CFG),
      - [ ] an error/coverage report so the UI can show "N instructions not
            lifted" instead of silently dropping them,
      - [ ] access to `ArchitectureInfo` (registers, ABI) and to format metadata
            (relocations, symbols) for resolution.
- [ ] Add a `LifterFactory` keyed by architecture id, and wire it into
      `ProjectContext::GetArchitectureLiftedIRText`, which today just formats
      the CFG again (placeholder).
- [ ] Lift invalidation/branching: the lifted IR must preserve control flow
      edges from the CFG (P4) and must not rely on JVM operand-stack semantics.
- [ ] Design the two-stage lift the existing TODO already asks for:
      ISA IR -> Semantic (target-independent) IR. Keep JVM-specific stack
      behaviour (`dup`, `swap`, `pop2`, operand stack depth) inside the JVM
      ISA IR so it never reaches the shared semantic IR.
- [ ] Define an `IArchitectureSemantics` / intrinsic mechanism for
      architecture-specific operations that the semantic IR cannot express
      (x86 `cpuid`, `rdtsc`, `rep movs`, AArch64 `pac`/`ldxr`, JVM
      `monitorenter`, `invokedynamic`). It must be an explicit, typed escape
      hatch rather than string mnemonics.

## P6 - De-JVM the SSA / analysis layer

- [ ] Split `Core/BUILD.bazel`'s analysis out of the JVM and rebuild it on the
      semantic IR. Today `TitaniumDecompiler/Decompiler/SSA.h` is the "generic"
      SSA but is JVM-shaped:
      - [ ] `SSAInstruction::Operation` contains `DUP`, `POP`, `LOAD_LOCAL`,
            `STORE_LOCAL`, `GET_STATIC`, `PUT_STATIC`, `ARRAY_LENGTH`,
            `USHR`, `INSTANCEOF`, `NEW_ARRAY` - all JVM bytecode concepts,
      - [ ] `branchTarget` is `uint16_t` (a JVM branch offset), not an address,
      - [ ] `SSAVariable::Origin` is local/stack/operation/constant, i.e. a
            stack machine, with no notion of physical registers, flags or
            memory locations,
      - [ ] `SSABasicBlock` is keyed by `int` ids and stores no address range.
- [ ] Define generic SSA operations: `add/sub/mul/div/rem`, shifts, bitwise,
      compares, `select`, `load/store` with an address operand, `call`,
      `ret`, `br`, `condbr`, `switch`, `phi`, `cast/trunc/zext/sext`,
      `intrinsic`. Everything else lowers to these.
- [ ] Add the passes a native target needs and that do not exist yet:
      - [ ] generic SSA construction (dominator-tree based, including
            memory/flag dependencies where required for correctness),
      - [ ] register/flag modelling for register ISAs (SSA over registers, not
            over an operand stack),
      - [ ] calling-convention modelling (arguments in/out, caller-saved vs
            callee-saved, return values, stack frame layout),
      - [ ] alias/escape analysis or at least memory-dependency tracking
            (JVM SSA could assume locals are scalars; native cannot),
      - [ ] structured-control-flow recovery must not assume reducible,
            stack-based bytecode,
      - [ ] a way to represent calls to unknown/external functions.
- [ ] Keep `DeadCodeRemover` etc. operand stack agnostic. They currently live
      on the legacy `Disassembler/CFG` model and would have to be ported to
      `Core/CFG` / the semantic IR.

## P7 - Target-neutral type system and output backend

- [ ] Replace the AST's Java type enum. `AST.h::Type::Kind` is
      `Byte/Char/Short/Boolean/Void/Int/Float/Double/Long/Reference/ClassName`,
      and `Type::toString()` strips the `java/lang/` prefix. That is a Java
      language model in the shared AST. Introduce a target-neutral type system:
      integer types of explicit bit width and signedness, float widths, pointers,
      arrays, structs/unions, function types, opaque/named types.
- [ ] Move Java/ JVM-only value abstraction out of the shared AST:
      `StackEntry` (`Null`, `Array`, `Index`, `Cast`, `New`, `Class`,
      `String`) models a JVM operand stack, not a target-independent value.
      It belongs in the JVM frontend or must be replaced by semantic-IR values.
- [ ] Extract code generation from the legacy decompiler. `Decompiler.h`
      exposes `GenerateJavaCode()` / `ConvertFunctionToJava(...)` and includes
      `FileFormats/JVM/Instruction.h`; `Codegen.cpp` is ~2.7k lines of
      per-bytecode translation. Introduce an `ILanguageBackend` (or
      `ICodeGenerator`) interface over the semantic IR, with
      `JavaBackend` as the first implementation and C/C++ (or LLVM-like) as the
      native target. The shared decompiler must not name a language.
- [ ] Separate "decompile a function" from "print a file": output preamble,
      type declarations, and symbol naming are currently merged into the JVM
      decompiler.

## P8 - Formatters, symbolisation, presentation

- [ ] `IDisassemblyFormatter` is correctly neutral (takes `DecodedInsn`), but
      the implementation is not:
      - [ ] `JVMFormatter` takes `const ConstantPool&` in its constructor - a
            format-specific side channel. Replace it with an injected
            `IOperandSymbolResolver` / `ITargetContext` supplied by the format
            or architecture module.
      - [ ] operand printing (register names, memory syntax, immediate
            formatting, `$`/`#` prefixes, `%` registers) must be supplied by
            the architecture module through a small `IOperandPrinter` (or
            `ArchitectureInfo` hooks) so a new ISA only adds data/code in its
            own directory.
      - [ ] constant-pool detection is done by mnemonic string matching
            (`IsConstantPoolInstruction(std::string_view)`); use the opcode id
            from P3.
- [ ] Fix address formatting. `CFGFormatter` prints `0x{:04X}`, which is
      fixed to 16-bit. Use `ArchitectureInfo` address width / a shared
      `FormatAddress` helper.
- [ ] Add native symbolisation: resolve branch/call targets through
      `Symbol`/relocation data (P1) and annotate instructions (e.g.
      `call 0x401130 <puts>`), including imports/thunks/PLT.
- [ ] Add a lifter/IR formatter (`ILiftedIRFormatter`) so the "Lifted IR" panel
      shows real lifted output rather than the CFG (see P5).
- [ ] Make `CFGFormatter` depend only on interfaces: it currently takes a
      concrete `IDisassemblyFormatter&`, which is fine, but
      `ProjectContext::GetCFGText` / `GetArchitectureLiftedIRText` construct
      concrete `CFGFormatter` in the app. The app should receive formatters
      from the factory layer.

## P9 - Application wiring and tests

- [ ] Remove JVM conventions from the app layer.
      `ProjectContext::LoadTargetFile` discovers functions by iterating
      `GetSections()`, filtering `IsExecutable`, and stripping a hard-coded
      `".code."` prefix from section names. Native code sections are not named
      that way. Use parser-provided function ranges/symbols instead.
- [ ] `ProjectContext` stores `std::vector<MethodCode>` and
      `std::vector<DecodedFunction>` with a `name` that is really a JVM method
      name + descriptor; generalise to `{image, symbol, address range}`.
- [ ] Give the UI architecture-agnostic views: architecture name, endianness,
      bitness, and per-function coverage (lifted vs unlifted) come from
      `ArchitectureInfo` / the lifter report, not from JVM-specific types.
- [ ] Add a shared target-contract test suite (in
      `TitaniumTests/TitaniumDecompilerTests/`) that any architecture must
      pass: `probe -> parse -> decode -> CFG -> lift -> format`. Everything
      currently in `BinaryTests/` and `DecompilerTests/` is JVM-specific
      (`ClassFileParserTest`, `JVMDisassemblerTest`, `ConstantPoolTest`,
      `JarFileTest`, `CodegenTest`, ...).
- [ ] Add a second, deliberately small target (x86-64 ELF is the cheapest
      proof) and make the suite run against both. If adding it requires edits
      outside `FileFormats/X86_64` + `Architectures/X86_64`, the abstraction is
      still leaking.
- [ ] Add decoder contract tests independent of ISA: truncation at every byte
      boundary, invalid opcode, zero-length-progress guard (the `wide` bug),
      branch-target resolution, and CFG edge kinds.

---

## Known defects found during the audit

These are not abstractions, but they either block the work above or are
currently silently wrong. Listed so they are not lost.

- [ ] `JVMInstructionDecoder::DecodeWide` has no return statement (undefined
      behaviour) and `DecodeWide`/`wide` decoding never sets `outInsn.length`,
      which makes `DisassembleBlock` loop forever (no forward progress).
- [ ] `JVMInstructionDecoder` has two unreachable duplicate `return true;`
      statements in the `ConstPoolU8` and `ConstPoolU16` cases.
- [ ] `JVMFormatParser::GetSymbols` leaves `Symbol::Address`, `Size` and
      `ParentScope` uninitialised.
- [ ] `JVMFormatParser::GetSections` assigns `VirtualAddress = 0` to every
      executable section, so all methods share address 0 (works only because
      each method is analysed in isolation; blocks any cross-function
      symbolisation, call-graph work, or native address model).
- [ ] `CFGNormalizer::RebuildBlockIds` remaps stale ids against a smaller
      vector (see P4).
- [ ] `CFGBuilder::FindLeaders` never creates a leader after `Call`, which is
      correct for JVM but wrong for a tail call on native.
- [ ] `Lifted::Instruction` is empty and `JVMLifter` implements nothing, so the
      "lifted IR" path silently returns the CFG.
- [ ] `DecodedOperand::rawValue` has no default initialiser.
- [ ] `Core/IR/Lifted/BUILD.bazel` references a non-existent `ILifter.h`.
