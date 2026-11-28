#ifndef NDEBUG
#include "App.h"
#include "GameProgress.h"
#include "GameStage.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <string>
#include <windows.h>

void CheckProgress(App& app)
{
    const int selected = app.SelectedStage();
    for (int stage = 1; stage <= app.UnlockedStage(); ++stage)
        assert(app.SelectStage(stage) && app.SelectedStage() == stage);
    const int lastSelected = app.SelectedStage();
    assert(!app.SelectStage(0) && !app.SelectStage(4));
    if (app.UnlockedStage() < 3)
        assert(!app.SelectStage(app.UnlockedStage() + 1));
    assert(app.SelectedStage() == lastSelected);
    assert(app.SelectStage(selected));

    const int savedStage = app.UnlockedStage();
    app.ExecuteCheatCommand("invalid");
    app.ExecuteCheatCommand("full");
    app.ExecuteCheatCommand("boss");
    app.ExecuteCheatCommand("killboss");
    assert(app.UnlockedStage() == savedStage && app.SelectedStage() == selected);
    app.ExecuteCheatCommand("unlockall");
    assert(app.UnlockedStage() == 3 && app.SelectStage(3));
    assert(app.m_progress.UnlockedStage() == savedStage);
    if (savedStage < 3)
    {
        assert(app.CompleteStage(3) && app.m_progress.UnlockedStage() == savedStage);
    }
    assert(!app.CompleteStage(0) && !app.CompleteStage(4));
    app.m_cheatUnlockAll = false;
    assert(app.UnlockedStage() == savedStage && app.SelectStage(selected));

    for (int stage = 1; stage <= 3; ++stage)
    {
        const auto& definition = GetStageDefinition(stage);
        assert(definition.name[0] && definition.bossName[0]);
        assert(definition.patternNames[0][0] && definition.patternNames[1][0]);
        assert(static_cast<int>(definition.boss) == stage - 1);
        for (const auto& spawn : definition.spawns)
            assert(spawn.x >= 32 && spawn.x <= 448);
    }
    assert(GetStageDefinition(1).spawnInterval == 1.4F);
    assert(GetStageDefinition(2).spawnInterval == 1.25F);
    assert(GetStageDefinition(3).spawnInterval == 1.1F);

    const auto directory = std::filesystem::temp_directory_path()
        / (L"RebornBoss-progress-checks-" + std::to_wstring(GetCurrentProcessId())
           + L"-" + std::to_wstring(GetTickCount64()));
    assert(std::filesystem::create_directory(directory));
    const auto path = directory / L"ม๘วเ.txt";
    const auto write = [&](const char* text)
    {
        std::ofstream output(path, std::ios::binary);
        output << text;
        output.close();
        assert(output);
    };
    GameProgress progress;
    progress.Load(path);
    assert(progress.UnlockedStage() == 1);
    for (const char* invalid : {"", "0", "4", "-1", "two", "2extra", "2 3", "999999999999999999999"})
    {
        write(invalid);
        progress.Load(path);
        assert(progress.UnlockedStage() == 1);
    }
    write(" 2 \r\n");
    progress.Load(path);
    assert(progress.UnlockedStage() == 2);
    write("1\n");
    progress.Load(path);
    assert(!progress.CompleteStage(0, path) && !progress.CompleteStage(4, path));
    assert(!progress.CompleteStage(2, path) && progress.UnlockedStage() == 1);
    assert(progress.CompleteStage(1, path) && progress.UnlockedStage() == 2);
    GameProgress reloaded;
    reloaded.Load(path);
    assert(reloaded.UnlockedStage() == 2);
    assert(progress.CompleteStage(2, path) && progress.UnlockedStage() == 3);
    reloaded.Load(path);
    assert(reloaded.UnlockedStage() == 3);
    assert(progress.CompleteStage(1, path) && progress.CompleteStage(3, path));
    assert(progress.UnlockedStage() == 3);
    reloaded.Load(path);
    assert(reloaded.UnlockedStage() == 3);

    write("1\n");
    progress.Load(path);
    assert(SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_READONLY));
    const bool saved = progress.CompleteStage(1, path);
    const bool restored = SetFileAttributesW(path.c_str(), FILE_ATTRIBUTE_NORMAL) != 0;
    assert(!saved && restored && progress.UnlockedStage() == 2);
    reloaded.Load(path);
    assert(reloaded.UnlockedStage() == 1);
    assert(progress.CompleteStage(1, path));
    reloaded.Load(path);
    assert(reloaded.UnlockedStage() == 2);
    int files = 0;
    for (const auto& entry : std::filesystem::directory_iterator(directory))
    {
        assert(entry.path() == path);
        ++files;
    }
    assert(files == 1);
    progress.Load(path);
    assert(!progress.CompleteStage(2, directory / "missing" / "progress.txt"));
    assert(progress.UnlockedStage() == 3);
    assert(std::filesystem::remove_all(directory) == 2);
}
#endif
