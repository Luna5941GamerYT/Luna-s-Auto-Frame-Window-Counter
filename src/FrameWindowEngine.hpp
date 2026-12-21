#pragma once
#include <cstdint>
#include <string>
#include <vector>

struct ClickEntry {
    double timestamp = 0.0;
    int64_t frame = 0;
    int button = 1;           // 1 = jump, 2 = left, 3 = right
    bool isPress = true;
    bool player2 = false;
    double windowFrames = 0.0; // e.g., 1.0 = frame perfect, 3.313 = CBF decimal
};

struct BucketSummary {
    int framePerfects = 0;    // <= 1.05
    int twoFrames = 0;        // (1.05, 2.05]
    int threeToFour = 0;      // (2.05, 4.05]
    int fivePlus = 0;         // > 4.05
    int totalClicks = 0;
    double precisionScore = 0.0;
};

class FrameWindowEngine {
public:
    static FrameWindowEngine& get();

    void reset();
    void loadMacro(const std::vector<ClickEntry>& inputs);
    void recordInput(int64_t frame, double time, int button, bool isPress, bool player2);
    void setWindowForLastClick(double windowFrames);
    void setWindowForClick(size_t index, double windowFrames);

    const std::vector<ClickEntry>& getClicks() const { return m_clicks; }
    std::vector<ClickEntry>& getMutableClicks() { return m_clicks; }

    BucketSummary computeBuckets(bool countReleases = false) const;
    std::string formatBucketText(
        bool countReleases = false,
        bool showDecimals = false,
        const std::string& preset = "Modern"
    ) const;

    void setTargetTPS(int tps) { m_targetTPS = tps; }
    int getTargetTPS() const { return m_targetTPS; }

private:
    FrameWindowEngine() = default;
    std::vector<ClickEntry> m_clicks;
    int m_targetTPS = 240;
};
