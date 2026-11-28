#include "GameBossMob.h"
#include "BulletManager.h"
#include "GameResources.h"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace
{
    void AddOrbRing(BulletManager& bullets, float x, float y, int count, float degrees, float speed)
    {
        constexpr float RadiansPerDegree = std::numbers::pi_v<float> / 180.0F;
        for (int i = 0; i < count; ++i)
        {
            const float angle = (degrees + 360.0F * i / count) * RadiansPerDegree;
            GameBullet bullet{x, y, std::cos(angle) * speed, std::sin(angle) * speed, BulletTeam::Enemy};
            bullet.orb = true;
            bullets.Add(bullet);
        }
    }

    void AddMoonLanes(BulletManager& bullets, float x, float y, bool phaseTwo, bool towardRight)
    {
        const int laneCount = phaseTwo ? 19 : 15;
        const int middleLane = laneCount / 2;
        const int gapLane = middleLane + (towardRight ? 2 : -2);
        const float spacing = phaseTwo ? 24.0F : 31.0F;
        const float speed = phaseTwo ? 220.0F : 168.0F;
        const float offset = towardRight ? 48.0F : -48.0F;
        const float laneCenter = 240.0F + (phaseTwo ? offset : 0.0F);
        const float dy = 520.0F - y;
        // Aim through slots on the lower playfield, leaving the gap visible as the fan opens.
        for (int lane = 0; lane < laneCount; ++lane)
        {
            if (std::abs(lane - gapLane) <= 1)
                continue;
            const float dx = laneCenter + (lane - middleLane) * spacing - x;
            const float scale = speed / std::hypot(dx, dy);
            GameBullet bullet{x, y, dy * scale, dx * scale, BulletTeam::Enemy};
            bullet.orb = true;
            bullets.Add(bullet);
        }
    }
}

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

float GameBossMob::FireVolley(BulletManager& bullets, float playerX, float playerY) const
{
    const int attacksPerRound = m_phaseTwo ? 3 : 2;
    const int attack = m_volleyIndex % attacksPerRound;
    const int round = m_volleyIndex / attacksPerRound;
    const bool firstAttack = attack == 0;
    const bool areaAttack = firstAttack == m_phaseTwo;
    const bool towardRight = round % 2 != 0;
    constexpr float EmitterClearance = Radius + 14.0F;
    const bool canFire = std::hypot(playerX - m_x, playerY - m_y) >= EmitterClearance;
    const auto fan = [&](float targetX, float targetY, int count, float step, float speed, bool needle = false)
    {
        if (canFire)
        {
            if (std::hypot(targetX - m_x, targetY - m_y) <= 0.001F)
            {
                targetY = m_y + 1.0F;
            }
            bullets.AddAimedFan(m_x, m_y, targetX, targetY, count, step, speed, needle);
        }
    };

    if (m_phaseTwo && attack == 2)
    {
        if (m_type == BossType::Lillian)
        {
            fan(m_x + (towardRight ? 132.0F : -132.0F), m_y + 250.0F, 13, 5.5F, 150.0F);
            return 0.46F;
        }
        if (m_type == BossType::Vivian)
        {
            const std::size_t first = bullets.Count();
            fan(playerX + (towardRight ? 55.0F : -55.0F), playerY, 11, 10.0F, 95.0F);
            for (std::size_t i = first; i < bullets.Count(); ++i)
            {
                bullets.Bullets()[i].orb = true;
            }
            return 0.53F;
        }

        const float leftReach = towardRight ? 164.0F : 105.0F;
        const float rightReach = towardRight ? 105.0F : 164.0F;
        fan(m_x - leftReach, m_y + 260.0F, 7, 7.0F, 202.0F, true);
        fan(m_x + rightReach, m_y + 260.0F, 7, 7.0F, 202.0F, true);
        return 0.40F;
    }

    if (m_type == BossType::Lillian)
    {
        if (areaAttack)
        {
            if (canFire)
            {
                const float rotation = static_cast<float>(round) * (m_phaseTwo ? 4.0F : 7.0F);
                AddOrbRing(bullets, m_x, m_y, m_phaseTwo ? 24 : 12, rotation,
                           m_phaseTwo ? 138.0F : 115.0F);
            }
            return m_phaseTwo ? 0.64F : 1.02F;
        }
        fan(playerX, playerY, m_phaseTwo ? 9 : 7, 8.0F, m_phaseTwo ? 178.0F : 155.0F);
        return m_phaseTwo ? 0.84F : 0.68F;
    }

    if (m_type == BossType::Vivian)
    {
        if (m_phaseTwo)
        {
            if (firstAttack)
            {
                fan(playerX + 126.0F, playerY, 7, 8.0F, 158.0F, true);
                fan(playerX - 126.0F, playerY, 7, 8.0F, 158.0F, true);
                return 0.74F;
            }
            fan(playerX, playerY, 5, 7.0F, 205.0F);
            return 0.52F;
        }
        if (firstAttack)
        {
            fan(playerX, playerY, 5, 6.0F, 163.0F, true);
            return 0.54F;
        }
        fan(playerX + (towardRight ? -72.0F : 72.0F), playerY, 5, 13.0F, 144.0F);
        return 0.83F;
    }

    if (areaAttack)
    {
        if (canFire)
        {
            AddMoonLanes(bullets, m_x, m_y, m_phaseTwo, towardRight);
        }
        return m_phaseTwo ? 0.70F : 0.90F;
    }
    if (m_phaseTwo)
    {
        fan(playerX, playerY, 11, 7.0F, 218.0F, true);
        fan(playerX + (towardRight ? 80.0F : -80.0F), playerY, 6, 13.0F, 192.0F);
        return 0.42F;
    }
    fan(playerX, playerY, 7, 9.0F, 180.0F, true);
    return 0.70F;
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
        m_shotTimer += FireVolley(bullets, playerX, playerY);
        m_volleyIndex = (m_volleyIndex + 1) % (m_phaseTwo ? 12 : 8);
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
    m_volleyIndex = 0;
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
