#include "GameMob.h"
#include "BulletManager.h"
#include "GameResources.h"
#include <algorithm>
#include <cmath>
#include <iterator>
#include <numbers>

namespace
{
    struct MobDefinition
    {
        ImageId image;
        int cell;
        int health;
        float interval;
        int count;
        float spacing;
        float speed;
        float originOffset;
        bool needle;
        bool orb;
    };
    constexpr MobDefinition MobDefinitions[] = {
        {ImageId::PatrolFairy, 32, 3, 1.4F, 3, 8, 90, 0, false, false},
        {ImageId::MistFamiliar, 32, 3, 1.6F, 1, 8, 85, 0, false, false},
        {ImageId::BarrierGuardian, 40, 5, 2.0F, 5, 12, 80, 0, false, false},
        {ImageId::BloomWisp, 32, 4, 1.25F, 5, 7, 100, 0, false, false},
        {ImageId::ThornFairy, 40, 6, 1.4F, 3, 9, 105, 14, false, false},
        {ImageId::LotusImp, 32, 5, 1.3F, 5, 6, 110, 0, false, true},
        {ImageId::ReedArcher, 40, 6, 1.5F, 3, 7, 115, 18, true, false},
        {ImageId::PaperFamiliar, 32, 5, 1.2F, 5, 7, 120, 0, true, false},
        {ImageId::MoonSentinel, 40, 7, 1.3F, 7, 8, 125, 0, false, true}
    };
    static_assert(std::size(MobDefinitions) == static_cast<size_t>(MobType::MoonSentinel) + 1);

    const MobDefinition& Definition(MobType type)
    {
        return MobDefinitions[static_cast<size_t>(type)];
    }
}

GameMob::GameMob(float x, MobType type) : m_type(type), m_spawnX(x)
{
    const auto& definition = Definition(type);
    m_x = x;
    m_y = -20.0F;
    m_health = definition.health;
    m_shotTimer = definition.interval;
}

int GameMob::CellSize() const
{
    return Definition(m_type).cell;
}

void GameMob::Update(float seconds)
{
    if (Dead())
        return;
    m_animationSeconds += seconds;
    const float elapsed = static_cast<float>(m_animationSeconds);
    constexpr float turn = 2.0F * std::numbers::pi_v<float>;
    switch (m_type)
    {
    case MobType::Familiar:
        m_x = std::clamp(m_spawnX + 48.0F * std::sin(turn * elapsed / 3.0F), 32.0F, 448.0F);
        m_y = -20.0F + 50.0F * elapsed;
        break;
    case MobType::Guardian:
        m_y = elapsed < 2.0F ? -20.0F + 85.0F * elapsed
                            : elapsed <= 4.5F ? 150.0F : 150.0F + 85.0F * (elapsed - 4.5F);
        break;
    case MobType::BloomWisp:
        m_x = std::clamp(m_spawnX + 88.0F * std::sin(turn * elapsed / 4.0F), 32.0F, 448.0F);
        m_y = -20.0F + 55.0F * elapsed;
        break;
    case MobType::ThornFairy:
        m_x = std::clamp(m_spawnX + 24.0F * std::sin(turn * std::clamp(elapsed - 1.5F, 0.0F, 3.0F) / 3.0F),
                         32.0F, 448.0F);
        m_y = elapsed < 1.5F ? -20.0F + 120.0F * elapsed
                            : elapsed <= 4.5F ? 160.0F : 160.0F + 95.0F * (elapsed - 4.5F);
        break;
    case MobType::LotusImp:
        m_x = std::clamp(m_spawnX + 52.0F * std::sin(turn * elapsed / 2.8F), 32.0F, 448.0F);
        m_y = -20.0F + 52.0F * elapsed + 10.0F * std::sin(turn * elapsed / 1.4F);
        break;
    case MobType::ReedArcher:
        m_x = std::clamp(m_spawnX + (m_spawnX < 240.0F ? 28.0F : -28.0F) * elapsed, 32.0F, 448.0F);
        m_y = -20.0F + 58.0F * elapsed;
        break;
    case MobType::PaperFamiliar:
        m_x = std::clamp(m_spawnX + 72.0F * (2.0F / std::numbers::pi_v<float>)
                        * std::asin(std::sin(turn * elapsed / 2.4F)), 32.0F, 448.0F);
        m_y = -20.0F + 72.0F * elapsed;
        break;
    case MobType::MoonSentinel:
        m_x = std::clamp(m_spawnX + 64.0F * std::sin(turn * std::clamp(elapsed - 1.8F, 0.0F, 3.2F) / 3.2F),
                         32.0F, 448.0F);
        m_y = elapsed < 1.8F ? -20.0F + 100.0F * elapsed
                            : elapsed <= 5.0F ? 160.0F : 160.0F + 100.0F * (elapsed - 5.0F);
        break;
    default:
        m_y = -20.0F + 60.0F * elapsed;
        break;
    }
}

void GameMob::Update(float seconds, BulletManager& bullets, float playerX, float playerY)
{
    Update(seconds);
    if (Dead() || Outside())
        return;
    const auto& definition = Definition(m_type);
    m_shotTimer -= seconds;
    while (m_shotTimer <= 0.000001F)
    {
        const float sourceY = m_y + RenderSize() * 0.5F;
        const bool stationary = (m_type != MobType::Guardian
                || (m_animationSeconds >= 2.0 - 0.00001 && m_animationSeconds <= 4.5 + 0.00001))
            && (m_type != MobType::ThornFairy
                || (m_animationSeconds >= 1.5 - 0.00001 && m_animationSeconds <= 4.5 + 0.00001))
            && (m_type != MobType::MoonSentinel
                || (m_animationSeconds >= 1.8 - 0.00001 && m_animationSeconds <= 5.0 + 0.00001));
        const int origins = definition.originOffset > 0.0F ? 2 : 1;
        for (int origin = 0; origin < origins; ++origin)
        {
            const float sourceX = m_x + (origins == 2
                ? (origin == 0 ? -definition.originOffset : definition.originOffset) : 0.0F);
            const float dx = playerX - sourceX;
            const float dy = playerY - sourceY;
            if (!stationary || m_y < 0.0F || sourceX < 0.0F || sourceX > 480.0F
                || sourceY < 0.0F || sourceY > 600.0F
                || dy <= 0.0F || dx * dx + dy * dy < 96.0F * 96.0F)
                continue;
            const size_t first = bullets.Count();
            bullets.AddAimedFan(sourceX, sourceY, playerX, playerY,
                                definition.count, definition.spacing, definition.speed, definition.needle);
            if (definition.orb)
                for (size_t i = first; i < bullets.Count(); ++i)
                    bullets.Bullets()[i].orb = true;
        }
        // Unsafe or moving volleys still consume their slot instead of building a burst.
        m_shotTimer += definition.interval;
    }
}

void GameMob::Render(const GameResources& resources) const
{
    if (Dead())
        return;
    const int column = static_cast<int>(m_animationSeconds / 0.12F) % 4;
    const auto& definition = Definition(m_type);
    const float halfSize = RenderSize() * 0.5F;
    resources.DrawFrame(definition.image, column, 0, definition.cell, definition.cell,
                        m_x - halfSize, m_y - halfSize, RenderScale);
}
