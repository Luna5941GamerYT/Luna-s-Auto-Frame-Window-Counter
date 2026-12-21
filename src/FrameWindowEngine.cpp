#include "FrameWindowEngine.hpp"
#include <algorithm>
#include <iomanip>
#include <sstream>

FrameWindowEngine& FrameWindowEngine::get() {
    static FrameWindowEngine instance;
    return instance;
}

void FrameWindowEngine::reset() {
    m_clicks.clear();
}

void FrameWindowEngine::loadMacro(const std::vector<ClickEntry>& inputs) {
    m_clicks = inputs;
}

void FrameWindowEngine::recordInput(int64_t frame, double time, int button, bool isPress, bool player2) {
    ClickEntry entry;
    entry.frame = frame;
    entry.timestamp = time;
    entry.button = button;
    entry.isPress = isPress;
    entry.player2 = player2;
    entry.windowFrames = 0.0;
    m_clicks.push_back(entry);
}

void FrameWindowEngine::setWindowForLastClick(double windowFrames) {
    if (!m_clicks.empty()) {
        m_clicks.back().windowFrames = windowFrames;
    }
}

void FrameWindowEngine::setWindowForClick(size_t index, double windowFrames) {
    if (index < m_clicks.size()) {
        m_clicks[index].windowFrames = windowFrames;
    }
}

BucketSummary FrameWindowEngine::computeBuckets(bool countReleases) const {
    BucketSummary summary;
    double weightedSum = 0.0;

    for (const auto& click : m_clicks) {
        if (!countReleases && !click.isPress) {
            continue;
        }
        summary.totalClicks++;

        double w = click.windowFrames;
        if (w <= 0.0) {
            continue; // Unscanned
        }

        if (w <= 1.05) {
            summary.framePerfects++;
        } else if (w <= 2.05) {
            summary.twoFrames++;
        } else if (w <= 4.05) {
            summary.threeToFour++;
        } else {
            summary.fivePlus++;
        }

        weightedSum += (1.0 / std::max(w, 0.25));
    }

    if (summary.totalClicks > 0) {
        summary.precisionScore = (weightedSum / summary.totalClicks) * 100.0;
    }
    return summary;
}

std::string FrameWindowEngine::formatBucketText(
    bool countReleases,
    bool showDecimals,
    const std::string& preset
) const {
    auto b = computeBuckets(countReleases);
    std::ostringstream oss;

    if (preset == "Compact") {
        oss << "1f:" << b.framePerfects
            << " 2f:" << b.twoFrames
            << " 3-4f:" << b.threeToFour
            << " 5+:" << b.fivePlus
            << " (" << b.totalClicks << ")";
    } else if (preset == "Classic") {
        oss << "Frame Counter\n"
            << "FP (1f): " << b.framePerfects << "\n"
            << "2f: " << b.twoFrames << "\n"
            << "3-4f: " << b.threeToFour << "\n"
            << "5+f: " << b.fivePlus << "\n"
            << "Clicks: " << b.totalClicks;
    } else {
        // Modern (default)
        oss << "Luna FWC\n"
            << "1f: " << b.framePerfects << "\n"
            << "2f: " << b.twoFrames << "\n"
            << "3-4f: " << b.threeToFour << "\n"
            << "5+f: " << b.fivePlus << "\n"
            << "Total: " << b.totalClicks;
        if (showDecimals && b.precisionScore > 0.0) {
            oss << "\nScore: " << std::fixed << std::setprecision(1) << b.precisionScore;
        }
    }

    return oss.str();
}
