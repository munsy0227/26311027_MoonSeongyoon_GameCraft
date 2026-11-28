#ifndef NDEBUG
#include "ScenePlay.h"
#include "GameInput.h"
#include "GameResources.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <iterator>
#include <numbers>
#include <utility>

void CheckGameplay()
{
    GameInput controls;
    assert(!controls.IsNewClassic());
    controls.ToggleControlPreset();
    assert(controls.IsNewClassic());
    GameInput defaultControls;
    assert(!defaultControls.IsNewClassic());
    controls.ToggleControlPreset();
    assert(!controls.IsNewClassic());

    const auto almostEqual = [](float a, float b) { return std::abs(a - b) < 0.001F; };
    const auto waves = [](ScenePlay& scene)
    {
        scene.m_stage = 1;
        scene.Reset();
        scene.m_stagePhase = ScenePlay::StagePhase::Waves;
    };
    const auto enemyBullet = [](float x, float y)
    {
        return GameBullet{x, y, 0.0F, 0.0F, BulletTeam::Enemy};
    };
    const auto hasSpeed = [&](const GameBullet& bullet, float speed)
    {
        return std::isfinite(bullet.velocityX) && std::isfinite(bullet.velocityY)
            && almostEqual(std::hypot(bullet.velocityX, bullet.velocityY), speed);
    };
    const auto aimedAt = [&](const GameBullet& bullet, float x, float y, float speed)
    {
        const float dx = x - bullet.x;
        const float dy = y - bullet.y;
        const float distance = std::hypot(dx, dy);
        return almostEqual(bullet.velocityX, dx * speed / distance)
            && almostEqual(bullet.velocityY, dy * speed / distance);
    };
    assert(almostEqual(GameResources::ForestScrollOffset(0), 0));
    assert(almostEqual(GameResources::ForestScrollOffset(0.5F), 12));
    assert(almostEqual(GameResources::ForestScrollOffset(21), 0));
    assert(almostEqual(GameResources::ForestScrollOffset(42.5F), 12));
    assert(almostEqual(GameResources::ForestScrollOffset(20.99F), 503.76F));
    assert(almostEqual(GameResources::ForestScrollOffset(21.01F), 0.24F));

    assert(GameBossMob{}.DisplaySize() > GameBossMob::Radius * 2);
    assert(GamePlayer::RenderWidth > GamePlayer::Radius * 2);
    assert(GamePlayer::RenderHeight > GamePlayer::Radius * 2);
    assert(GamePlayer::ShotOffset > GamePlayer::RenderHeight * 0.5F);
    assert(GameBullet::CullMargin >= std::hypot(16.0F, 24.0F) * GameBullet::RenderScale * 0.5F);
    for (const auto [vx, vy] : {std::pair{0.0F, -100.0F}, std::pair{100.0F, 0.0F},
                                std::pair{0.0F, 100.0F}, std::pair{-100.0F, 0.0F},
                                std::pair{100.0F, -100.0F}, std::pair{-100.0F, -100.0F},
                                std::pair{100.0F, 100.0F}, std::pair{-100.0F, 100.0F}})
    {
        const GameBullet direction{240, 300, vy, vx};
        const float heading = direction.HeadingRadians();
        const float speed = std::hypot(vx, vy);
        assert(std::isfinite(heading));
        assert(almostEqual(std::sin(heading), vx / speed));
        assert(almostEqual(-std::cos(heading), vy / speed));
    }
    assert(almostEqual((GameBullet{240, 300, 0, 0}).HeadingRadians(), 0));

    GamePlayer normal;
    normal.Update(0.1F, 1, 0, false, false);
    assert(almostEqual(normal.X(), 254.37037F));
    GamePlayer diagonal;
    diagonal.Update(0.1F, 1, -1, false, false);
    assert(almostEqual(std::hypot(diagonal.X() - 240, diagonal.Y() - 520), 14.37037F));
    GamePlayer slow;
    slow.Update(0.1F, 1, 0, true, false);
    assert(almostEqual(slow.X(), 245.98766F));
    const float releasedX = normal.X();
    normal.Update(0.5F, 0, 0, false, false);
    assert(almostEqual(normal.X(), releasedX));
    normal.Update(0.1F, 1, 0, false, false);
    assert(almostEqual(normal.X() - releasedX, 14.37037F));
    GamePlayer focus;
    focus.Update(0.2F, 1, 0, false, false);
    const float focusX = focus.X();
    focus.Update(0.05F, 1, 0, true, false);
    assert(almostEqual(focus.X() - focusX, 5.0F));
    GamePlayer reverse;
    reverse.Update(0.1F, 1, 0, false, false);
    const float reverseX = reverse.X();
    reverse.Update(0.01F, -1, 0, false, false);
    assert(reverse.X() > reverseX);
    reverse.Update(0.1F, -1, 0, false, false);
    assert(reverse.X() < reverseX);
    slow.Update(1000, -1, -1, false, false);
    assert(almostEqual(slow.X(), GamePlayer::RenderWidth * 0.5F)
        && almostEqual(slow.Y(), GamePlayer::RenderHeight * 0.5F));
    slow.Update(1000, 1, 1, false, false);
    assert(almostEqual(slow.X(), 480 - GamePlayer::RenderWidth * 0.5F)
        && almostEqual(slow.Y(), 600 - GamePlayer::RenderHeight * 0.5F));
    slow.Update(0.01F, -1, 0, false, false);
    assert(slow.X() < 480 - GamePlayer::RenderWidth * 0.5F);
    GamePlayer stocked;
    assert(stocked.Health() == 3 && stocked.Bombs() == 3 && stocked.Power() == 0);
    assert(stocked.Heal() && stocked.Heal() && !stocked.Heal());
    assert(stocked.AddBomb() && stocked.AddBomb() && !stocked.AddBomb());
    assert(stocked.Health() == 5 && stocked.Bombs() == 5);
    for (int i = 1; i <= GamePlayer::MaxPowerPoints; ++i)
    {
        assert(stocked.AddPower());
        assert(stocked.PowerPoints() == i && stocked.Power() == i / GamePlayer::PowerPerLevel);
    }
    assert(stocked.Power() == 4 && stocked.PowerPoints() == 40 && !stocked.AddPower());
    assert(stocked.UseBomb() && stocked.Bombs() == 4);
    GamePlayer defeated;
    assert(defeated.Damage(3) == 3 && defeated.Dead());
    assert(!defeated.Heal() && !defeated.AddBomb() && !defeated.AddPower());
    assert(defeated.Health() == 0 && defeated.Bombs() == 3 && defeated.Power() == 0);
    GamePlayer thirty;
    GamePlayer sixty;
    for (int i = 0; i < 3; ++i) thirty.Update(1.0F / 30, 1, 0, false, false);
    for (int i = 0; i < 6; ++i) sixty.Update(1.0F / 60, 1, 0, false, false);
    assert(almostEqual(thirty.X(), sixty.X()));

    for (int power = -1; power <= GamePlayer::MaxPower + 1; ++power)
    {
        BulletManager spread;
        assert(spread.Update(0, true, 240, 520, power));
        const int level = std::clamp(power, 0, GamePlayer::MaxPower);
        const auto count = static_cast<std::size_t>(2 * level + 1);
        assert(spread.Count() == count);
        assert(almostEqual(spread.Bullets()[level].y, 520.0F - GamePlayer::ShotOffset));
        for (const auto& bullet : spread.Bullets())
        {
            assert(hasSpeed(bullet, 600) && bullet.team == BulletTeam::Player && bullet.damage == 1);
            assert(bullet.velocityY < 0);
        }
        assert(almostEqual(spread.Bullets()[level].velocityX, 0));
        assert(almostEqual(spread.Bullets()[level].velocityY, -600));
        assert(almostEqual(spread.Bullets().front().velocityX, -spread.Bullets().back().velocityX));
        assert(almostEqual(spread.Bullets().front().velocityY, spread.Bullets().back().velocityY));
        assert(!spread.Update(0.05F, true, 240, 520, power));
        assert(spread.Update(0.07F, true, 240, 520, power));
        assert(spread.Count() == count * 2);
    }
    BulletManager growing;
    growing.Update(0, true, 240, 520, 0);
    growing.Update(0.12F, true, 240, 520, 4);
    assert(growing.Count() == 10 && almostEqual(growing.Bullets().front().velocityX, 0));

    BulletManager fine;
    BulletManager coarse;
    for (int i = 0; i < 95; ++i) fine.Update(0.01F, true, 240, 628);
    for (int i = 0; i < 19; ++i) coarse.Update(0.05F, true, 240, 628);
    assert(fine.Count() == 8 && coarse.Count() == 8);
    fine.Update(100, false, 240, 520);
    assert(fine.Count() == 0);
    coarse.Add(enemyBullet(240, 200));
    coarse.ClearEnemy();
    assert(coarse.Count() == 8);
    coarse.Clear();
    assert(coarse.Count() == 0);
    GameBullet sideways{490, 100, 0, 120, BulletTeam::Enemy};
    sideways.Update(0.1F);
    assert(sideways.Outside());
    assert((GameBullet{240, 621, 0}).Outside());
    assert(!(GameBullet{240, 620, 0}).Outside());
    assert(!(GameBullet{500, 100, 0}).Outside());
    assert((GameBullet{501, 100, 0}).Outside());
    assert(!(GameBullet{-20, 100, 0}).Outside());
    assert((GameBullet{-21, 100, 0}).Outside());
    assert(!(GameBullet{240, -20, 0}).Outside());
    assert((GameBullet{240, -21, 0}).Outside());

    BulletManager aimed;
    aimed.AddAimedFan(240, 100, 96, 500, 3, 8, 150);
    assert(aimed.Count() == 3 && aimedAt(aimed.Bullets()[1], 96, 500, 150));
    const GameBullet snapshot = aimed.Bullets()[1];
    aimed.Update(0.1F, false, 384, 500);
    const auto& released = aimed.Bullets()[1];
    assert(almostEqual(released.velocityX, snapshot.velocityX));
    assert(almostEqual(released.velocityY, snapshot.velocityY));
    assert(almostEqual(released.x, snapshot.x + snapshot.velocityX * 0.1F));
    assert(almostEqual(released.y, snapshot.y + snapshot.velocityY * 0.1F));
    for (const auto& bullet : aimed.Bullets()) assert(hasSpeed(bullet, 150));
    aimed.Clear();
    aimed.AddAimedFan(240, 100, 384, 500, 3, 8, 150);
    assert(aimedAt(aimed.Bullets()[1], 384, 500, 150));
    assert(snapshot.velocityX < 0 && aimed.Bullets()[1].velocityX > 0);
    aimed.Clear();
    aimed.AddAimedFan(240, 100, 240, 100, 3, 8, 150);
    assert(aimed.Count() == 0);

    GamePlayer hurt;
    assert(hurt.Damage(0) == 0 && hurt.Damage(-1) == 0);
    assert(hurt.Damage(1) == 1 && hurt.Health() == 2);
    assert(hurt.Damage(1) == 0 && hurt.Health() == 2);
    assert(hurt.UseBomb() && hurt.Bombs() == 2);
    assert(almostEqual(hurt.InvulnerabilitySeconds(), 1.5F));
    hurt.Update(1.25F, 0, 0, false, false);
    assert(hurt.UseBomb() && almostEqual(hurt.InvulnerabilitySeconds(), 1.0F));
    assert(hurt.UseBomb() && hurt.Bombs() == 0);
    assert(!hurt.UseBomb() && hurt.Bombs() == 0);
    hurt.Update(1.01F, 0, 0, false, false);
    assert(hurt.Damage(5) == 2 && hurt.Dead());
    assert(hurt.Damage(1) == 0 && !hurt.UseBomb());

    GameMob patrol;
    BulletManager patrolBullets;
    patrol.Update(1.4F, patrolBullets, 96, 520);
    assert(patrol.Type() == MobType::Patrol);
    assert(patrolBullets.Count() == 3);
    assert(patrolBullets.Bullets().front().team == BulletTeam::Enemy);
    assert(aimedAt(patrolBullets.Bullets()[1], 96, 520, 90));
    for (const auto& bullet : patrolBullets.Bullets()) assert(hasSpeed(bullet, 90));
    patrol.Update(11);
    assert(patrol.Outside());
    GameMob familiar(240, MobType::Familiar);
    assert(familiar.Type() == MobType::Familiar);
    familiar.Update(0.75F);
    assert(almostEqual(familiar.X(), 288) && almostEqual(familiar.Y(), 17.5F));
    familiar.Update(0.75F);
    assert(almostEqual(familiar.X(), 240) && almostEqual(familiar.Y(), 55));
    familiar.Update(0.75F);
    assert(almostEqual(familiar.X(), 192));
    GameMob leftEdge(32, MobType::Familiar);
    GameMob rightEdge(448, MobType::Familiar);
    leftEdge.Update(2.25F);
    rightEdge.Update(0.75F);
    assert(almostEqual(leftEdge.X(), 32) && almostEqual(rightEdge.X(), 448));
    GameMob guardian(240, MobType::Guardian);
    assert(guardian.Type() == MobType::Guardian);
    guardian.Update(1);
    assert(almostEqual(guardian.Y(), 65));
    guardian.Update(1);
    assert(almostEqual(guardian.Y(), 150));
    guardian.Update(2.5F);
    assert(almostEqual(guardian.Y(), 150));
    guardian.Update(0.5F);
    assert(almostEqual(guardian.Y(), 192.5F));
    assert(guardian.Damage(guardian.Health() - 1) > 0 && !guardian.Dead());
    assert(guardian.Damage(1) == 1 && guardian.Dead());
    GameMob stationary(240, MobType::Guardian);
    BulletManager stationaryShots;
    stationary.Update(1.9F, stationaryShots, 240, 520);
    assert(stationaryShots.Count() == 0);
    stationary.Update(0.1F, stationaryShots, 240, 520);
    assert(stationaryShots.Count() == 5);
    stationary.Update(2, stationaryShots, 240, 520);
    assert(stationaryShots.Count() == 10);
    stationary.Update(2, stationaryShots, 240, 520);
    assert(stationaryShots.Count() == 10 && stationary.Y() > 150);
    constexpr MobType types[] = {MobType::Patrol, MobType::Familiar, MobType::Guardian};
    for (MobType type : types)
    {
        const float interval = type == MobType::Patrol ? 1.4F : type == MobType::Familiar ? 1.6F : 2.0F;
        GameMob behind(240, type);
        BulletManager behindBullets;
        behind.Update(interval, behindBullets, 16, 20);
        assert(behindBullets.Count() == 0);
        GameMob mob30(240, type);
        GameMob mob60(240, type);
        BulletManager shots30;
        BulletManager shots60;
        for (int i = 0; i < 135; ++i) mob30.Update(1.0F / 30, shots30, 240, 520);
        for (int i = 0; i < 270; ++i) mob60.Update(1.0F / 60, shots60, 240, 520);
        const int expected = type == MobType::Patrol ? 9 : type == MobType::Familiar ? 2 : 10;
        assert(shots30.Count() == static_cast<std::size_t>(expected));
        assert(shots60.Count() == static_cast<std::size_t>(expected));
        assert(almostEqual(mob30.X(), mob60.X()) && almostEqual(mob30.Y(), mob60.Y()));
    }

    {
        constexpr struct
        {
            MobType type;
            int health;
            float interval;
            float offset;
            int count;
            float speed;
        } enemies[] = {
            {MobType::Patrol, 5, 1.4F, 0, 3, 90},
            {MobType::Familiar, 6, 1.6F, 0, 1, 85},
            {MobType::Guardian, 8, 2.0F, 0, 5, 80},
            {MobType::BloomWisp, 7, 1.25F, 0, 5, 100},
            {MobType::ThornFairy, 8, 1.4F, 14, 6, 105},
            {MobType::LotusImp, 8, 1.3F, 0, 5, 110},
            {MobType::ReedArcher, 7, 1.5F, 18, 6, 115},
            {MobType::PaperFamiliar, 6, 1.2F, 0, 5, 120},
            {MobType::MoonSentinel, 8, 1.3F, 0, 7, 125}
        };
        BulletManager maxPower;
        maxPower.Update(0.01F, true, 240, 520, GamePlayer::MaxPower);
        assert(maxPower.Count() == 2 * GamePlayer::MaxPower + 1);
        const auto& playerShot = maxPower.Bullets().front();
        assert(playerShot.team == BulletTeam::Player && playerShot.damage == 1 && playerShot.volley != 0);
        for (const auto& pellet : maxPower.Bullets())
        {
            assert(pellet.volley == playerShot.volley);
        }

        GameMob patrolAtMaxPower;
        GameBullet firstShot = playerShot;
        for (const auto& pellet : maxPower.Bullets())
        {
            patrolAtMaxPower.DamageFromShot(pellet);
        }
        assert(patrolAtMaxPower.Health() == 3);
        maxPower.Update(0.12F, true, 240, 520, GamePlayer::MaxPower);
        const GameBullet secondShot = maxPower.Bullets().back();
        assert(secondShot.volley != firstShot.volley);
        assert(patrolAtMaxPower.DamageFromShot(secondShot) == 1);
        assert(patrolAtMaxPower.DamageFromShot(firstShot) == 0);
        assert(patrolAtMaxPower.DamageFromShot(secondShot) == 1);
        assert(patrolAtMaxPower.DamageFromShot(secondShot) == 0 && patrolAtMaxPower.Health() == 1);
        maxPower.Update(0.12F, true, 240, 520, GamePlayer::MaxPower);
        assert(maxPower.Bullets().back().volley != secondShot.volley);
        assert(patrolAtMaxPower.DamageFromShot(maxPower.Bullets().back()) == 1 && patrolAtMaxPower.Dead());

        for (const auto& enemy : enemies)
        {
            GameMob hit(240, enemy.type);
            assert(hit.Health() == enemy.health);
            for (int i = 1; i <= enemy.health; ++i)
            {
                assert(hit.Damage(firstShot.damage) == 1);
                assert(hit.Dead() == (i == enemy.health));
            }

            GameMob preview(240, enemy.type);
            preview.Update(2 * enemy.interval);
            const float muzzleY = preview.Y() + preview.RenderSize() * 0.5F;
            const float muzzleX = preview.X() - enemy.offset;
            for (float targetY : {muzzleY, preview.Y() + 1.0F})
            {
                GameMob close(240, enemy.type);
                BulletManager closeShots;
                close.Update(enemy.interval, closeShots, 240, -1000);
                close.Update(enemy.interval - 0.1F, closeShots, muzzleX, targetY);
                assert(closeShots.Count() == 0);
                close.Update(0.1F, closeShots, muzzleX, targetY);
                assert(closeShots.Count() == static_cast<std::size_t>(enemy.count));
                for (int i = 0; i < enemy.count; ++i)
                {
                    const auto& shot = closeShots.Bullets()[i];
                    assert(shot.team == BulletTeam::Enemy && hasSpeed(shot, enemy.speed));
                    const bool rightOrigin = i >= enemy.count / 2;
                    assert(almostEqual(shot.x, close.X() + (rightOrigin ? enemy.offset : -enemy.offset)));
                }
                if (targetY == muzzleY)
                {
                    const auto& center = closeShots.Bullets()[enemy.offset > 0 ? 1 : enemy.count / 2];
                    assert(almostEqual(center.velocityX, 0) && almostEqual(center.velocityY, enemy.speed));
                }
            }
        }
    }

    ScenePlay scene;
    scene.Reset();
    assert(scene.DialogueCount() == 8 && scene.m_dialogueIndex == 0);
    // A held/repeating Enter carried into dialogue cannot consume the first line.
    for (int i = 0; i < 60; ++i) assert(!scene.UpdateDialogue(1.0F / 60, true, true, false));
    assert(scene.m_dialogueIndex == 0 && scene.m_elapsedSeconds == 0);
    assert(!scene.UpdateDialogue(0.01F, false, false, false));
    assert(scene.UpdateDialogue(0.01F, true, true, false));
    assert(scene.m_dialogueIndex == 1);
    for (int i = 0; i < 60; ++i) assert(!scene.UpdateDialogue(1.0F / 60, true, true, false));
    assert(scene.m_dialogueIndex == 1);
    // Shooting has no dialogue advance input and combat also remains frozen.
    for (int i = 0; i < 60; ++i)
    {
        scene.Tick(1.0F / 60, 1, 0, false, true);
        assert(!scene.UpdateDialogue(1.0F / 60, false, false, false));
    }
    assert(scene.m_dialogueIndex == 1 && scene.m_bullets.Count() == 0 && scene.m_elapsedSeconds == 0);
    scene.m_paused = true;
    assert(!scene.UpdateDialogue(30, false, false, true));
    assert(scene.m_dialogueIndex == 1 && scene.m_fastDialogueSeconds == 0);
    scene.m_paused = false;
    assert(!scene.UpdateDialogue(0.119F, false, false, true));
    assert(scene.UpdateDialogue(0.002F, false, false, true) && scene.m_dialogueIndex == 2);
    while (scene.DialogueCount() > 0)
    {
        scene.UpdateDialogue(0.01F, false, false, false);
        assert(scene.UpdateDialogue(0.01F, true, true, false));
    }
    assert(scene.m_stagePhase == ScenePlay::StagePhase::Waves && scene.m_dialogueIndex == 0);
    assert(!scene.UpdateDialogue(30, false, true, true));
    scene.Reset();
    scene.m_stagePhase = ScenePlay::StagePhase::BossIntro;
    assert(scene.DialogueCount() == 14 && !scene.UpdateDialogue(0.01F, true, true, false));
    for (int i = 0; i < 14; ++i)
    {
        assert(scene.m_dialogueIndex == i);
        scene.UpdateDialogue(0.01F, false, false, false);
        assert(scene.UpdateDialogue(0.01F, true, true, false));
    }
    assert(scene.m_stagePhase == ScenePlay::StagePhase::Boss && scene.m_elapsedSeconds == 0);
    assert(scene.m_bullets.Count() == 0 && scene.m_boss.Health() == 500);
    waves(scene);
    scene.Tick(0.8F, 0, 0, false, false);
    assert(scene.m_mobs.size() == 1);
    const float elapsed = scene.m_elapsedSeconds;
    const float forestOffset = GameResources::ForestScrollOffset(elapsed);
    const float spawnTimer = scene.m_spawnTimer;
    const float mobY = scene.m_mobs.front().Y();
    const float playerX = scene.m_player.X();
    scene.m_player.Damage(1);
    scene.m_pickups.push_back({400, 200, ScenePlay::PickupType::Score});
    scene.m_scorePopups.push_back({240, 400});
    scene.m_paused = true;
    scene.Tick(30, 1, 0, true, true, true);
    assert(almostEqual(scene.m_elapsedSeconds, elapsed));
    assert(almostEqual(GameResources::ForestScrollOffset(scene.m_elapsedSeconds), forestOffset));
    assert(almostEqual(scene.m_spawnTimer, spawnTimer));
    assert(almostEqual(scene.m_mobs.front().Y(), mobY));
    assert(almostEqual(scene.m_player.X(), playerX) && scene.m_bullets.Count() == 0);
    assert(almostEqual(scene.m_player.InvulnerabilitySeconds(), 1.5F));
    assert(scene.m_player.Bombs() == 3);
    assert(scene.m_pickups.front().age == 0 && scene.m_pickups.front().y == 200);
    assert(scene.m_scorePopups.front().age == 0);
    scene.m_paused = false;
    scene.Tick(0.05F, 0, 0, false, true);
    assert(almostEqual(scene.m_elapsedSeconds, elapsed + 0.05F));
    assert(almostEqual(GameResources::ForestScrollOffset(scene.m_elapsedSeconds), forestOffset + 1.2F));
    assert(scene.m_bullets.Count() == 1);

    waves(scene);
    scene.Tick(5.4F, 0, 0, false, false);
    assert(scene.m_stagePhase == ScenePlay::StagePhase::Waves && scene.m_mobs.size() == 4);
    assert(scene.m_player.Health() == 3);
    for (MobType type : {MobType::Patrol, MobType::BloomWisp, MobType::Familiar, MobType::ThornFairy})
        assert(std::any_of(scene.m_mobs.begin(), scene.m_mobs.end(),
                          [type](const GameMob& mob) { return mob.Type() == type; }));

    // 충돌 경계와 무적, 겹친 탄환의 중복 피해를 확인한다.
    waves(scene);
    scene.m_bullets.Add(enemyBullet(scene.m_player.X() + 9.01F, scene.m_player.Y()));
    scene.Collide();
    assert(scene.m_player.Health() == 3);
    scene.m_bullets.Clear();
    scene.m_bullets.Add(enemyBullet(scene.m_player.X() + 9.0F, scene.m_player.Y()));
    scene.m_bullets.Add(enemyBullet(scene.m_player.X(), scene.m_player.Y()));
    scene.Collide();
    assert(scene.m_player.Health() == 2 && scene.m_bullets.Count() == 0);
    scene.m_bullets.Add(enemyBullet(scene.m_player.X(), scene.m_player.Y()));
    scene.Collide();
    assert(scene.m_player.Health() == 2);

    waves(scene);
    GameMob target(240);
    target.Update(2);
    target.Damage(target.Health() - 1);
    scene.m_mobs.push_back(target);
    scene.m_mobs.push_back(target);
    scene.m_bullets.Add({240, target.Y(), 0});
    scene.Collide();
    assert(scene.m_score == 0 && scene.m_mobs.size() == 1);
    const auto dropCount = scene.m_pickups.size();
    assert(dropCount >= 2 && dropCount <= 3);
    assert(scene.m_mobs.front().Health() == 1 && scene.m_bullets.Count() == 0);
    scene.Collide();
    assert(scene.m_score == 0 && scene.m_pickups.size() == dropCount);
    scene.m_mobs.front().Update(11);
    scene.Collide();
    assert(scene.m_mobs.empty() && scene.m_score == 0 && scene.m_pickups.size() == dropCount);
    for (auto& item : scene.m_pickups) { item.x = scene.m_player.X(); item.y = scene.m_player.Y(); }
    scene.UpdatePickups(0);
    assert(scene.m_score == 100 && scene.m_player.Power() == 0 && scene.m_player.PowerPoints() == 1 && scene.m_pickups.empty());
    assert(scene.m_scorePopups.size() == 1);
    scene.UpdatePickups(0);
    assert(scene.m_score == 100 && scene.m_player.Power() == 0 && scene.m_player.PowerPoints() == 1);

    waves(scene);
    GameMob fastTarget(240);
    fastTarget.Update(260.0F / 60.0F);
    fastTarget.Damage(fastTarget.Health() - 1);
    scene.m_mobs.push_back(fastTarget);
    scene.m_bullets.Add({240, 300, -600});
    scene.Tick(0.2F, 0, 0, false, false);
    assert(scene.m_score == 0 && scene.m_mobs.empty() && scene.m_pickups.size() >= 2);

    // Check every combination of live inventory and the uniform 0..99 roll.
    constexpr int healthDropRates[] = {33, 25, 17, 8, 0};
    constexpr int bombDropRates[] = {33, 26, 20, 13, 7, 0};
    static_assert(std::size(healthDropRates) == GamePlayer::MaxHealth);
    static_assert(std::size(bombDropRates) == GamePlayer::MaxBombs + 1);
    for (int health = 1; health <= GamePlayer::MaxHealth; ++health)
    {
        for (int bombs = 0; bombs <= GamePlayer::MaxBombs; ++bombs)
        {
            waves(scene);
            if (scene.m_player.Health() > health)
            {
                assert(scene.m_player.Damage(scene.m_player.Health() - health) > 0);
            }
            while (scene.m_player.Health() < health)
            {
                assert(scene.m_player.Heal());
            }
            while (scene.m_player.Bombs() > bombs)
            {
                assert(scene.m_player.UseBomb());
            }
            while (scene.m_player.Bombs() < bombs)
            {
                assert(scene.m_player.AddBomb());
            }

            int healthDrops = 0;
            int bombDrops = 0;
            for (int roll = 0; roll < 100; ++roll)
            {
                scene.m_pickups.clear();
                const float edge = roll % 2 == 0 ? -1000.0F : 1000.0F;
                scene.DropLoot(edge, edge, roll);
                assert(scene.m_pickups.size() == 2 || scene.m_pickups.size() == 3);
                assert(scene.m_pickups[0].type == ScenePlay::PickupType::Score);
                assert(scene.m_pickups[1].type == ScenePlay::PickupType::Power);
                if (scene.m_pickups.size() == 3)
                {
                    const auto type = scene.m_pickups[2].type;
                    assert(type == ScenePlay::PickupType::Health || type == ScenePlay::PickupType::Bomb);
                    healthDrops += type == ScenePlay::PickupType::Health;
                    bombDrops += type == ScenePlay::PickupType::Bomb;
                }
                for (const auto& item : scene.m_pickups)
                {
                    assert(item.x >= 14 && item.x <= 466 && item.y >= 14 && item.y <= 586);
                }
            }
            assert(healthDrops == healthDropRates[health - 1]);
            assert(bombDrops == bombDropRates[bombs]);
        }
    }
    waves(scene);
    assert(scene.m_player.Damage(GamePlayer::MaxHealth) > 0 && scene.m_player.Dead());
    scene.DropLoot(240, 300, 0);
    assert(scene.m_pickups.size() == 2);
    waves(scene);
    scene.m_pickups.push_back({scene.m_player.X() + 22.01F, scene.m_player.Y(), ScenePlay::PickupType::Score});
    scene.UpdatePickups(0);
    assert(scene.m_score == 0 && scene.m_pickups.size() == 1);
    scene.m_pickups.front().x = scene.m_player.X() + 22.0F;
    scene.UpdatePickups(0);
    assert(scene.m_score == 100 && scene.m_pickups.empty());
    waves(scene);
    scene.m_pickups.push_back({scene.m_player.X() + 36, scene.m_player.Y(), ScenePlay::PickupType::Score});
    scene.UpdatePickups(0.05F);
    assert(scene.m_pickups.front().attracted && almostEqual(scene.m_pickups.front().x, scene.m_player.X() + 25));
    scene.UpdatePickups(0.02F);
    assert(scene.m_score == 100 && scene.m_pickups.empty());
    for (const auto type : {ScenePlay::PickupType::Score, ScenePlay::PickupType::Power})
    {
        waves(scene);
        scene.m_pickups.push_back({scene.m_player.X() + 36.01F, scene.m_player.Y(), type});
        scene.UpdatePickups(0.1F);
        assert(!scene.m_pickups.front().attracted && almostEqual(scene.m_pickups.front().y, 516));
        scene.UpdatePickups(0.4F);
        assert(!scene.m_pickups.front().attracted && almostEqual(scene.m_pickups.front().y, 532.5F));
        scene.m_pickups.front().attracted = true;
        scene.m_pickups.front().x = 400;
        scene.UpdatePickups(0);
        assert(!scene.m_pickups.front().attracted);
        scene.UpdatePickups(12);
        assert(scene.m_pickups.empty() && scene.m_score == 0 && scene.m_player.PowerPoints() == 0);
    }
    for (const auto type : {ScenePlay::PickupType::Health, ScenePlay::PickupType::Bomb})
    {
        waves(scene);
        scene.m_pickups.push_back({scene.m_player.X() + 80, scene.m_player.Y(), type});
        scene.UpdatePickups(0.05F);
        assert(scene.m_pickups.front().attracted && almostEqual(scene.m_pickups.front().x, scene.m_player.X() + 66));
        scene.UpdatePickups(0.2F);
        assert(scene.m_pickups.empty());
        assert(type == ScenePlay::PickupType::Health ? scene.m_player.Health() == 4 : scene.m_player.Bombs() == 4);
    }
    ScenePlay falling30;
    ScenePlay falling60;
    waves(falling30); waves(falling60);
    falling30.m_pickups.push_back({100, 100, ScenePlay::PickupType::Power});
    falling60.m_pickups = falling30.m_pickups;
    for (int i = 0; i < 30; ++i) falling30.UpdatePickups(1.0F / 30);
    for (int i = 0; i < 60; ++i) falling60.UpdatePickups(1.0F / 60);
    assert(almostEqual(falling30.m_pickups.front().y, 157.5F));
    assert(almostEqual(falling30.m_pickups.front().y, falling60.m_pickups.front().y));
    waves(scene);
    for (int i = 0; i < 3; ++i)
    {
        scene.m_pickups.push_back({240, 520, ScenePlay::PickupType::Health});
        scene.m_pickups.push_back({240, 520, ScenePlay::PickupType::Bomb});
    }
    for (int i = 0; i < GamePlayer::MaxPowerPoints + 2; ++i) scene.m_pickups.push_back({240, 520, ScenePlay::PickupType::Power});
    scene.UpdatePickups(0);
    assert(scene.m_player.Health() == 5 && scene.m_player.Bombs() == 5 && scene.m_player.Power() == 4 && scene.m_player.PowerPoints() == 40);
    assert(scene.m_pickups.empty() && scene.m_score == 0);
    waves(scene);
    scene.m_player.Damage(2);
    scene.m_player.Update(2, 0, 0, false, false);
    scene.m_pickups.push_back({240, 520, ScenePlay::PickupType::Health});
    scene.m_bullets.Add(enemyBullet(240, 520));
    scene.Tick(0.01F, 0, 0, false, false);
    assert(scene.m_player.Dead() && scene.m_stagePhase == ScenePlay::StagePhase::Finished);
    assert(scene.m_pickups.size() == 1 && scene.m_player.Health() == 0);

    waves(scene);
    scene.m_bullets.Add(enemyBullet(240, 200));
    scene.m_bullets.Add({240, 300, 0});
    scene.Tick(0.05F, 0, 0, false, false, true);
    assert(scene.m_player.Bombs() == 2 && scene.m_player.Health() == 3);
    assert(scene.m_bullets.Count() == 1);
    assert(scene.m_bullets.Bullets().front().team == BulletTeam::Player);
    scene.Tick(0.05F, 0, 0, false, false, false);
    assert(scene.m_player.Bombs() == 2);
    scene.Tick(0.01F, 0, 0, false, false, true);
    scene.Tick(0.01F, 0, 0, false, false, true);
    scene.Tick(0.01F, 0, 0, false, false, true);
    assert(scene.m_player.Bombs() == 0);

    waves(scene);
    scene.m_waveSeconds = 89.99F;
    scene.m_pickups.push_back({400, 200, ScenePlay::PickupType::Power});
    scene.m_mobs.emplace_back(96);
    scene.m_bullets.Add(enemyBullet(400, 200));
    scene.Tick(0.02F, 0, 0, false, false);
    assert(scene.m_stagePhase == ScenePlay::StagePhase::BossIntro);
    assert(scene.m_dialogueIndex == 0 && !scene.m_dialogueReady && scene.m_fastDialogueSeconds == 0);
    assert(scene.m_mobs.empty() && scene.m_bullets.Count() == 0);
    assert(scene.m_pickups.size() == 1);
    const float dialogueItemAge = scene.m_pickups.front().age;
    const float dialogueItemY = scene.m_pickups.front().y;
    const float dialogueTime = scene.m_elapsedSeconds;
    const float dialogueBossX = scene.m_boss.X();
    const float dialogueBossY = scene.m_boss.Y();
    scene.m_player.Damage(1);
    scene.Tick(30, 1, 0, false, true, true);
    assert(almostEqual(scene.m_elapsedSeconds, dialogueTime));
    assert(almostEqual(GameResources::ForestScrollOffset(scene.m_elapsedSeconds),
                       GameResources::ForestScrollOffset(dialogueTime)));
    assert(almostEqual(scene.m_pickups.front().age, dialogueItemAge));
    assert(almostEqual(scene.m_pickups.front().y, dialogueItemY));
    assert(almostEqual(scene.m_boss.X(), dialogueBossX) && almostEqual(scene.m_boss.Y(), dialogueBossY));
    assert(almostEqual(scene.m_player.InvulnerabilitySeconds(), 1.5F));
    assert(scene.m_player.Bombs() == 3);

    GameBossMob moving;
    BulletManager movingShots;
    moving.Update(2.625F, movingShots, 240, 520);
    assert(almostEqual(moving.X(), 340) && !almostEqual(moving.Y(), 144));
    for (int i = 0; i < 28; ++i)
    {
        moving.Update(0.25F, movingShots, 240, 520);
        assert(moving.X() >= 140 && moving.X() <= 340);
        assert(moving.Y() >= 132 && moving.Y() <= 156);
    }
    moving = GameBossMob{};
    assert(almostEqual(moving.X(), 240) && almostEqual(moving.Y(), 144));

    waves(scene);
    scene.m_stagePhase = ScenePlay::StagePhase::Boss;
    scene.Tick(0.4F, 0, 0, false, false);
    const float pausedBossX = scene.m_boss.X();
    const float pausedBossY = scene.m_boss.Y();
    const float pausedBossTime = scene.m_elapsedSeconds;
    scene.m_paused = true;
    scene.Tick(30, 1, 0, false, true, true);
    assert(almostEqual(scene.m_boss.X(), pausedBossX) && almostEqual(scene.m_boss.Y(), pausedBossY));
    assert(almostEqual(scene.m_elapsedSeconds, pausedBossTime));
    scene.m_paused = false;
    scene.Tick(0.1F, 0, 0, false, false);
    assert(!almostEqual(scene.m_boss.X(), pausedBossX));

    waves(scene);
    scene.m_stagePhase = ScenePlay::StagePhase::Boss;
    scene.m_boss.Damage(499);
    scene.m_player.Damage(2);
    scene.m_player.Update(2, 0, 0, false, false);
    scene.m_bullets.Add({scene.m_boss.X(), scene.m_boss.Y(), 0});
    scene.m_bullets.Add(enemyBullet(scene.m_player.X(), scene.m_player.Y()));
    scene.Collide();
    assert(scene.m_stagePhase == ScenePlay::StagePhase::BossDefeat && scene.m_cleared);
    assert(scene.m_player.Dead() && scene.m_boss.Dead() && !scene.m_boss.PhaseTwo());
    assert(scene.m_score == 5000);
    scene.Collide();
    assert(scene.m_score == 5000);

    waves(scene);
    scene.m_player.Damage(2);
    scene.m_player.Update(2, 0, 0, false, false);
    scene.m_bullets.Add(enemyBullet(scene.m_player.X(), scene.m_player.Y()));
    scene.Collide();
    assert(scene.m_stagePhase == ScenePlay::StagePhase::Finished && !scene.m_cleared);
    scene.m_player = GamePlayer{};
    scene.m_player.Heal(); scene.m_player.Heal();
    scene.m_player.AddBomb(); scene.m_player.AddBomb();
    scene.m_player.AddPower();
    scene.m_pickups.push_back({240, 200, ScenePlay::PickupType::Score});
    scene.m_scorePopups.push_back({240, 400});
    scene.m_score = 1234;
    scene.m_paused = true;
    scene.Reset();
    assert(scene.m_stagePhase == ScenePlay::StagePhase::Intro);
    assert(scene.m_player.Health() == 3 && scene.m_player.Bombs() == 3 && scene.m_player.Power() == 0 && scene.m_player.PowerPoints() == 0);
    assert(almostEqual(scene.m_player.InvulnerabilitySeconds(), 0));
    assert(scene.m_score == 0 && scene.m_elapsedSeconds == 0 && scene.m_waveSeconds == 0);
    assert(GameResources::ForestScrollOffset(scene.m_elapsedSeconds) == 0);
    assert(scene.m_bullets.Count() == 0 && scene.m_mobs.empty() && scene.m_effects.empty());
    assert(scene.m_pickups.empty() && scene.m_scorePopups.empty());
    assert(scene.m_dialogueIndex == 0 && !scene.m_dialogueReady && scene.m_fastDialogueSeconds == 0);
    assert(scene.m_boss.Health() == 500 && !scene.m_boss.PhaseTwo());
    assert(almostEqual(scene.m_boss.X(), 240) && almostEqual(scene.m_boss.Y(), 144));
    assert(!scene.m_paused && !scene.m_cleared);
    scene.Tick(10, 1, 0, true, true, true);
    assert(scene.m_elapsedSeconds == 0 && scene.m_bullets.Count() == 0);

    // 스테이지별 적 구성, 처치 후 대사와 최종 엔딩을 실제 전이로 확인한다.
    const auto advanceAll = [](ScenePlay& play)
    {
        const int count = play.DialogueCount();
        assert(count > 0);
        for (int i = 0; i < count; ++i)
        {
            assert(play.m_dialogueIndex == i);
            play.UpdateDialogue(0.01F, false, false, false);
            assert(play.UpdateDialogue(0.01F, true, true, false));
        }
    };
    {
        ScenePlay cheat;
        cheat.m_stage = 3;
        cheat.Reset();
        assert(!cheat.DefeatBossForCheat());
        assert(cheat.m_player.Damage(1) == 1 && cheat.m_player.UseBomb());
        assert(cheat.ApplyFullCheat() && cheat.m_player.Power() == GamePlayer::MaxPower);
        cheat.m_player.Update(60, 0, 0, false, false);
        assert(cheat.m_player.InvulnerabilitySeconds() == 0);
        assert(cheat.m_player.Damage(20) == 0);
        assert(cheat.m_player.Health() == 2 && cheat.m_player.Bombs() == 2);
        cheat.m_mobs.emplace_back(240);
        cheat.m_bullets.Add(enemyBullet(240, 200));
        assert(cheat.SkipToBossForCheat());
        assert(cheat.m_mobs.empty() && cheat.m_bullets.Count() == 0);
        assert(cheat.m_stagePhase == ScenePlay::StagePhase::BossIntro && cheat.DialogueCount() == 14);
        assert(!cheat.SkipToBossForCheat() && cheat.m_elapsedSeconds == 0);

        cheat.m_paused = true;
        assert(cheat.DefeatBossForCheat());
        assert(cheat.m_boss.Dead() && cheat.m_cleared && cheat.m_paused);
        assert(cheat.m_stagePhase == ScenePlay::StagePhase::BossDefeat && cheat.m_score == 5000);
        assert(!cheat.DefeatBossForCheat() && !cheat.ApplyFullCheat());
        cheat.UpdatePresentation(2);
        assert(cheat.m_stagePhase == ScenePlay::StagePhase::BossDefeat);
        cheat.m_paused = false;
        cheat.UpdatePresentation(2);
        assert(cheat.m_stagePhase == ScenePlay::StagePhase::ClearDialogue);
        advanceAll(cheat);
        assert(cheat.m_stagePhase == ScenePlay::StagePhase::Ending);
        advanceAll(cheat);
        assert(cheat.m_stagePhase == ScenePlay::StagePhase::Finished && cheat.m_score == 5000);

        cheat.Reset();
        assert(cheat.m_player.Power() == 0 && cheat.m_player.Damage(1) == 1);
        advanceAll(cheat);
        assert(cheat.SkipToBossForCheat());
        advanceAll(cheat);
        assert(cheat.m_stagePhase == ScenePlay::StagePhase::Boss && cheat.DefeatBossForCheat());
    }

    for (int stage = 1; stage <= 3; ++stage)
    {
        scene.m_stage = stage;
        scene.Reset();
        assert(scene.DialogueCount() == 8);
        advanceAll(scene);
        assert(scene.m_stagePhase == ScenePlay::StagePhase::Waves);
        scene.Tick(0.76F, 0, 0, false, false);
        assert(scene.m_mobs.size() == 1);
        assert(scene.m_mobs[0].Type() == GetStageDefinition(stage).spawns[0].type);
        scene.m_waveSeconds = 89.99F;
        scene.Tick(0.02F, 0, 0, false, false);
        assert(scene.m_stagePhase == ScenePlay::StagePhase::BossIntro && scene.DialogueCount() == 14);
        advanceAll(scene);
        assert(scene.m_stagePhase == ScenePlay::StagePhase::Boss);
        scene.m_boss.Damage(500);
        scene.Collide();
        assert(scene.m_stagePhase == ScenePlay::StagePhase::BossDefeat && scene.m_cleared);
        assert(scene.m_score == 5000 && scene.DialogueCount() == 0);
        assert(scene.m_bullets.Count() == 0 && scene.m_mobs.empty());
        scene.m_pickups.push_back({400, 200, ScenePlay::PickupType::Power});
        const float clearTime = scene.m_elapsedSeconds;
        scene.Tick(30, 1, 1, false, true, true);
        assert(almostEqual(scene.m_elapsedSeconds, clearTime));
        assert(scene.m_pickups.back().age == 0 && scene.m_player.Bombs() == 3);
        scene.m_paused = true;
        scene.UpdatePresentation(30);
        assert(scene.m_clearSeconds == 0);
        scene.m_paused = false;
        scene.UpdatePresentation(1.99F);
        assert(scene.m_stagePhase == ScenePlay::StagePhase::BossDefeat);
        scene.UpdatePresentation(0.02F);
        assert(scene.m_stagePhase == ScenePlay::StagePhase::ClearDialogue && scene.DialogueCount() == 6);
        assert(!scene.UpdateDialogue(0.01F, true, true, false));
        scene.Collide();
        scene.Tick(30, 1, 0, false, true, true);
        assert(scene.m_score == 5000 && almostEqual(scene.m_elapsedSeconds, clearTime));
        assert(scene.m_pickups.back().age == 0 && scene.m_player.Bombs() == 3);
        advanceAll(scene);
        if (stage == 3)
        {
            assert(scene.m_stagePhase == ScenePlay::StagePhase::Ending && scene.DialogueCount() == 8);
            assert(!scene.UpdateDialogue(0.01F, true, true, false));
            advanceAll(scene);
        }
        assert(scene.m_stagePhase == ScenePlay::StagePhase::Finished && scene.m_cleared);
        assert(scene.m_score == 5000 && almostEqual(scene.m_elapsedSeconds, clearTime));
        scene.Reset();
        assert(scene.m_stage == stage && scene.m_stagePhase == ScenePlay::StagePhase::Intro);
        assert(scene.m_score == 0 && scene.m_elapsedSeconds == 0 && !scene.m_clearCommitted && !scene.m_saveFailed);
        assert(scene.m_player.Health() == 3 && scene.m_player.Bombs() == 3 && scene.m_player.PowerPoints() == 0);
    }

    {
        const auto updateBoss = [&](GameBossMob& boss, float seconds, BulletManager& shots, float playerX, float playerY)
        {
            const auto first = shots.Count();
            boss.Update(seconds, shots, playerX, playerY);
            for (auto i = first; i < shots.Count(); ++i)
            {
                const auto& shot = shots.Bullets()[i];
                assert(shot.team == BulletTeam::Enemy);
                assert(almostEqual(shot.x, boss.X()) && almostEqual(shot.y, boss.Y()));
            }
        };
        const auto checkVolley = [&](const BulletManager& shots, std::size_t first, std::size_t count,
                                     float speed, bool needle, bool orb)
        {
            assert(first + count <= shots.Count());
            for (std::size_t i = first; i < first + count; ++i)
            {
                const auto& shot = shots.Bullets()[i];
                assert(shot.team == BulletTeam::Enemy && shot.needle == needle && shot.orb == orb);
                assert(hasSpeed(shot, speed));
            }
        };
        const auto checkMoonRow = [&](const BulletManager& shots, std::size_t first, bool phaseTwo, bool right)
        {
            const int lanes = phaseTwo ? 19 : 15;
            const int gap = lanes / 2 + (right ? 2 : -2);
            const float center = phaseTwo ? (right ? 288.0F : 192.0F) : 240.0F;
            for (int lane = 0; lane < lanes; ++lane)
            {
                if (std::abs(lane - gap) <= 1)
                    continue;
                const auto& shot = shots.Bullets()[first++];
                assert(shot.team == BulletTeam::Enemy && shot.orb && !shot.needle);
                const float laneX = center + (lane - lanes / 2) * (phaseTwo ? 24.0F : 31.0F);
                assert(aimedAt(shot, laneX, 520, phaseTwo ? 220.0F : 168.0F));
            }
        };

        for (BossType type : {BossType::Lillian, BossType::Vivian, BossType::Eleanor})
        {
            GameBossMob boss(type);
            BulletManager shots;
            updateBoss(boss, 0.84F, shots, 96, 520);
            assert(shots.Count() == 0);
            updateBoss(boss, 0.01F, shots, 96, 520);
            if (type == BossType::Lillian)
            {
                assert(shots.Count() == 7 && aimedAt(shots.Bullets()[3], 96, 520, 155));
                checkVolley(shots, 0, 7, 155, false, false);
                updateBoss(boss, 0.68F, shots, 96, 520);
                assert(shots.Count() == 19);
                checkVolley(shots, 7, 12, 115, false, true);
            }
            else if (type == BossType::Vivian)
            {
                assert(shots.Count() == 5 && aimedAt(shots.Bullets()[2], 96, 520, 163));
                checkVolley(shots, 0, 5, 163, true, false);
                updateBoss(boss, 0.54F, shots, 96, 520);
                assert(shots.Count() == 10 && aimedAt(shots.Bullets()[7], 168, 520, 144));
                checkVolley(shots, 5, 5, 144, false, false);
            }
            else
            {
                assert(shots.Count() == 7 && aimedAt(shots.Bullets()[3], 96, 520, 180));
                checkVolley(shots, 0, 7, 180, true, false);
                updateBoss(boss, 0.70F, shots, 96, 520);
                assert(shots.Count() == 19);
                checkMoonRow(shots, 7, false, false);
                updateBoss(boss, 0.90F, shots, 96, 520);
                updateBoss(boss, 0.70F, shots, 96, 520);
                assert(shots.Count() == 38);
                checkMoonRow(shots, 26, false, true);
            }

            shots.Add({240, 300, 0});
            boss.Damage(GameBossMob::MaxHealth / 2);
            assert(boss.AdvancePhase(shots) && boss.PhaseTwo());
            assert(shots.Count() == 1 && shots.Bullets()[0].team == BulletTeam::Player);
            assert(!boss.AdvancePhase(shots));
            updateBoss(boss, 0.99F, shots, 384, 520);
            assert(shots.Count() == 1);
            updateBoss(boss, 0.01F, shots, 384, 520);
            if (type == BossType::Lillian)
            {
                assert(shots.Count() == 25);
                checkVolley(shots, 1, 24, 138, false, true);
                updateBoss(boss, 0.64F, shots, 384, 520);
                assert(shots.Count() == 34 && aimedAt(shots.Bullets()[29], 384, 520, 178));
                checkVolley(shots, 25, 9, 178, false, false);
                updateBoss(boss, 0.84F, shots, 384, 520);
                assert(shots.Count() == 47);
                checkVolley(shots, 34, 13, 150, false, false);
                assert(aimedAt(shots.Bullets()[40], boss.X() - 132, boss.Y() + 250, 150));
                updateBoss(boss, 0.46F, shots, 384, 520);
                assert(shots.Count() == 71);
            }
            else if (type == BossType::Vivian)
            {
                assert(shots.Count() == 15);
                assert(aimedAt(shots.Bullets()[4], 510, 520, 158));
                assert(aimedAt(shots.Bullets()[11], 258, 520, 158));
                checkVolley(shots, 1, 14, 158, true, false);
                updateBoss(boss, 0.74F, shots, 384, 520);
                assert(shots.Count() == 20);
                checkVolley(shots, 15, 5, 205, false, false);
                updateBoss(boss, 0.52F, shots, 384, 520);
                assert(shots.Count() == 31);
                checkVolley(shots, 20, 11, 95, false, true);
                assert(aimedAt(shots.Bullets()[25], 329, 520, 95));
                updateBoss(boss, 0.53F, shots, 384, 520);
                assert(shots.Count() == 45);
            }
            else
            {
                assert(shots.Count() == 17);
                checkMoonRow(shots, 1, true, false);
                updateBoss(boss, 0.70F, shots, 384, 520);
                assert(shots.Count() == 34 && aimedAt(shots.Bullets()[22], 384, 520, 218));
                checkVolley(shots, 17, 11, 218, true, false);
                checkVolley(shots, 28, 6, 192, false, false);
                updateBoss(boss, 0.42F, shots, 384, 520);
                assert(shots.Count() == 48);
                checkVolley(shots, 34, 14, 202, true, false);
                assert(aimedAt(shots.Bullets()[37], boss.X() - 105, boss.Y() + 260, 202));
                assert(aimedAt(shots.Bullets()[44], boss.X() + 164, boss.Y() + 260, 202));
                updateBoss(boss, 0.40F, shots, 384, 520);
                assert(shots.Count() == 64);
                checkMoonRow(shots, 48, true, true);
            }
            const auto count = shots.Count();
            boss.Damage(GameBossMob::MaxHealth / 2);
            boss.BeginDefeat();
            assert(boss.Dead() && !boss.AdvancePhase(shots));
            updateBoss(boss, 10, shots, 240, 520);
            boss.UpdatePresentation(2);
            assert(shots.Count() == count);

            GameBossMob close(type);
            BulletManager closeShots;
            close.Damage(GameBossMob::MaxHealth / 2);
            assert(close.AdvancePhase(closeShots));
            GameBossMob preview = close;
            updateBoss(preview, 1.0F, closeShots, 240, 520);
            assert(closeShots.Count() > 0);
            closeShots.Clear();
            updateBoss(close, 1.0F, closeShots, preview.X(), preview.Y());
            assert(closeShots.Count() == 0);

            for (bool phaseTwo : {false, true})
            {
                GameBossMob boss30(type);
                GameBossMob boss60(type);
                BulletManager shots30;
                BulletManager shots60;
                if (phaseTwo)
                {
                    boss30.Damage(GameBossMob::MaxHealth / 2);
                    boss60.Damage(GameBossMob::MaxHealth / 2);
                    assert(boss30.AdvancePhase(shots30) && boss60.AdvancePhase(shots60));
                }
                for (int frame = 0; frame < 141; ++frame) updateBoss(boss30, 1.0F / 30, shots30, 240, 520);
                for (int frame = 0; frame < 282; ++frame) updateBoss(boss60, 1.0F / 60, shots60, 240, 520);
                assert(shots30.Count() > 0 && shots30.Count() == shots60.Count());
                assert(almostEqual(boss30.X(), boss60.X()) && almostEqual(boss30.Y(), boss60.Y()));
            }
        }
    }

    // Rapid damage still applies, but cannot restart or interrupt the cast animation.
    for (BossType type : {BossType::Lillian, BossType::Vivian, BossType::Eleanor})
    {
        GameBossMob casting(type);
        BulletManager shots;
        casting.UpdatePresentation(0.48F);
        casting.Update(0.85F, shots, 240, 520);
        assert(casting.m_pose == 3 && almostEqual(casting.m_poseSeconds, 0));
        for (int i = 1; i <= 3; ++i)
        {
            casting.Update(0.1F, shots, 240, 520);
            assert(casting.Damage(1) == 1);
            assert(casting.m_pose == 3 && almostEqual(casting.m_poseSeconds, 0.1F * i));
        }
        assert(casting.Health() == 497 && casting.m_poseSeconds >= 0.27F);
        casting.Update(0.07F, shots, 240, 520);
        assert(casting.m_castSeconds == 0 && casting.m_pose != 3);
    }
    GameBossMob hurtBoss;
    BulletManager hurtShots;
    hurtBoss.UpdatePresentation(0.48F);
    assert(hurtBoss.Damage(1) == 1 && hurtBoss.m_pose == 4);
    for (int i = 1; i <= 3; ++i)
    {
        hurtBoss.Update(0.08F, hurtShots, 240, 520);
        const float remaining = hurtBoss.m_hurtSeconds;
        assert(hurtBoss.Damage(1) == 1);
        assert(hurtBoss.m_pose == 4 && almostEqual(hurtBoss.m_poseSeconds, 0.08F * i));
        assert(almostEqual(hurtBoss.m_hurtSeconds, remaining));
    }
    assert(hurtBoss.Health() == 496);
    hurtBoss.Update(0.09F, hurtShots, 240, 520);
    assert(hurtBoss.m_hurtSeconds == 0 && hurtBoss.m_pose != 4);

    {
        // Stage-specific enemies keep their movement and cadence, and fire from visible positions.
        constexpr MobType additions[] = {
            MobType::BloomWisp, MobType::ThornFairy, MobType::LotusImp,
            MobType::ReedArcher, MobType::PaperFamiliar, MobType::MoonSentinel
        };
        constexpr float intervals[] = {1.25F, 1.4F, 1.3F, 1.5F, 1.2F, 1.3F};
        // Sample beyond the 4.5s volley boundary to avoid float-rounding ambiguity.
        for (int index = 0; index < 6; ++index)
        {
            const MobType type = additions[index];
            GameMob mob30(240, type);
            GameMob mob60(240, type);
            BulletManager shots30;
            BulletManager shots60;
            assert(mob30.CellSize() == (index % 2 == 0 ? 32 : 40));
            for (int frame = 0; frame < 138; ++frame)
            {
                mob30.Update(1.0F / 30, shots30, 240, 520);
                assert(mob30.X() >= 32 && mob30.X() <= 448);
            }
            for (int frame = 0; frame < 276; ++frame)
                mob60.Update(1.0F / 60, shots60, 240, 520);
            assert(shots30.Count() >= 10 && shots30.Count() == shots60.Count());
            assert(almostEqual(mob30.X(), mob60.X()) && almostEqual(mob30.Y(), mob60.Y()));
            for (const auto& shot : shots30.Bullets())
            {
                assert(shot.team == BulletTeam::Enemy && std::isfinite(shot.velocityX) && std::isfinite(shot.velocityY));
                assert(std::hypot(shot.velocityX, shot.velocityY) >= 99.99F);
                assert(shot.x >= 0 && shot.x <= 480 && shot.y >= 0 && shot.y <= 600);
                assert(520 - shot.y > 0);
            }

            GameMob cautious(240, type);
            BulletManager cautiousShots;
            const float interval = intervals[index];
            cautious.Update(interval, cautiousShots, 240, -1000);
            assert(cautiousShots.Count() == 0);
            cautious.Update(0.1F, cautiousShots, 240, 520);
            assert(cautiousShots.Count() == 0);
            cautious.Update(interval - 0.1F, cautiousShots, 240, 520);
            assert(cautiousShots.Count() >= 5 && cautiousShots.Count() <= 7);
            GameMob below(240, type);
            BulletManager belowShots;
            below.Update(20, belowShots, 240, 1000);
            assert(below.Outside() && belowShots.Count() == 0);
            const float deadX = mob30.X();
            const float deadY = mob30.Y();
            const auto deadShots = shots30.Count();
            assert(mob30.Damage(mob30.Health()) > 0 && mob30.Dead());
            mob30.Update(20, shots30, 240, 520);
            assert(mob30.X() == deadX && mob30.Y() == deadY && shots30.Count() == deadShots);
        }

        constexpr MobType oldOrder[3][6] = {
            {MobType::Patrol, MobType::Familiar, MobType::Patrol,
             MobType::Guardian, MobType::Familiar, MobType::Patrol},
            {MobType::Familiar, MobType::Familiar, MobType::Patrol,
             MobType::Familiar, MobType::Familiar, MobType::Guardian},
            {MobType::Guardian, MobType::Familiar, MobType::Patrol,
             MobType::Guardian, MobType::Familiar, MobType::Guardian}
        };
        constexpr SoundId bossMusic[] = {SoundId::Boss, SoundId::VivianBoss, SoundId::EleanorBoss};
        for (int stage = 1; stage <= 3; ++stage)
        {
            const auto& definition = GetStageDefinition(stage);
            const MobType firstNew = additions[(stage - 1) * 2];
            const MobType secondNew = additions[(stage - 1) * 2 + 1];
            int originalCount = 0;
            int firstCount = 0;
            int secondCount = 0;
            for (const auto& spawn : definition.spawns)
            {
                assert(spawn.x >= 32 && spawn.x <= 448);
                if (spawn.type == firstNew) ++firstCount;
                else if (spawn.type == secondNew) ++secondCount;
                else
                {
                    assert(originalCount < 6 && spawn.type == oldOrder[stage - 1][originalCount]);
                    ++originalCount;
                }
            }
            assert(definition.spawns.size() == 10 && originalCount == 6 && firstCount == 2 && secondCount == 2);
            assert(definition.bossMusic == bossMusic[stage - 1]);
            ScenePlay roster;
            roster.m_stage = stage;
            roster.Reset();
            roster.m_stagePhase = ScenePlay::StagePhase::Waves;
            roster.Tick(5.4F, 0, 0, false, false);
            assert(roster.m_player.Health() == 3 && roster.m_stagePhase == ScenePlay::StagePhase::Waves);
            for (MobType expected : {firstNew, secondNew})
                assert(std::any_of(roster.m_mobs.begin(), roster.m_mobs.end(),
                                  [expected](const GameMob& mob) { return mob.Type() == expected; }));
        }
    }

}
#endif
