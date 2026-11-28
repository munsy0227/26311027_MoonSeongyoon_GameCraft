#pragma once
#include "GameCharacter.h"
#include "GameStage.h"
class BulletManager;
class GameResources;

class GameBossMob : public GameCharacter
{
public:
    static constexpr int MaxHealth = 500;
    static constexpr float Radius = 24.0F;
    static constexpr float RenderScale = 78.0F / 58.0F;
    static constexpr float RenderSize = 64.0F * RenderScale;
    static constexpr float BaseY = 144.0F;
    GameBossMob(BossType type = BossType::Lillian);
    void Update(float seconds, BulletManager& bullets, float playerX, float playerY);
    void UpdatePresentation(float seconds);
    void BeginDefeat();
    int Damage(int damage) override;
    bool AdvancePhase(BulletManager& bullets);
    bool PhaseTwo() const { return m_phaseTwo; }
    float DisplayScale() const;
    float DisplaySize() const { return 64.0F * DisplayScale(); }
    void Render(const GameResources& resources) const;

private:
    friend void CheckGameplay();
    void SetPose(int row);
    float FireVolley(BulletManager& bullets, float playerX, float playerY) const;
    BossType m_type;
    double m_animationSeconds{};
    float m_poseSeconds{};
    float m_defeatSeconds{};
    float m_hurtSeconds{};
    float m_castSeconds{};
    float m_shotTimer{0.85F};
    int m_volleyIndex{};
    int m_pose{7};
    bool m_phaseTwo{};
    bool m_defeating{};
};
