#pragma once
#include "GameResources.h"
#include "GameMob.h"
#include <array>

enum class BossType { Lillian, Vivian, Eleanor };

struct StageSpawn { float x; MobType type; };

struct StageDefinition
{
    const char* name;
    const char* bossName;
    const char* patternNames[2];
    BossType boss;
    ImageId background;
    SoundId music;
    std::array<StageSpawn, 6> spawns;
    float spawnInterval{1.5F};
};

inline const StageDefinition& GetStageDefinition(int stage)
{
    static constexpr StageDefinition stages[] = {
        {"꽃빛 요정의 숲", "릴리안 블룸", {"꽃잎 부채", "만개"},
         BossType::Lillian, ImageId::Forest, SoundId::Forest,
         {{{96, MobType::Patrol}, {384, MobType::Familiar}, {240, MobType::Patrol},
           {240, MobType::Guardian}, {96, MobType::Familiar}, {384, MobType::Patrol}}}, 1.5F},
        {"안개 요괴의 호수", "비비안 미스트우드", {"안개 추적", "거울 안개"},
         BossType::Vivian, ImageId::Lake, SoundId::Lake,
         {{{96, MobType::Familiar}, {384, MobType::Familiar}, {240, MobType::Patrol},
           {144, MobType::Familiar}, {336, MobType::Familiar}, {240, MobType::Guardian}}}, 1.35F},
        {"월광의 결계 신전", "엘레노어 나이트베일", {"월광 나선", "최후의 결계"},
         BossType::Eleanor, ImageId::Shrine, SoundId::Shrine,
         {{{96, MobType::Guardian}, {384, MobType::Familiar}, {240, MobType::Patrol},
           {384, MobType::Guardian}, {96, MobType::Familiar}, {240, MobType::Guardian}}}, 1.2F}
    };
    return stages[stage >= 1 && stage <= 3 ? stage - 1 : 0];
}
