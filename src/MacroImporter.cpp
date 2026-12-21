#include "MacroImporter.hpp"
#include <cctype>
#include <fstream>
#include <regex>
#include <sstream>

namespace {
    std::string readAllText(const std::filesystem::path& path) {
        std::ifstream ifs(path, std::ios::binary);
        if (!ifs) return {};
        std::ostringstream oss;
        oss << ifs.rdbuf();
        return oss.str();
    }

    std::string trimLower(std::string s) {
        while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front()))) s.erase(s.begin());
        while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }
}

bool MacroImporter::loadFromFile(
    const std::filesystem::path& path,
    ImportedMacro& outMacro,
    std::string& outError
) {
    auto ext = trimLower(path.extension().string());
    if (ext != ".gdr" && ext != ".gdr2" && ext != ".json") {
        outError = "Unsupported macro extension: " + ext;
        return false;
    }

    std::string content = readAllText(path);
    if (content.empty()) {
        outError = "Failed to read macro file or file is empty.";
        return false;
    }

    outMacro = ImportedMacro{};
    outMacro.name = path.stem().string();

    static const std::regex fpsRegex(R"re("(?:framerate|fps|tps)"\s*:\s*([0-9]+(?:\.[0-9]+)?))re");
    std::smatch fpsMatch;
    if (std::regex_search(content, fpsMatch, fpsRegex)) {
        outMacro.framerate = std::stod(fpsMatch[1].str());
    }

    static const std::regex objRegex(R"re(\{[^{}]*\})re");
    static const std::regex frameRegex(R"re("(?:frame|f)"\s*:\s*(-?[0-9]+))re");
    static const std::regex btnRegex(R"re("(?:btn|button|b)"\s*:\s*([0-9]+))re");
    static const std::regex downRegex(R"re("(?:down|press|is_down)"\s*:\s*(true|false|0|1))re");
    static const std::regex p2Regex(R"re("(?:2p|player2|is_player_2)"\s*:\s*(true|false|0|1))re");

    auto begin = std::sregex_iterator(content.begin(), content.end(), objRegex);
    auto end = std::sregex_iterator();

    for (auto it = begin; it != end; ++it) {
        std::string obj = it->str();
        std::smatch m;

        if (!std::regex_search(obj, m, frameRegex)) continue;
        int64_t frame = std::stoll(m[1].str());

        int button = 1;
        if (std::regex_search(obj, m, btnRegex)) {
            button = std::stoi(m[1].str());
        }

        bool isPress = true;
        if (std::regex_search(obj, m, downRegex)) {
            auto v = trimLower(m[1].str());
            isPress = (v == "true" || v == "1");
        }

        bool player2 = false;
        if (std::regex_search(obj, m, p2Regex)) {
            auto v = trimLower(m[1].str());
            player2 = (v == "true" || v == "1");
        }

        ClickEntry entry;
        entry.frame = frame;
        entry.timestamp = outMacro.framerate > 0.0
            ? static_cast<double>(frame) / outMacro.framerate
            : 0.0;
        entry.button = button;
        entry.isPress = isPress;
        entry.player2 = player2;
        entry.windowFrames = 0.0;
        outMacro.inputs.push_back(entry);
    }

    if (outMacro.inputs.empty()) {
        outError = "No recognizable inputs found in macro.";
        return false;
    }

    return true;
}
