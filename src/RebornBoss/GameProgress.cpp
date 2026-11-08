#include "GameProgress.h"
#include <algorithm>
#include <fstream>
#include <string>
#include <windows.h>

namespace
{
    bool SaveProgress(const std::filesystem::path& path, int stage)
    {
        auto temporary = path;
        temporary += L".tmp-" + std::to_wstring(GetCurrentProcessId())
            + L"-" + std::to_wstring(GetTickCount64());
        const HANDLE file = CreateFileW(temporary.c_str(), GENERIC_WRITE, 0, nullptr,
                                        CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return false;
        const char content[] = {static_cast<char>('0' + stage), '\n'};
        DWORD written{};
        const bool complete = WriteFile(file, content, sizeof(content), &written, nullptr)
            && written == sizeof(content) && FlushFileBuffers(file);
        const bool closed = CloseHandle(file) != 0;
        if (complete && closed && MoveFileExW(temporary.c_str(), path.c_str(),
                MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH))
            return true;
        DeleteFileW(temporary.c_str());
        return false;
    }
}

void GameProgress::Load(const std::filesystem::path& path)
{
    m_unlockedStage = 1;
    m_savePending = false;
    std::ifstream input(path);
    int stage{};
    if (input >> stage && stage >= 1 && stage <= 3)
    {
        input >> std::ws;
        if (input.eof() && !input.bad())
            m_unlockedStage = stage;
    }
}

bool GameProgress::CompleteStage(int stage, const std::filesystem::path& path)
{
    if (stage < 1 || stage > 3 || stage > m_unlockedStage)
        return false;
    const int unlocked = std::max(m_unlockedStage, std::min(stage + 1, 3));
    if (unlocked == m_unlockedStage && !m_savePending)
        return true;
    m_unlockedStage = unlocked;
    m_savePending = !SaveProgress(path, m_unlockedStage);
    return !m_savePending;
}
