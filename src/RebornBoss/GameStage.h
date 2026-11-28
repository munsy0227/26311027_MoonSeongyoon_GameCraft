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
    SoundId bossMusic;
    std::array<StageSpawn, 10> spawns;
    float spawnInterval{1.5F};
};

inline const StageDefinition& GetStageDefinition(int stage)
{
    static constexpr StageDefinition stages[] = {
        {"꽃빛 요정의 숲", "릴리안 블룸", {"꽃잎과 꽃고리", "만개"},
         BossType::Lillian, ImageId::Forest, SoundId::Forest, SoundId::Boss,
         {{{96, MobType::Patrol}, {208, MobType::BloomWisp}, {384, MobType::Familiar},
           {320, MobType::ThornFairy}, {240, MobType::Patrol}, {368, MobType::BloomWisp},
           {240, MobType::Guardian}, {112, MobType::ThornFairy}, {96, MobType::Familiar},
           {384, MobType::Patrol}}}, 1.4F},
        {"안개 요괴의 호수", "비비안 미스트우드", {"안개 기습", "거울 교차"},
         BossType::Vivian, ImageId::Lake, SoundId::Lake, SoundId::VivianBoss,
         {{{96, MobType::Familiar}, {224, MobType::LotusImp}, {384, MobType::Familiar},
           {320, MobType::ReedArcher}, {240, MobType::Patrol}, {352, MobType::LotusImp},
           {144, MobType::Familiar}, {128, MobType::ReedArcher}, {336, MobType::Familiar},
           {240, MobType::Guardian}}}, 1.25F},
        {"월광의 결계 신전", "엘레노어 나이트베일", {"월광 열주", "교차 결계"},
         BossType::Eleanor, ImageId::Shrine, SoundId::Shrine, SoundId::EleanorBoss,
         {{{96, MobType::Guardian}, {224, MobType::PaperFamiliar}, {384, MobType::Familiar},
           {320, MobType::MoonSentinel}, {240, MobType::Patrol}, {352, MobType::PaperFamiliar},
           {384, MobType::Guardian}, {128, MobType::MoonSentinel}, {96, MobType::Familiar},
           {240, MobType::Guardian}}}, 1.1F}
    };
    return stages[stage >= 1 && stage <= 3 ? stage - 1 : 0];
}
