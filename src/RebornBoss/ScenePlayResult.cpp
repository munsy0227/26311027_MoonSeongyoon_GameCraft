#include "ScenePlayResult.h"
#include "GameInput.h"
#include "GameStage.h"
#include "App.h"
#include <cstdio>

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
    const bool nextStage = result.cleared && result.stage < 3;
    MoveSelection(m_selected, result.cleared ? 3 : 2);
    if (input->CancelPressed())
        g_pApp->ChangeScene(SCENE_LOBBY);
    else if (input->ConfirmPressed())
    {
        g_pApp->Resources().PlaySound(SoundId::MenuConfirm);
        if (nextStage && m_selected == 0)
        {
            if (g_pApp->SelectStage(result.stage + 1))
                g_pApp->ChangeScene(SCENE_PLAY);
        }
        else if (m_selected == (nextStage ? 1 : 0))
        {
            if (g_pApp->SelectStage(result.stage))
                g_pApp->ChangeScene(SCENE_PLAY);
        }
        else
            g_pApp->ChangeScene(result.cleared && result.stage == 3 && m_selected == 2
                               ? SCENE_BEGIN : SCENE_LOBBY);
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
    std::snprintf(stageName, sizeof(stageName), "STAGE %02d · %s", result.stage,
                  GetStageDefinition(result.stage).name);
    Text(64, 64, stageName, UIColor::Muted, FontStyle::Caption);
    Text(64, 120, finalClear ? "루미나리아 정복 성공" : result.cleared ? "스테이지 클리어" : "다시 도전해 보세요",
         result.cleared ? UIColor::Accent : UIColor::Text, FontStyle::Title);
    resources.Rect(64, 188, 96, 1, 0x80A99CFF);
    Text(64, 224, "획득 점수", UIColor::Muted, FontStyle::Caption);
    char score[64]{};
    std::snprintf(score, sizeof(score), "%d", result.score);
    Text(64, 256, score, UIColor::Text, FontStyle::Title);
    char timer[80]{};
    std::snprintf(timer, sizeof(timer), "전투 시간  %.1f초", static_cast<double>(result.elapsedSeconds));
    Text(64, 326, timer, UIColor::Muted, FontStyle::Caption);
    if (result.cleared && !finalClear)
    {
        MenuItem(90, 376, "다음 스테이지", m_selected == 0);
        MenuItem(90, 426, "재도전", m_selected == 1);
        MenuItem(90, 476, "스테이지 선택", m_selected == 2);
    }
    else
    {
        MenuItem(90, 376, "재도전", m_selected == 0);
        MenuItem(90, 426, "스테이지 선택", m_selected == 1);
        if (finalClear)
            MenuItem(90, 476, "타이틀로", m_selected == 2);
    }
    if (result.saveFailed)
        Text(64, 520, "진행 저장 실패 · 이번 실행에서는 해금이 유지됩니다.", UIColor::Accent, FontStyle::Caption);
    Text(64, 556, GetGameInput()->IsNewClassic() ? "Z / J / Enter 결정 · X / K / Esc 스테이지 선택"
                                               : "Z로 결정 · X / Esc로 스테이지 선택",
         UIColor::Muted, FontStyle::Caption);
    return 0;
}
