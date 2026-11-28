#include "App.h"
#include "SceneBegin.h"
#include "SceneLobby.h"
#include "ScenePlay.h"
#include "ScenePlayResult.h"
#include <algorithm>
#include <filesystem>
#include <cstdio>
#include <windows.h>

#ifndef NDEBUG
void CheckGameplay();
void CheckProgress(App& app);
#endif

App* g_pApp{};

App::App()
{
    g_pApp = this;
    m_sceneList.push_back(std::make_unique<SceneBegin>());
    m_sceneList.push_back(std::make_unique<SceneLobby>());
    m_sceneList.push_back(std::make_unique<ScenePlay>());
    m_sceneList.push_back(std::make_unique<ScenePlayResult>());
}

App::~App()
{
    Destroy();
    g_pApp = nullptr;
}

int App::Init()
{
    // 실행 파일을 직접 실행해도 같은 resources 폴더를 찾는다.
    std::vector<wchar_t> path(32768);
    const DWORD length = GetModuleFileNameW(nullptr, path.data(), static_cast<DWORD>(path.size()));
    if (length == 0 || length >= path.size())
    {
        std::fprintf(stderr, "Cannot locate the executable directory.\n");
        return -1;
    }
    std::error_code error;
    std::filesystem::current_path(std::filesystem::path(path.data()).parent_path(), error);
    if (error)
    {
        std::fprintf(stderr, "Cannot set the executable directory: %s\n", error.message().c_str());
        return -1;
    }
    m_progress.Load("progress.txt");
#ifndef NDEBUG
    CheckProgress(*this);
    CheckGameplay();
    std::puts("Gameplay checks passed.");
#endif
    if (m_graphicEngine.Init(m_gameWin) < 0)
        return -1;
    m_graphicsReady = true;
    m_graphicEngine.SetColor(0xFF0E111A);
    if (m_gameInput.Init() < 0 || m_resources.Init() < 0)
        return -1;
    m_gameTime.Init();
    m_pGameScene = m_sceneList[SCENE_BEGIN].get();
    return m_pGameScene->Init();
}

void App::Destroy()
{
    if (m_pGameScene)
        m_pGameScene->Destroy();
    m_pGameScene = nullptr;
    m_sceneList.clear();
    if (m_graphicsReady)
    {
        m_resources.Destroy();
        m_graphicEngine.Destroy();
        m_graphicsReady = false;
    }
}

int App::Update()
{
    if (m_sceneChanged)
    {
        m_pGameScene->Destroy();
        m_sceneCurrent = m_sceneNext;
        m_sceneChanged = false;
        m_pGameScene = m_sceneList[static_cast<size_t>(m_sceneCurrent)].get();
        if (m_pGameScene->Init() < 0)
            return m_loopError = -1;
    }
    m_gameTime.Update();
    if (m_gameInput.Update() < 0)
        return m_loopError = -1;
    if (UpdateCheatConsole())
    {
        return 0;
    }
    const int result = m_pGameScene->Update();
    if (result < 0)
        m_loopError = result;
    return result;
}

int App::Render()
{
    const int result = m_pGameScene->Render();
    if (result < 0)
        m_loopError = result;
    else if (m_cheatConsoleOpen)
    {
        RenderCheatConsole();
    }
    return result;
}

bool App::UpdateCheatConsole()
{
    DWORD foregroundProcess{};
    GetWindowThreadProcessId(GetForegroundWindow(), &foregroundProcess);
    if (foregroundProcess != GetCurrentProcessId())
    {
        return m_cheatConsoleOpen || m_cheatReleasePending;
    }

    const bool leftCtrl = (GetAsyncKeyState(VK_LCONTROL) & 0x8000) != 0;
    const bool leftShift = (GetAsyncKeyState(VK_LSHIFT) & 0x8000) != 0;
    const bool cDown = (GetAsyncKeyState('C') & 0x8000) != 0;
    const bool shortcutDown = leftCtrl && leftShift && cDown;
    const bool togglePressed = shortcutDown && !m_cheatShortcutDown;
    m_cheatShortcutDown = shortcutDown;
    if (m_cheatReleasePending)
    {
        if (leftCtrl || leftShift || cDown || m_gameInput.Held(VK_ESCAPE))
        {
            return true;
        }
        m_cheatReleasePending = false;
    }

    if (togglePressed)
    {
        m_cheatConsoleOpen = !m_cheatConsoleOpen;
        m_cheatReleasePending = !m_cheatConsoleOpen;
        m_cheatCommand.clear();
        m_cheatFeedback = nullptr;
        return true;
    }
    if (!m_cheatConsoleOpen)
    {
        return false;
    }
    if (m_gameInput.Pressed(VK_ESCAPE))
    {
        m_cheatConsoleOpen = false;
        m_cheatReleasePending = true;
        return true;
    }
    if (m_gameInput.Pressed(VK_RETURN))
    {
        if (!m_cheatCommand.empty())
        {
            m_cheatFeedback = ExecuteCheatCommand(m_cheatCommand);
            m_cheatCommand.clear();
        }
        return true;
    }
    if (m_gameInput.Pressed(VK_BACK) && !m_cheatCommand.empty())
    {
        m_cheatCommand.pop_back();
    }
    if (!leftCtrl && !m_gameInput.Held(VK_CONTROL))
    {
        constexpr std::size_t maxCommandLength = 24;
        for (int key = 'A'; key <= 'Z' && m_cheatCommand.size() < maxCommandLength; ++key)
        {
            if (m_gameInput.Pressed(static_cast<KEYCODE>(key)))
            {
                m_cheatCommand.push_back(static_cast<char>('a' + key - 'A'));
            }
        }
    }
    return true;
}

