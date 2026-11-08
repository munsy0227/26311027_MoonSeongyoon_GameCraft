#pragma once
#include <filesystem>

class GameProgress
{
public:
    int UnlockedStage() const { return m_unlockedStage; }
    void Load(const std::filesystem::path& path);
    bool CompleteStage(int stage, const std::filesystem::path& path);

private:
    int m_unlockedStage{1};
    bool m_savePending{};
};
