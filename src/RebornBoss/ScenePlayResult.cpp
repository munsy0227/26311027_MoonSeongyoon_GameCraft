#include "ScenePlayResult.h"
#include "GameInput.h"
#include "GameStage.h"
#include "App.h"
#include <cstdio>
#include <span>

namespace
{
    struct ResultMenuItem
    {
        const char* label;
        GAME_PHASE destination;
        int stageOffset{};
    };

    constexpr ResultMenuItem Retry{"재도전", SCENE_PLAY};
    constexpr ResultMenuItem StageSelect{"스테이지 선택", SCENE_LOBBY};
    constexpr ResultMenuItem FailedMenu[] = {Retry, StageSelect};
    constexpr ResultMenuItem ClearMenu[] = {
        {"다음 스테이지", SCENE_PLAY, 1}, Retry, StageSelect
    };
    constexpr ResultMenuItem FinalMenu[] = {
        {"타이틀로", SCENE_BEGIN}, Retry, StageSelect
    };

    std::span<const ResultMenuItem> GetResultMenu(const StageResult& result)
    {
        if (!result.cleared)
            return FailedMenu;
        if (result.stage == 3)
            return FinalMenu;
        return ClearMenu;
    }
}

int ScenePlayResult::Init()
{
    m_selected = 0;
    auto& resources = g_pApp->Resources();
    const auto& result = g_pApp->Result();
    if (!result.cleared || result.stage != 3)
        resources.PlayBgm(SoundId::Menu);
    if (!result.cleared)
        resources.PlaySound(SoundId::Fail);
    return 0;
}

int ScenePlayResult::Update()
{
    const auto* input = GetGameInput();
    const auto& result = g_pApp->Result();
    const auto menu = GetResultMenu(result);
    MoveSelection(m_selected, static_cast<int>(menu.size()));
    if (input->CancelPressed())
        g_pApp->ChangeScene(SCENE_LOBBY);
    else if (input->ConfirmPressed())
    {
        g_pApp->Resources().PlaySound(SoundId::MenuConfirm);
        const auto& item = menu[m_selected];
        if (item.destination != SCENE_PLAY || g_pApp->SelectStage(result.stage + item.stageOffset))
            g_pApp->ChangeScene(item.destination);
    }
    return 0;
}

int ScenePlayResult::Render()
{
    auto& resources = g_pApp->Resources();
    const auto& result = g_pApp->Result();
    const bool finalClear = result.cleared && result.stage == 3;
    MenuBackground();
    resources.Draw(ImageId::LeonArt, 550, 35, 0.56F);
    char stageName[128]{};
    std::snprintf(stageName, sizeof(stageName), "스테이지 %02d · %s", result.stage,
                  GetStageDefinition(result.stage).name);
    Text(64, 64, stageName, UIColor::Muted, FontStyle::Caption);
    Text(64, 120, finalClear ? "루미나리아 정복 성공" : result.cleared ? "스테이지 클리어" : "스테이지 실패",
         result.cleared ? UIColor::Accent : UIColor::Text, FontStyle::Title);
    resources.Rect(64, 188, 96, 1, 0x80A99CFF);
    Text(64, 224, "획득 점수", UIColor::Muted, FontStyle::Caption);
    char score[64]{};
    std::snprintf(score, sizeof(score), "%d", result.score);
    Text(64, 256, score, UIColor::Text, FontStyle::Title);
    char timer[80]{};
    std::snprintf(timer, sizeof(timer), "전투 시간  %.1f초", static_cast<double>(result.elapsedSeconds));
    Text(64, 312, timer, UIColor::Muted, FontStyle::Caption);
    if (result.saveFailed)
        Text(64, 348, "저장 실패 · 이번 실행 중 해금은 유지됩니다.", UIColor::Danger, FontStyle::Caption);

    const auto menu = GetResultMenu(result);
    for (int i = 0; i < static_cast<int>(menu.size()); ++i)
        MenuItem(64, 390 + i * 50, menu[i].label, m_selected == i);
    Text(64, 556, GetGameInput()->IsNewClassic() ? "Z / J / Enter 결정 · X / K / Esc 스테이지 선택"
                                               : "Z로 결정 · X / Esc로 스테이지 선택",
         UIColor::Muted, FontStyle::Caption);
    return 0;
}
