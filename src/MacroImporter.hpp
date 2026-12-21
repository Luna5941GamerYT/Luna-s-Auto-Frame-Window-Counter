#pragma once
#include <filesystem>
#include <string>
#include <vector>
#include "FrameWindowEngine.hpp"

struct ImportedMacro {
    std::string name;
    double framerate = 240.0;
    std::vector<ClickEntry> inputs;
};

class MacroImporter {
public:
    static bool loadFromFile(
        const std::filesystem::path& path,
        ImportedMacro& outMacro,
        std::string& outError
    );
};
