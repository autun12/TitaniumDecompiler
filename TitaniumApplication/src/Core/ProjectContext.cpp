#include "ProjectContext.h"

#include <memory>

#include "Core/ArchRegistry.h"
#include "Core/CFG/CFGBuilder.h"
#include "Core/CFG/CFGNormalizer.h"
#include "Core/DisassemblerFactory.h"
#include "Core/DisassemblerFormatterFactory.h"
#include "Core/Disassembly/IDisassembler.h"
#include "Core/Types.h"
#include "Formatting/CFG/CFGFormatter.h"
#include "TitaniumLogger/Logger/Log.h"

namespace TitaniumRenderer {
bool ProjectContext::LoadTargetFile(const std::filesystem::path& path) {
    EnsureBuiltinTargetsRegistered();
    m_Functions.clear();
    m_CurrentPath = path;

    m_Parser = TitaniumDecompiler::FormatFactory::CreateParserForFile(path);
    if (!m_Parser || !m_Parser->Load(path)) {
        TD_ERROR("Unsupported file format or failed to parse: {0}",
                 path.string());
        return false;
    }

    m_Disassembler =
        TitaniumDecompiler::DisassemblerFactory::CreateForParser(*m_Parser);
    if (!m_Disassembler) {
        TD_ERROR("Disassembler not found for format: {0}",
                 m_Parser->GetFormatName());
    }

    m_DisassemblerFormatter =
        TitaniumDecompiler::DisassemblerFormatterFactory::CreateForParser(
            *m_Parser);
    if (!m_DisassemblerFormatter) {
        TD_ERROR("Disassembler Formatter not found for format: {0}",
                 m_Parser->GetFormatName());
    }

    for (const auto& section : m_Parser->GetSections()) {
        if (section.IsExecutable) {
            std::vector<TitaniumDecompiler::DecodedInsn> instructions =
                m_Disassembler->DisassembleBlock(section.VirtualAddress,
                                                 section.Bytes);
            std::string cleanName = section.Name;

            if (cleanName.rfind(".code.", 0) == 0) {
                cleanName = cleanName.substr(6);
            }

            TitaniumDecompiler::DecodedFunction function;
            function.name = cleanName;
            function.instructions = instructions;

            TitaniumDecompiler::CFGBuilder cfgBuilder;
            TitaniumDecompiler::CFG cfg =
                cfgBuilder.Build(function.instructions);
            TitaniumDecompiler::CFGNormalizer normalizer;
            cfg = normalizer.Normalize(cfg);
            function.cfg = std::move(cfg);
            m_Functions.push_back(std::move(function));
        }
    }

    // 2. Cache structural data records safely
    // m_ClassesMap = m_JVMDisassembler.GetClassesMap();
    // m_ClassesToFunctions = m_JVMDisassembler.GetClassesToFunctions();

    // for (auto& classEntry : m_JVMDisassembler.GetClassesToFunctions()) {
    // m_Decompiler.ProcessFunctions(classEntry.second);
    // }

    return true;
}

std::string ProjectContext::GetDisassemblyText() const {
    std::string fullText;
    for (const auto& func : m_Functions) {
        fullText += "; -- " + func.name + " ---\n";
        fullText += m_DisassemblerFormatter->FormatBlock(func.instructions);
    }
    return fullText;
}

std::string ProjectContext::GetCFGText() const {
    std::string fullText;
    std::unique_ptr<TitaniumDecompiler::CFGFormatter> formatter =
        std::make_unique<TitaniumDecompiler::CFGFormatter>(
            *m_DisassemblerFormatter);
    for (const auto& func : m_Functions) {
        fullText += "; -- " + func.name + " ---\n";
        fullText += formatter->FormatCFG(func.cfg, func.instructions);
    }
    return fullText;
}

std::string ProjectContext::GetArchitectureLiftedIRText() const {
    std::string fullText;
    std::unique_ptr<TitaniumDecompiler::CFGFormatter> formatter =
        std::make_unique<TitaniumDecompiler::CFGFormatter>(
            *m_DisassemblerFormatter);
    for (const auto& func : m_Functions) {
        fullText += "; -- " + func.name + " ---\n";
        fullText += formatter->FormatCFG(func.cfg, func.instructions);
    }
    return fullText;
}
}  // namespace TitaniumRenderer
