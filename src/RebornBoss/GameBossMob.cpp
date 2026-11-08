#include "GameBossMob.h"
#include "BulletManager.h"
#include "GameResources.h"
#include <algorithm>
#include <cmath>
#include <numbers>

GameBossMob::GameBossMob(BossType type) : m_type(type)
{
    m_x = 240.0F;
    m_y = BaseY;
    m_health = MaxHealth;
}

void GameBossMob::SetPose(int row)
{
    if (m_pose != row)
    {
        m_pose = row;
        m_poseSeconds = 0.0F;
    }
}

int GameBossMob::Damage(int damage)
{
    const int applied = GameCharacter::Damage(damage);
    if (applied > 0 && !m_defeating && m_castSeconds <= 0.0F && m_hurtSeconds <= 0.0F)
    {
        m_hurtSeconds = 0.32F;
        SetPose(4);
        m_poseSeconds = 0.0F;
    }
    return applied;
}

void GameBossMob::BeginDefeat()
{
    if (m_defeating)
        return;
    m_defeating = true;
    m_defeatSeconds = 0.0F;
    SetPose(6);
}

void GameBossMob::UpdatePresentation(float seconds)
{
    m_poseSeconds += seconds;
    if (m_defeating)
    {
        m_defeatSeconds += seconds;
        if (m_defeatSeconds >= 0.64F)
        {
            SetPose(8);
            m_poseSeconds = m_defeatSeconds - 0.64F;
        }
    }
    else if (m_pose == 7 && m_poseSeconds >= 0.48F)
        SetPose(0);
}

void GameBossMob::Update(float seconds, BulletManager& bullets, float playerX, float playerY)
{
    if (Dead() || m_defeating)
        return;
    m_animationSeconds += seconds;
    m_poseSeconds += seconds;
    m_hurtSeconds = std::max(0.0F, m_hurtSeconds - seconds);
    m_castSeconds = std::max(0.0F, m_castSeconds - seconds);
    const float elapsed = static_cast<float>(m_animationSeconds);
    const float movement = 2.0F * std::numbers::pi_v<float> * elapsed / 10.5F;
    m_x = 240.0F + 100.0F * std::sin(movement);
    m_y = BaseY + 12.0F * std::sin(2.0F * std::numbers::pi_v<float> * elapsed / 7.5F);
    m_shotTimer -= seconds;
    while (m_shotTimer <= 0.000001F)
    {
        if (m_type == BossType::Lillian)
        {
            if (!m_phaseTwo)
                bullets.AddAimedFan(m_x, m_y, playerX, playerY, 7, 8.0F, 155.0F);
            else
            {
                for (int i = 0; i < 36; ++i)
                {
                    const float angle = m_ringAngle + 2.0F * std::numbers::pi_v<float> * i / 36;
                    GameBullet bullet{m_x, m_y, std::sin(angle) * 125.0F,
                                      std::cos(angle) * 125.0F, BulletTeam::Enemy};
                    bullet.orb = true;
                    bullets.Add(bullet);
                }
                if (m_aimNextRing)
                    bullets.AddAimedFan(m_x, m_y, playerX, playerY, 5, 8.0F, 175.0F);
                m_aimNextRing = !m_aimNextRing;
                m_ringAngle = std::fmod(m_ringAngle + std::numbers::pi_v<float> / 30.0F,
                                       2.0F * std::numbers::pi_v<float>);
            }
            m_shotTimer += m_phaseTwo ? 1.0F : 0.85F;
        }
        else if (m_type == BossType::Vivian)
        {
            if (!m_phaseTwo)
                bullets.AddAimedFan(m_x, m_y, playerX, playerY, 5, 6.0F, 155.0F, true);
            else
            {
                bullets.AddAimedFan(m_x - 72.0F, m_y, playerX, playerY, 5, 8.0F, 145.0F, true);
                bullets.AddAimedFan(m_x + 72.0F, m_y, playerX, playerY, 5, 8.0F, 145.0F, true);
            }
            m_shotTimer += m_phaseTwo ? 1.15F : 0.65F;
        }
        else
        {
            const float gap = 0.6F * std::sin(m_ringAngle);
            const int count = m_phaseTwo ? 36 : 6;
            for (int i = 0; i < count; ++i)
            {
                // Seven adjacent slots leave a traversable 70-degree opening.
                if (m_phaseTwo && std::abs(i - 18) <= 3)
                    continue;
                const float angle = m_phaseTwo
                    ? gap + 2.0F * std::numbers::pi_v<float> * (i - 18) / count
                    : m_ringAngle + 2.0F * std::numbers::pi_v<float> * i / count;
                GameBullet bullet{m_x, m_y, std::cos(angle) * 125.0F,
                                  std::sin(angle) * 125.0F, BulletTeam::Enemy};
                bullet.orb = m_phaseTwo;
                bullet.needle = !m_phaseTwo;
                bullets.Add(bullet);
            }
            m_ringAngle = std::fmod(m_ringAngle + std::numbers::pi_v<float> / (m_phaseTwo ? 8.0F : 18.0F),
                                   2.0F * std::numbers::pi_v<float>);
            m_shotTimer += m_phaseTwo ? 1.15F : 0.28F;
        }
        // Finish the cast once; overlapping volleys and hits must not rewind its frames.
        if (m_castSeconds <= 0.0F)
        {
            m_castSeconds = 0.36F;
            m_hurtSeconds = 0.0F;
            SetPose(3);
            m_poseSeconds = 0.0F;
        }
    }
    if (m_castSeconds > 0.0F)
        SetPose(3);
    else if (m_hurtSeconds > 0.0F)
        SetPose(4);
    else
        SetPose(std::cos(movement) < 0.0F ? 1 : 2);
}

bool GameBossMob::AdvancePhase(BulletManager& bullets)
{
    if (Dead() || m_phaseTwo || m_health > MaxHealth / 2)
        return false;
    m_phaseTwo = true;
    m_shotTimer = 1.0F;
    m_ringAngle = 0.0F;
    bullets.ClearEnemy();
    return true;
}

float GameBossMob::DisplayScale() const
{
    return m_type == BossType::Lillian ? RenderScale
         : m_type == BossType::Vivian ? 78.0F / 60.0F : 78.0F / 56.0F;
}

void GameBossMob::Render(const GameResources& resources) const
{
    if ((Dead() && !m_defeating) || (m_defeating && m_defeatSeconds >= 1.12F))
        return;
    const ImageId image = m_type == BossType::Lillian ? ImageId::Lillian
                        : m_type == BossType::Vivian ? ImageId::Vivian : ImageId::Eleanor;
    constexpr float frameSeconds[] = {0.12F, 0.1F, 0.1F, 0.09F, 0.08F, 0.14F, 0.16F, 0.12F, 0.12F};
    const bool loop = m_pose <= 2 || m_pose == 5;
    const int frame = static_cast<int>(m_poseSeconds / frameSeconds[m_pose]);
    const int column = loop ? frame % 4 : std::min(frame, 3);
    const float size = DisplaySize();
    resources.DrawFrame(image, column, m_pose, 64, 64,
                        m_x - size * 0.5F, m_y - size * 0.5F, DisplayScale());
}