const char* App::ExecuteCheatCommand(std::string_view command)
{
    if (command == "unlockall")
    {
        m_cheatUnlockAll = true;
        return "이번 실행에서 모든 스테이지를 개방했습니다.";
    }
    if (command != "full" && command != "boss" && command != "killboss")
    {
        return "알 수 없는 명령입니다.";
    }
    if (m_sceneCurrent != SCENE_PLAY)
    {
        return "스테이지 안에서 사용할 수 있는 명령입니다.";
    }

    auto& play = static_cast<ScenePlay&>(*m_pGameScene);
    if (command == "full")
    {
        return play.ApplyFullCheat() ? "파워 최대 및 무적을 적용했습니다." : "이미 전투가 끝났습니다.";
    }
    if (command == "boss")
    {
        return play.SkipToBossForCheat() ? "보스 등장으로 이동했습니다." : "이미 보스 구간에 도달했습니다.";
    }
    return play.DefeatBossForCheat() ? "보스를 처치했습니다." : "현재 처치할 보스가 없습니다.";
}

void App::RenderCheatConsole() const
{
    const auto text = [&](int x, int y, const char* value, DWORD color, FontStyle style = FontStyle::Caption)
    {
        g2_FontDrawText(m_resources.Font(style), VEC2i{x, y}, color, "%s", value);
    };
    m_resources.Rect(0, 0, 960, 600, 0x90000000);
    m_resources.Rect(24, 24, 544, 228, UIColor::Background);
    m_resources.Rect(24, 24, 544, 2, UIColor::Accent);
    text(44, 41, "치트 콘솔", UIColor::Text, FontStyle::Heading);
    text(349, 49, "Enter 실행 · Esc 닫기", UIColor::Muted);
    m_resources.Rect(44, 90, 504, 42, UIColor::Border);
    m_resources.Rect(45, 91, 502, 40, 0xFF171B28);
    text(57, 100, ">", UIColor::Accent, FontStyle::Body);
    if (m_cheatCommand.empty())
    {
        text(82, 100, "명령어 입력", UIColor::Muted, FontStyle::Body);
    }
    else
    {
        text(82, 100, m_cheatCommand.c_str(), UIColor::Text, FontStyle::Body);
    }
    if (m_cheatFeedback)
    {
        text(44, 143, m_cheatFeedback, UIColor::Text);
    }
    m_resources.Rect(44, 174, 504, 1, UIColor::Border);
    text(44, 187, "full", UIColor::Accent);
    text(142, 187, "파워 최대 · 무적", UIColor::Muted);
    text(290, 187, "boss", UIColor::Accent);
    text(395, 187, "보스까지 이동", UIColor::Muted);
    text(44, 217, "killboss", UIColor::Accent);
    text(142, 217, "보스 처치", UIColor::Muted);
    text(290, 217, "unlockall", UIColor::Accent);
    text(395, 217, "전 스테이지 개방", UIColor::Muted);
}

int App::Run()
{
    // glc2d 루프는 콜백 오류로 끝나도 0을 반환하므로 오류를 보관한다.
    const int result = m_graphicEngine.Run();
    return m_loopError < 0 ? m_loopError : result;
}

void App::ChangeScene(GAME_PHASE nextScene)
{
    if (nextScene >= SCENE_BEGIN && static_cast<size_t>(nextScene) < m_sceneList.size())
    {
        m_sceneNext = nextScene;
        m_sceneChanged = true;
    }
}

float App::DeltaSeconds() const
{
    return std::clamp(static_cast<float>(m_gameTime.deltaTime) / 1000.0F, 0.0F, 0.05F);
}

bool App::SelectStage(int stage)
{
    if (stage < 1 || stage > UnlockedStage())
        return false;
    m_selectedStage = stage;
    return true;
}

bool App::CompleteStage(int stage)
{
    // A stage opened only by the console must not jump the saved progression.
    if (m_cheatUnlockAll && stage <= UnlockedStage() && stage > m_progress.UnlockedStage())
    {
        return true;
    }
    return m_progress.CompleteStage(stage, "progress.txt");
}
