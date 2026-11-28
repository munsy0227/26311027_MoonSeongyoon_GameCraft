#include "SceneBegin.h"
#include "GameInput.h"
#include "App.h"
#include <windows.h>
#include <cmath>

int SceneBegin::Init()
{
    m_selected = 0;
    m_controls = false;
    m_backgroundSeconds = 0.0F;
    g_pApp->Resources().PlayBgm(SoundId::Menu);
    return 0;
}

int SceneBegin::Update()
{
    m_backgroundSeconds = std::fmod(m_backgroundSeconds + g_pApp->DeltaSeconds(), 20.0F);
    auto* input = GetGameInput();
    if (m_controls)
    {
        const int direction = (input->Pressed(VK_RIGHT) || input->Pressed(VK_NUMPAD6)
                               || (input->IsNewClassic() && input->Pressed('D')) ? 1 : 0)
                            - (input->Pressed(VK_LEFT) || input->Pressed(VK_NUMPAD4)
                               || (input->IsNewClassic() && input->Pressed('A')) ? 1 : 0);
        if (direction != 0)
        {
            input->ToggleControlPreset();
            g_pApp->Resources().PlaySound(SoundId::MenuMove);
            return 0;
        }
        if (input->CancelPressed() || input->ConfirmPressed())
            m_controls = false;
        return 0;
    }
    MoveSelection(m_selected, 3);
    if (input->ConfirmPressed())
    {
        g_pApp->Resources().PlaySound(SoundId::MenuConfirm);
        if (m_selected == 0)
            g_pApp->ChangeScene(SCENE_LOBBY);
        else if (m_selected == 1)
            m_controls = true;
        else
            PostQuitMessage(0);
    }
    return 0;
}

int SceneBegin::Render()
{
    auto& resources = g_pApp->Resources();
    // Overscan keeps every viewport edge covered during the slow drift.
    const float angle = m_backgroundSeconds * (6.283185307F / 20.0F);
    const float x = -12.0F + 8.0F * std::sin(angle);
    const float y = -7.5F + 4.0F * std::sin(angle + 1.570796327F);
    resources.Draw(ImageId::TitleAtmosphere, x, y, 1.025F);
    resources.Rect(0, 0, 480, 600, 0xC8080B13);
    for (int i = 0; i < 24; ++i)
    {
        const DWORD color = (static_cast<DWORD>((24 - i) * 8) << 24) | 0x00080B13;
        resources.Rect(480.0F + i * 8.0F, 0, 8, 600, color);
    }
    if (m_controls)
    {
        resources.Rect(0, 0, 960, 600, 0xD8080B13);
        Text(64, 48, "조작법", UIColor::Text, FontStyle::Title);
        const bool remake = GetGameInput()->IsNewClassic();
        constexpr float tabWidth = 140.0F;
        MenuItem(64, 108, "조작법 1", !remake, tabWidth);
        MenuItem(220, 108, "조작법 2", remake, tabWidth);
        Text(64, 164, remake ? "좌우 방향키 / 숫자패드 4·6 / A·D로 변경 · 이번 실행 동안 유지"
                             : "좌우 방향키 / 숫자패드 4·6으로 변경 · 이번 실행 동안 유지",
             UIColor::Muted, FontStyle::Caption);
        resources.Rect(64, 194, 832, 1, UIColor::Border);
        resources.Rect(520, 218, 1, 208, UIColor::Border);

        Text(64, 214, "전투", UIColor::Accent, FontStyle::Heading);
        constexpr const char* actions[] = {"이동", "사격 (누르기)", "폭탄", "저속 이동", "일시정지"};
        const char* combatKeys[] = {
            remake ? "방향키 / 숫자패드 / WASD" : "방향키 / 숫자패드",
            remake ? "Z / J" : "Z",
            remake ? "X / K" : "X",
            remake ? "Shift / Space / L" : "Shift",
            "Esc"
        };
        for (int i = 0; i < 5; ++i)
        {
            const int row = 258 + i * 38;
            Text(64, row, actions[i], UIColor::Muted, FontStyle::Caption);
            Text(232, row, combatKeys[i], UIColor::Text, FontStyle::Caption);
        }

        Text(552, 214, "메뉴와 대사", UIColor::Accent, FontStyle::Heading);
        Text(552, 258, "메뉴 결정", UIColor::Muted, FontStyle::Caption);
        Text(724, 258, remake ? "Z / J / Enter" : "Z", UIColor::Text, FontStyle::Caption);
        Text(552, 296, "메뉴 취소", UIColor::Muted, FontStyle::Caption);
        Text(724, 296, remake ? "X / K / Esc" : "X / Esc", UIColor::Text, FontStyle::Caption);
        Text(552, 334, "다음 대사", UIColor::Muted, FontStyle::Caption);
        Text(724, 334, "Enter", UIColor::Text, FontStyle::Caption);
        if (remake)
        {
            Text(552, 372, "대사 빨리 넘기기", UIColor::Muted, FontStyle::Caption);
            Text(724, 372, "Ctrl / ; 누르기", UIColor::Text, FontStyle::Caption);
            Text(552, 410, "일시정지 중 R 재도전 · Q 타이틀", UIColor::Muted, FontStyle::Caption);
        }

        resources.Rect(64, 450, 832, 1, UIColor::Border);
        Text(64, 472, "저속 이동 중에는 피격 중심점이 보입니다.", UIColor::Muted, FontStyle::Caption);
        Text(64, 502, "생명·폭탄은 3개로 시작 (최대 5개) · 초록은 점수 · P 10개로 파워 1단계",
             UIColor::Muted, FontStyle::Caption);
        Text(64, 556, remake ? "Z / J / Enter 또는 X / K / Esc로 타이틀 돌아가기"
                             : "Z 또는 X / Esc로 타이틀 돌아가기",
             UIColor::Text, FontStyle::Caption);
    }
    else
    {
        Text(64, 44, "RebornBoss", UIColor::Accent, FontStyle::Caption);
        Text(64, 104, "이세계에 전생했더니", UIColor::Text, FontStyle::Title);
        Text(64, 156, "요정과 요괴들의", UIColor::Text, FontStyle::Title);
        Text(64, 208, "최종 보스가 되었습니다", UIColor::Text, FontStyle::Title);
        resources.Rect(64, 280, 96, 1, 0x80A99CFF);
        Text(64, 302, "수호자들의 탄막을 넘어", UIColor::Muted, FontStyle::Caption);
        MenuItem(64, 350, "게임 시작", m_selected == 0);
        MenuItem(64, 404, "조작법", m_selected == 1);
        MenuItem(64, 458, "종료", m_selected == 2);
        const bool remake = GetGameInput()->IsNewClassic();
        Text(64, 532, remake ? "방향키 / 숫자패드 / WASD로 선택" : "방향키 / 숫자패드로 선택",
             UIColor::Muted, FontStyle::Caption);
        Text(64, 558, remake ? "Z / J / Enter로 결정" : "Z로 결정", UIColor::Text, FontStyle::Caption);
    }
    return 0;
}
