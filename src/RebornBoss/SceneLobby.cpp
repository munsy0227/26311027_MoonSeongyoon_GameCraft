#include "SceneLobby.h"
#include "GameInput.h"
#include "GameStage.h"
#include "App.h"

int SceneLobby::Init()
{
    m_selected = g_pApp->SelectedStage() - 1;
    m_lockedNotice = false;
    g_pApp->Resources().PlayBgm(SoundId::Menu);
    return 0;
}

int SceneLobby::Update()
{
    const auto* input = GetGameInput();
    if (MoveSelection(m_selected, 3))
        m_lockedNotice = false;
    if (input->CancelPressed())
        g_pApp->ChangeScene(SCENE_BEGIN);
    else if (input->ConfirmPressed())
    {
        if (g_pApp->SelectStage(m_selected + 1))
        {
            g_pApp->Resources().PlaySound(SoundId::MenuConfirm);
            g_pApp->ChangeScene(SCENE_PLAY);
        }
        else
            m_lockedNotice = true;
    }
    return 0;
}

int SceneLobby::Render()
{
    auto& resources = g_pApp->Resources();
    MenuBackground();
    constexpr ImageId characters[] = {
        ImageId::LillianArt, ImageId::VivianArt, ImageId::EleanorArt
    };
    const int unlockedStage = g_pApp->UnlockedStage();
    const bool selectedUnlocked = m_selected < unlockedStage;
    resources.Draw(characters[m_selected], 550, 35, 0.56F,
                   selectedUnlocked ? 0xFFFFFFFF : 0xFFB0B0B0);
    Text(64, 48, "스테이지 선택", UIColor::Text, FontStyle::Title);
    Text(64, 112, "수호자의 영역으로", UIColor::Muted, FontStyle::Caption);
    resources.Rect(64, 152, 96, 1, 0x80A99CFF);
    constexpr const char* numbers[] = {"01", "02", "03"};
    constexpr const char* requirements[] = {
        "", "1스테이지를 클리어하면 열립니다.", "2스테이지를 클리어하면 열립니다."
    };
    for (int i = 0; i < 3; ++i)
    {
        const auto& stage = GetStageDefinition(i + 1);
        const int y = 174 + i * 102;
        const bool selected = i == m_selected;
        const bool unlocked = i < unlockedStage;
        if (selected)
        {
            DrawMenuFocus(64, y - 6, 376.0F);
        }
        Text(100, y + 6, numbers[i], selected ? UIColor::Accent : UIColor::Muted, FontStyle::Caption);
        Text(148, y, stage.name, selected ? UIColor::Text : UIColor::Muted, FontStyle::Heading);
        Text(148, y + 38, stage.bossName, UIColor::Muted, FontStyle::Caption);
        Text(148, y + 66, unlocked ? "플레이 가능" : "잠김",
             selected ? UIColor::Accent : UIColor::Muted, FontStyle::Caption);
        if (!unlocked)
            resources.Draw(ImageId::Lock, 400, y + 64.0F, 0.75F);
        if (i != 2)
            resources.Rect(148, y + 94.0F, 280, 1, 0x5039425A);
    }
    if (!selectedUnlocked)
    {
        if (m_lockedNotice)
        {
            Text(64, 474, "아직 잠겨 있습니다.", UIColor::Danger, FontStyle::Caption);
        }
        Text(64, 503, requirements[m_selected], UIColor::Text, FontStyle::Caption);
    }

    const bool remake = GetGameInput()->IsNewClassic();
    resources.Rect(64, 535, 376, 1, UIColor::Border);
    Text(64, 548, remake ? "방향키 / 숫자패드 / WASD 선택" : "방향키 / 숫자패드 선택",
         UIColor::Muted, FontStyle::Caption);
    Text(64, 574, remake ? "Z / J / Enter 시작 · X / K / Esc 타이틀" : "Z 시작 · X / Esc 타이틀",
         UIColor::Text, FontStyle::Caption);
    return 0;
}
