#include "ScenePlay.h"
#include "GameInput.h"
#include "App.h"
#include <algorithm>
#include <cstdio>
#include <iterator>
#include <cmath>
#include "GameStage.h"

namespace
{
    constexpr float WaveDurationSeconds = 90.0F;

    enum class Speaker { Leon, Lillian, Vivian, Eleanor };
    struct DialogueLine { Speaker speaker; const char* line1; const char* line2; };
    struct SpeakerInfo { const char* name; ImageId portrait; };
    constexpr SpeakerInfo Speakers[] = {
        {"레온 애쉬포드", ImageId::LeonPortrait}, {"릴리안 블룸", ImageId::LillianPortrait},
        {"비비안 미스트우드", ImageId::VivianPortrait}, {"엘레노어 나이트베일", ImageId::EleanorPortrait}
    };
    constexpr DialogueLine IntroDialogue[3][8] = {
        {
        {Speaker::Leon, "분명 내 방에서 잠들었는데...", "눈을 뜨니 숲이라니. 전생인가?"},
        {Speaker::Leon, "보라색 망토에 붉은 마력 문양.", "누가 봐도 최종 보스의 차림이군!"},
        {Speaker::Leon, "좋아. 이 숲을 내 영지로 삼겠다.", "큰 나무 밑에 성을 짓고 낮잠을..."},
        {Speaker::Lillian, "거기, 망토 입은 분!", "발밑의 꽃부터 피해서 걸어요!"},
        {Speaker::Leon, "오, 벌써 내 등장을 알아봤나?", "숲의 지배자를 맞이할 준비는..."},
        {Speaker::Lillian, "침입자를 알아본 거예요.", "그쪽 길은 요정들이 지키고 있어요."},
        {Speaker::Leon, "첫 영지에는 시련도 따르는 법!", "길만 비켜 주면 서로 편할 텐데."},
        {Speaker::Lillian, "편한 건 그쪽뿐이잖아요.", "꽃 한 송이도 밟지 말고 와 봐요!"},
        }, {
            {Speaker::Leon, "숲 다음은 호수인가. 훌륭하군!", "여름 별장에 어울리는 경치다."},
            {Speaker::Vivian, "별장 주인은 안개 속에서도 잘 보이네.", "그 뻔뻔한 망토 덕분인가?"},
            {Speaker::Leon, "레온 애쉬포드다. 이름을 기억해 둬라.", "호수를 차지하면 배도 한 척..."},
            {Speaker::Vivian, "배보다 길 찾는 법부터 배우지?", "안개 속에선 같은 자리만 돌 텐데."},
            {Speaker::Leon, "최종 보스에게 길을 잃는다는 말은 없다.", "새 영지를 꼼꼼히 둘러보는 거다!"},
            {Speaker::Vivian, "좋아, 그럼 우리 사역마들을 따라와.", "다들 길 안내에는 소질이 없지만."},
            {Speaker::Leon, "괜찮다. 마력 구슬은 잘 줍고 있으니.", "이쪽이 영지 조사에 더 도움이 된다."},
            {Speaker::Vivian, "그 구슬 따라 물에 빠지진 말고.", "호수에 손님 하나 더 건지고 싶진 않아."}
        }, {
            {Speaker::Leon, "숲과 호수를 지나 드디어 신전이다!", "저 안에 내 왕좌가 있겠지?"},
            {Speaker::Eleanor, "발을 멈춰라, 레온 애쉬포드.", "이곳은 루미나리아의 마지막 결계다."},
            {Speaker::Leon, "벌써 내 이름이 알려졌나?", "역시 지배자는 등장부터 남다르군."},
            {Speaker::Eleanor, "꽃을 밟고 호수를 시끄럽게 만든 자라더군.", "네가 지나온 곳에서 연락을 받았다."},
            {Speaker::Leon, "소문은 늘 과장되는 법이지.", "나는 조용히 살 땅을 찾을 뿐이다."},
            {Speaker::Eleanor, "그 땅에는 이미 살아가는 이들이 있다.", "그들의 평온도 생각해 보았나?"},
            {Speaker::Leon, "내가 지배하면 모두 편해질 것이다!", "아마도. 우선 왕좌부터 확인하고..."},
            {Speaker::Eleanor, "그 대답이라면 길을 열 수 없다.", "결계의 흐름을 읽어야 나를 만날 것이다."}
        }
    };
    constexpr DialogueLine BossDialogue[3][14] = {
        {
        {Speaker::Leon, "드디어 이 숲의 책임자를 찾았군!", "오늘부터 이곳은 내 영지다!"},
        {Speaker::Lillian, "남의 집에 들어오자마자 무슨 소리예요?", "저는 이 숲을 지키는 릴리안이에요."},
        {Speaker::Leon, "레온 애쉬포드. 곧 이세계의 최종 보스.", "통치에 앞서 나무 그늘부터..."},
        {Speaker::Lillian, "그 통치라는 게 설마 낮잠인가요?", "요정들이 일하는 동안 혼자만요?"},
        {Speaker::Leon, "최종 보스에게도 휴식은 필요하다.", "싸우지 않고 영지를 얻을 방법은..."},
        {Speaker::Lillian, "있죠. 정복하겠다는 말부터 거둬요.", "그러면 손님용 그늘은 빌려줄게요."},
        {Speaker::Leon, "빌리는 건 최종 보스답지 않다!", "초록 구슬쯤은 주워 줄 수도 있다만."},
        {Speaker::Lillian, "흘린 마력을 치워 주면 좋긴 하죠.", "그걸로 주인이 되는 건 아니에요."},
        {Speaker::Leon, "P 문양의 마력까지 모으면...", "내 마법도 훨씬 넓게 퍼질 테지!"},
        {Speaker::Lillian, "힘을 모을 생각만 가득하네요.", "꽃을 피할 생각도 좀 해 줘요."},
        {Speaker::Leon, "꽃만 피하면 길을 열어 주겠나?", "나도 품위 없는 정복은 사양이지."},
        {Speaker::Lillian, "우리 숲을 빼앗으려는 동안은 안 돼요.", "요정들 대신 제가 상대할게요."},
        {Speaker::Leon, "좋다! 최종 보스의 첫 무대를 열겠다!", "레온 애쉬포드, 영지 확보를 개시한다!"},
        {Speaker::Lillian, "첫 무대부터 남의 집이라니...", "꽃잎 사이로 잘 피해 보세요!"},
        }, {
            {Speaker::Vivian, "안개를 뚫고 왔네. 제법인데?", "신발은 아직 마른 편이야?"},
            {Speaker::Leon, "위대한 정복자에게 그 정도는 문제없다!", "망토 끝이 좀 무거워졌을 뿐이다."},
            {Speaker::Vivian, "호수 주인이 되겠다는 사람이 물을 싫어해?", "관리하기 힘들겠는걸."},
            {Speaker::Leon, "관리는 유능한 부하에게 맡기면 된다.", "나는 경치와 낮잠을 담당하지."},
            {Speaker::Vivian, "직책 배분은 빠르네. 동의는 받았고?", "여기 주민들은 제법 까다로워."},
            {Speaker::Leon, "그대가 대표라면 이야기하자.", "햇볕 좋은 물가만 내주면..."},
            {Speaker::Vivian, "여긴 안개가 자주 끼는데.", "장소부터 잘못 골랐구나."},
            {Speaker::Leon, "그럼 안개도 내 영지의 장식으로 삼겠다!", "신비로운 최종 보스에게 어울리지."},
            {Speaker::Vivian, "말은 잘하네. 발도 그만큼 빠를까?", "내 마법은 네가 있던 자리를 기억해."},
            {Speaker::Leon, "나를 계속 따라오는 마법인가?", "사생활은 지켜 줬으면 하는데."},
            {Speaker::Vivian, "쏘고 나면 따라가지 않아.", "거기 서 있지만 않으면 되지."},
            {Speaker::Leon, "친절한 설명이군. 이미 내 편이 된 건가?", "그럼 전투는 생략해도..."},
            {Speaker::Vivian, "네가 호수를 포기하면 생략해 줄게.", "아니면 양쪽 안개를 잘 봐."},
            {Speaker::Leon, "좋다! 젖은 망토의 원한을 보여 주겠다!", "호수 영지 확보, 지금 시작이다!"}
        }, {
            {Speaker::Eleanor, "마지막 결계 앞까지 왔구나.", "돌아가겠다면 지금도 늦지 않았다."},
            {Speaker::Leon, "여기까지 왔는데 돌아갈 수는 없지!", "왕좌에서 쉬기 직전이란 말이다."},
            {Speaker::Eleanor, "이 결계는 누군가의 휴식을 위해 세운 게 아니다.", "숲과 호수, 그곳의 삶을 지키고 있다."},
            {Speaker::Leon, "그렇다면 내가 지켜 주면 되지 않나?", "아주 강한 최종 보스가 말이다."},
            {Speaker::Eleanor, "지킨다는 말에는 책임이 따른다.", "귀찮아지면 잠들어 버릴 생각인가?"},
            {Speaker::Leon, "중요한 일에는 일어나겠다.", "낮잠 시간만 조금 피해 준다면..."},
            {Speaker::Eleanor, "그 정도 각오로 이곳을 맡길 수는 없다.", "월광의 흐름이 네 답을 시험할 것이다."},
            {Speaker::Leon, "시험이라니. 전생해서도 시험인가!", "정복 계획에 없던 항목인데."},
            {Speaker::Eleanor, "힘만으로는 결계의 길을 읽지 못한다.", "움직이는 빛과 남겨 둔 틈을 보아라."},
            {Speaker::Leon, "틈을 남겼다는 건 통과하라는 뜻 아닌가?", "그렇다면 정정당당하게 지나가겠다!"},
            {Speaker::Eleanor, "지나갈 길은 있다. 빼앗을 권리는 없다.", "그 차이를 기억해 두어라."},
            {Speaker::Leon, "왕좌에 앉으면 천천히 생각해 보지.", "지금은 망토를 펴는 게 먼저다!"},
            {Speaker::Eleanor, "좋다. 루미나리아의 마지막 수호자로서,", "네가 짊어지려는 무게를 보여 주겠다."},
            {Speaker::Leon, "레온 애쉬포드, 마지막 결계에 도전한다!", "오늘 안에는 꼭 낮잠을 자고 말겠다!"}
        }
    };
    constexpr DialogueLine ClearDialogue[3][6] = {
        {
            {Speaker::Leon, "보았나! 이 숲은 이제 내 영지다!", "가장 넓은 나무 그늘로 안내해라!"},
            {Speaker::Lillian, "꽃부터 다치지 않았는지 볼 거예요.", "그 망토로 꺾인 가지나 받쳐 줘요."},
            {Speaker::Leon, "정복자에게 정원 일을 시키는 건가?", "아직 승리 선언도 끝나지 않았는데!"},
            {Speaker::Lillian, "주인이라면서요. 돌보는 것도 해야죠.", "호수 쪽에는 비비안이 기다리고 있어요."},
            {Speaker::Leon, "호수라면 더 좋은 낮잠 자리가 있겠군.", "숲 관리는 잠시 맡기겠다!"},
            {Speaker::Lillian, "정말 듣고 싶은 말만 듣네요.", "나중에 꽃밭 수리하러 꼭 돌아와요!"}
        }, {
            {Speaker::Leon, "이제 숲과 호수까지 내 영지다!", "물가에 의자부터 놓아야겠군."},
            {Speaker::Vivian, "좋아. 의자는 네가 옮겨.", "안개 걷는 일과 물길 청소도 있고."},
            {Speaker::Leon, "잠깐. 영지가 늘면 쉬는 곳도 늘어야지,", "왜 할 일부터 늘어나는 거지?"},
            {Speaker::Vivian, "주인 노릇이란 게 대개 그래.", "신전에 가면 더 자세히 배울 거야."},
            {Speaker::Leon, "마지막 결계만 넘으면 왕좌가 기다린다!", "그때야말로 아무 일도 하지 않겠다!"},
            {Speaker::Vivian, "엘레노어가 그 말을 좋아하겠네.", "가 봐. 젖은 망토는 네가 말리고."}
        }, {
            {Speaker::Eleanor, "결계가 네 힘을 인정했구나.", "하지만 이곳의 삶까지 네 것이 된 건 아니다."},
            {Speaker::Leon, "나는 약속을 지킨다. 주민들은 건드리지 않겠다.", "그저 편히 쉴 왕좌가 필요했을 뿐이다."},
            {Speaker::Eleanor, "그렇다면 네 힘으로 지켜야 할 것도 알겠지.", "숲과 호수에서 온 이들을 만나 보아라."},
            {Speaker::Lillian, "새 주인님께 드릴 일이 잔뜩 있어요!", "꽃밭 수리부터 잊지 않으셨죠?"},
            {Speaker::Vivian, "호수 청소 명단에도 이름 올려 뒀어.", "왕좌는 우리가 준비했으니 걱정 마."},
            {Speaker::Leon, "왕좌! 드디어 정복의 결실이로군!", "설마 거기까지 일이 따라오진 않겠지?"}
        }
    };
    constexpr DialogueLine EndingDialogue[8] = {
        {Speaker::Leon, "드디어 루미나리아의 지배자가 되었다!", "이 왕좌에서 영원한 낮잠을... 어?"},
        {Speaker::Lillian, "앉으면 꽃이 피는 의자예요!", "요정들이 축하 선물로 꾸몄어요."},
        {Speaker::Leon, "꽃가루 때문에 재채기가 멈추질 않는데!", "위엄 있는 즉위식은 어디로 간 거지?"},
        {Speaker::Vivian, "의자 밑에는 호수 안개도 조금 넣었어.", "덕분에 신전 바닥이 촉촉하겠지?"},
        {Speaker::Eleanor, "바닥을 닦은 뒤에는 주민들의 이야기를 들어라.", "새 지배자를 기다리는 이들이 많다."},
        {Speaker::Lillian, "꽃밭 수리요!", "그리고 숲길에 망토 끌고 다니지 마세요!"},
        {Speaker::Vivian, "호수 물길 청소도 내일 아침이야.", "늦잠 자면 깨우러 올 테니까."},
        {Speaker::Leon, "세계를 정복했는데 왜 할 일이 더 많아진 거지?", "내 낮잠 계획부터 다시 세워야겠군..."}
    };

    bool Touching(float x1, float y1, float r1, float x2, float y2, float r2)
    {
        const float dx = x1 - x2;
        const float dy = y1 - y2;
        const float radius = r1 + r2;
        return dx * dx + dy * dy <= radius * radius;
    }
}

void ScenePlay::Reset()
{
    m_player = GamePlayer{};
    m_boss = GameBossMob{GetStageDefinition(m_stage).boss};
    m_bullets.Clear();
    m_mobs.clear();
    m_effects.clear();
    m_pickups.clear();
    m_scorePopups.clear();
    m_dropRandom.seed(0x52424F53U);
    m_stagePhase = StagePhase::Intro;
    m_elapsedSeconds = m_waveSeconds = 0.0F;
    m_hitEffectSeconds = m_bombEffectSeconds = 0.0F;
    m_spawnTimer = 0.75F;
    m_spawnCount = m_score = m_selected = 0;
    m_events = 0;
    m_dialogueIndex = 0;
    m_fastDialogueSeconds = m_clearSeconds = 0.0F;
    m_clearCommitted = m_saveFailed = false;
    m_dialogueReady = false;
    m_paused = m_cleared = false;
}

int ScenePlay::Init()
{
    m_stage = g_pApp->SelectedStage();
    Reset();
    g_pApp->Resources().PlayBgm(GetStageDefinition(m_stage).music);
    return 0;
}

int ScenePlay::Destroy()
{
    m_bullets.Clear();
    m_mobs.clear();
    m_effects.clear();
    m_pickups.clear();
    m_scorePopups.clear();
    return 0;
}

bool ScenePlay::ApplyFullCheat()
{
    if (m_cleared || m_stagePhase == StagePhase::Finished || m_player.Dead())
    {
        return false;
    }
    m_player.ApplyFullCheat();
    return true;
}

bool ScenePlay::SkipToBossForCheat()
{
    if (m_stagePhase != StagePhase::Intro && m_stagePhase != StagePhase::Waves)
    {
        return false;
    }
    StartBossIntro();
    return true;
}

bool ScenePlay::DefeatBossForCheat()
{
    if ((m_stagePhase != StagePhase::BossIntro && m_stagePhase != StagePhase::Boss) || m_boss.Dead())
    {
        return false;
    }
    m_boss.Damage(m_boss.Health());
    BeginBossDefeat();
    return true;
}

void ScenePlay::StartBossIntro()
{
    m_mobs.clear();
    m_bullets.ClearEnemy();
    m_stagePhase = StagePhase::BossIntro;
    m_dialogueIndex = 0;
    m_dialogueReady = false;
    m_fastDialogueSeconds = 0.0F;
}

void ScenePlay::BeginBossDefeat()
{
    m_score += 5000;
    m_effects.push_back({m_boss.X(), m_boss.Y()});
    m_bullets.Clear();
    m_mobs.clear();
    m_boss.BeginDefeat();
    m_cleared = true;
    m_stagePhase = StagePhase::BossDefeat;
    m_clearSeconds = 0.0F;
    m_hitEffectSeconds = m_bombEffectSeconds = 0.0F;
}

void ScenePlay::CommitStageClear()
{
    if (!m_cleared || m_clearCommitted)
    {
        return;
    }
    m_clearCommitted = true;
    m_saveFailed = !g_pApp->CompleteStage(m_stage);
    auto& resources = g_pApp->Resources();
    resources.StopBgm();
    resources.PlaySound(SoundId::Clear);
}

void ScenePlay::Finish(bool cleared)
{
    m_cleared = cleared;
    m_stagePhase = StagePhase::Finished;
}

int ScenePlay::DialogueCount() const
{
    if (m_stagePhase == StagePhase::Intro)
        return static_cast<int>(std::size(IntroDialogue[0]));
    if (m_stagePhase == StagePhase::BossIntro)
        return static_cast<int>(std::size(BossDialogue[0]));
    if (m_stagePhase == StagePhase::ClearDialogue)
        return static_cast<int>(std::size(ClearDialogue[0]));
    if (m_stagePhase == StagePhase::Ending)
        return static_cast<int>(std::size(EndingDialogue));
    return 0;
}

bool ScenePlay::UpdateDialogue(float seconds, bool advanceHeld, bool advancePressed, bool fastHeld)
{
    if (m_paused || DialogueCount() == 0)
        return false;
    if (!advanceHeld)
        m_dialogueReady = true;
    m_fastDialogueSeconds = fastHeld ? m_fastDialogueSeconds + seconds : 0.0F;
    // Enter must be released between lines, including after entering or resuming dialogue.
    if (!(m_dialogueReady && advancePressed) && m_fastDialogueSeconds < 0.12F)
        return false;
    m_dialogueReady = false;
    m_fastDialogueSeconds = 0.0F;
    if (++m_dialogueIndex >= DialogueCount())
    {
        if (m_stagePhase == StagePhase::Intro)
            m_stagePhase = StagePhase::Waves;
        else if (m_stagePhase == StagePhase::BossIntro)
            m_stagePhase = StagePhase::Boss;
        else if (m_stagePhase == StagePhase::ClearDialogue && m_stage == 3)
            m_stagePhase = StagePhase::Ending;
        else
            Finish(true);
        m_dialogueIndex = 0;
    }
    return true;
}

void ScenePlay::UpdatePresentation(float seconds)
{
    if (m_paused)
        return;
    if (m_stagePhase == StagePhase::BossIntro)
        m_boss.UpdatePresentation(seconds);
    else if (m_stagePhase == StagePhase::BossDefeat)
    {
        m_boss.UpdatePresentation(seconds);
        m_clearSeconds += seconds;
        for (auto& effect : m_effects)
            effect.age += seconds;
        std::erase_if(m_effects, [](const Effect& effect) { return effect.age >= 0.36F; });
        if (m_clearSeconds >= 2.0F)
        {
            m_stagePhase = StagePhase::ClearDialogue;
            m_dialogueIndex = 0;
            m_dialogueReady = false;
            m_fastDialogueSeconds = 0.0F;
        }
    }
}

void ScenePlay::Collide()
{
    if (m_stagePhase != StagePhase::Waves && m_stagePhase != StagePhase::Boss)
        return;
    for (auto& bullet : m_bullets.Bullets())
    {
        if (!bullet.active || bullet.team != BulletTeam::Player)
            continue;
        for (auto& mob : m_mobs)
        {
            if (mob.Dead() || !Touching(bullet.x, bullet.y, bullet.radius,
                                        mob.X(), mob.Y(), GameMob::Radius))
                continue;
            bullet.active = false;
            if (mob.DamageFromShot(bullet) > 0 && mob.Dead())
            {
                DropLoot(mob.X(), mob.Y(), std::uniform_int_distribution<int>{0, 99}(m_dropRandom));
                m_effects.push_back({mob.X(), mob.Y()});
                m_events |= EnemyDown;
            }
            break;
        }
        if (bullet.active && m_stagePhase == StagePhase::Boss && !m_boss.Dead()
            && Touching(bullet.x, bullet.y, bullet.radius,
                        m_boss.X(), m_boss.Y(), GameBossMob::Radius))
        {
            bullet.active = false;
            m_boss.Damage(bullet.damage);
        }
    }
    for (auto& bullet : m_bullets.Bullets())
    {
        if (bullet.active && bullet.team == BulletTeam::Enemy
            && Touching(bullet.x, bullet.y, bullet.radius,
                        m_player.X(), m_player.Y(), GamePlayer::Radius))
        {
            bullet.active = false;
            if (m_player.Damage(bullet.damage) > 0)
            {
                m_hitEffectSeconds = 0.24F;
                m_events |= Hit;
            }
        }
    }
    for (const auto& mob : m_mobs)
        if (!mob.Dead() && Touching(mob.X(), mob.Y(), GameMob::Radius,
                                   m_player.X(), m_player.Y(), GamePlayer::Radius)
            && m_player.Damage(1) > 0)
        {
            m_hitEffectSeconds = 0.24F;
            m_events |= Hit;
        }
    if (m_stagePhase == StagePhase::Boss && !m_boss.Dead()
        && Touching(m_boss.X(), m_boss.Y(), GameBossMob::Radius,
                    m_player.X(), m_player.Y(), GamePlayer::Radius)
        && m_player.Damage(1) > 0)
    {
        m_hitEffectSeconds = 0.24F;
        m_events |= Hit;
    }
    // 동시 마지막 피격과 반피 전환보다 보스 처치를 먼저 확정한다.
    if (m_stagePhase == StagePhase::Boss && m_boss.Dead())
    {
        BeginBossDefeat();
    }
    else if (m_player.Dead())
        Finish(false);
    else if (m_stagePhase == StagePhase::Boss)
        m_boss.AdvancePhase(m_bullets);
    m_bullets.RemoveInactive();
    std::erase_if(m_mobs, [](const GameMob& mob) { return mob.Dead() || mob.Outside(); });
}

void ScenePlay::DropLoot(float x, float y, int roll)
{
    x = std::clamp(x, 32.0F, 448.0F);
    y = std::clamp(y, 24.0F, 564.0F);
    m_pickups.push_back({x - 14.0F, y, PickupType::Score});
    m_pickups.push_back({x + 14.0F, y, PickupType::Power});
    if (m_player.Dead())
    {
        return;
    }

    const auto chance = [](int current, int maximum, int minimum)
    {
        constexpr int maxChance = 33;
        const int range = maximum - minimum;
        return (maxChance * (maximum - current) + range / 2) / range;
    };
    const int healthChance = chance(m_player.Health(), GamePlayer::MaxHealth, 1);
    const int bombChance = chance(m_player.Bombs(), GamePlayer::MaxBombs, 0);
    if (roll < healthChance)
    {
        m_pickups.push_back({x, y + 16.0F, PickupType::Health});
    }
    else if (roll < healthChance + bombChance)
    {
        m_pickups.push_back({x, y + 16.0F, PickupType::Bomb});
    }
}

void ScenePlay::UpdatePickups(float seconds)
{
    if (m_player.Dead())
        return;
    for (auto it = m_pickups.begin(); it != m_pickups.end();)
    {
        auto& item = *it;
        const float previousAge = item.age;
        item.age += seconds;
        const float dx = m_player.X() - item.x;
        const float dy = m_player.Y() - item.y;
        const float distance = std::hypot(dx, dy);
        const bool challenging = item.type == PickupType::Score || item.type == PickupType::Power;
        if (distance <= (challenging ? 36.0F : 80.0F))
            item.attracted = true;
        else if (challenging)
            item.attracted = false;
        if (item.attracted && distance > 0.001F)
        {
            const float travel = std::min(distance, (challenging ? 220.0F : 280.0F) * seconds);
            item.x += dx * travel / distance;
            item.y += dy * travel / distance;
        }
        else if (!item.attracted)
        {
            const float rising = std::min(seconds, std::max(0.0F, 0.25F - previousAge));
            item.y += -40.0F * rising + (challenging ? 90.0F : 28.0F) * (seconds - rising);
        }
        if (item.age < 12.0F && Touching(item.x, item.y, 18.0F,
                                        m_player.X(), m_player.Y(), GamePlayer::Radius))
        {
            switch (item.type)
            {
            case PickupType::Score:
                m_score += 100;
                m_scorePopups.push_back({item.x, item.y});
                break;
            case PickupType::Power: m_player.AddPower(); break;
            case PickupType::Health: m_player.Heal(); break;
            case PickupType::Bomb: m_player.AddBomb(); break;
            }
            m_events |= ItemCollected;
            it = m_pickups.erase(it);
        }
        else if (item.age >= 12.0F || item.y > 628.0F)
            it = m_pickups.erase(it);
        else
            ++it;
    }
}

void ScenePlay::Step(float seconds, float directionX, float directionY, bool slow, bool shooting)
{
    m_elapsedSeconds += seconds;
    m_hitEffectSeconds = std::max(0.0F, m_hitEffectSeconds - seconds);
    m_bombEffectSeconds = std::max(0.0F, m_bombEffectSeconds - seconds);
    for (auto& effect : m_effects)
        effect.age += seconds;
    std::erase_if(m_effects, [](const Effect& effect) { return effect.age >= 0.36F; });
    for (auto& popup : m_scorePopups)
        popup.age += seconds;
    std::erase_if(m_scorePopups, [](const ScorePopup& popup) { return popup.age >= 0.65F; });
    m_player.Update(seconds, directionX, directionY, slow, shooting);
    if (m_bullets.Update(seconds, shooting, m_player.X(), m_player.Y(), m_player.Power()))
        m_events |= Shot;
    if (m_stagePhase == StagePhase::Waves)
    {
        m_waveSeconds += seconds;
        m_spawnTimer -= seconds;
        const auto& stage = GetStageDefinition(m_stage);
        while (m_spawnTimer <= 0.0F)
        {
            const auto& spawn = stage.spawns[m_spawnCount];
            m_mobs.emplace_back(spawn.x, spawn.type);
            m_spawnCount = (m_spawnCount + 1) % static_cast<int>(stage.spawns.size());
            m_spawnTimer += stage.spawnInterval;
        }
        for (auto& mob : m_mobs)
            mob.Update(seconds, m_bullets, m_player.X(), m_player.Y());
    }
    else if (m_stagePhase == StagePhase::Boss)
        m_boss.Update(seconds, m_bullets, m_player.X(), m_player.Y());
    Collide();
    if (m_stagePhase == StagePhase::Waves || m_stagePhase == StagePhase::Boss)
        UpdatePickups(seconds);
    if (m_stagePhase == StagePhase::Waves && m_waveSeconds >= WaveDurationSeconds)
    {
        StartBossIntro();
    }
}

bool ScenePlay::Tick(float seconds, float directionX, float directionY, bool slow,
                     bool shooting, bool bombPressed)
{
    m_events = 0;
    if (m_paused || (m_stagePhase != StagePhase::Waves && m_stagePhase != StagePhase::Boss))
        return false;
    if (bombPressed && m_player.UseBomb())
    {
        m_bullets.ClearEnemy();
        m_bombEffectSeconds = 0.36F;
        m_events |= Bomb;
    }
    // 빠른 플레이어 탄이 낮은 프레임 속도에서 작은 적을 건너뛰지 않게 한다.
    while (seconds > 0.000001F
           && (m_stagePhase == StagePhase::Waves || m_stagePhase == StagePhase::Boss))
    {
        const float step = std::min(seconds, 1.0F / 120.0F);
        Step(step, directionX, directionY, slow, shooting);
        seconds -= step;
    }
    return (m_events & Shot) != 0;
}

int ScenePlay::Update()
{
    // The console may have resolved the fight while scene updates were suspended.
    CommitStageClear();
    const auto* input = GetGameInput();
    if (input->Pressed(VK_ESCAPE))
    {
        m_paused = !m_paused;
        m_selected = 0;
        m_dialogueReady = false;
        m_fastDialogueSeconds = 0.0F;
        return 0;
    }
    if (m_paused)
    {
        if (input->IsNewClassic() && input->Pressed('R'))
        {
            Init();
            return 0;
        }
        if (input->IsNewClassic() && input->Pressed('Q'))
        {
            g_pApp->ChangeScene(SCENE_BEGIN);
            return 0;
        }
        if (input->CancelPressed())
        {
            m_paused = false;
            return 0;
        }
        MoveSelection(m_selected, 4);
        if (input->ConfirmPressed())
        {
            g_pApp->Resources().PlaySound(SoundId::MenuConfirm);
            if (m_selected == 0)
                m_paused = false;
            else if (m_selected == 1)
                Init();
            else
                g_pApp->ChangeScene(m_selected == 2 ? SCENE_LOBBY : SCENE_BEGIN);
        }
        return 0;
    }
    if (m_stagePhase == StagePhase::BossIntro)
        UpdatePresentation(g_pApp->DeltaSeconds());
    if (DialogueCount() > 0)
    {
        if (UpdateDialogue(g_pApp->DeltaSeconds(), input->Held(VK_RETURN),
                           input->Pressed(VK_RETURN), input->SkipDialogueHeld()))
        {
            g_pApp->Resources().PlaySound(SoundId::MenuMove);
            if (m_stagePhase == StagePhase::Boss)
                g_pApp->Resources().PlayBgm(GetStageDefinition(m_stage).bossMusic);
        }
        if (m_stagePhase == StagePhase::Finished)
        {
            g_pApp->SetResult({m_cleared, m_score, m_elapsedSeconds, m_stage, m_saveFailed});
            g_pApp->ChangeScene(SCENE_PLAYRESULT);
        }
        return 0;
    }
    if (m_stagePhase == StagePhase::BossDefeat)
    {
        UpdatePresentation(g_pApp->DeltaSeconds());
        if (m_stage == 3 && m_stagePhase == StagePhase::ClearDialogue)
            g_pApp->Resources().PlayBgm(SoundId::Ending);
        return 0;
    }
    const float x = input->MovementX();
    const float y = input->MovementY();
    Tick(g_pApp->DeltaSeconds(), x, y, input->SlowHeld(), input->ShotHeld(), input->BombPressed());
    auto& resources = g_pApp->Resources();
    if (m_events & Shot) resources.PlaySound(SoundId::Shot);
    if (m_events & Hit) resources.PlaySound(SoundId::Hit);
    if (m_events & EnemyDown) resources.PlaySound(SoundId::EnemyDown);
    if (m_events & Bomb) resources.PlaySound(SoundId::Bomb);
    if (m_events & ItemCollected) resources.PlaySound(SoundId::MenuMove);
    CommitStageClear();
    if (m_stagePhase == StagePhase::Finished)
    {
        g_pApp->SetResult({m_cleared, m_score, m_elapsedSeconds, m_stage, m_saveFailed});
        g_pApp->ChangeScene(SCENE_PLAYRESULT);
    }
    return 0;
}

int ScenePlay::Render()
{
    const bool newClassic = GetGameInput()->IsNewClassic();
    auto& resources = g_pApp->Resources();
    const auto& stage = GetStageDefinition(m_stage);
    char number[96]{};
    if (m_stagePhase == StagePhase::Ending
        || (m_stage == 3 && m_cleared && m_stagePhase == StagePhase::Finished))
        resources.Draw(ImageId::Ending, 0, 0);
    else
    {
        resources.DrawScrollingBackground(stage.background, m_elapsedSeconds);
        for (const auto& mob : m_mobs)
            mob.Render(resources);
        if (m_stagePhase == StagePhase::Boss || m_stagePhase == StagePhase::BossIntro
            || m_stagePhase == StagePhase::BossDefeat || m_stagePhase == StagePhase::ClearDialogue)
            m_boss.Render(resources);
        m_bullets.Render(resources);
        for (const auto& item : m_pickups)
        {
            if (item.age > 10.0F && static_cast<int>(item.age * 8.0F) % 2 == 0)
                continue;
            if (item.type == PickupType::Score)
            {
                resources.Rect(item.x - 4, item.y - 11, 8, 22, 0xFF102C24);
                resources.Rect(item.x - 8, item.y - 8, 16, 16, 0xFF102C24);
                resources.Rect(item.x - 11, item.y - 4, 22, 8, 0xFF102C24);
                resources.Rect(item.x - 3, item.y - 9, 6, 18, 0xFF86E7AB);
                resources.Rect(item.x - 6, item.y - 6, 12, 12, 0xFF86E7AB);
                resources.Rect(item.x - 9, item.y - 3, 18, 6, 0xFF86E7AB);
                resources.Rect(item.x - 2, item.y - 4, 4, 6, 0xFFE5FFF0);
            }
            else if (item.type == PickupType::Power)
            {
                resources.Rect(item.x - 11, item.y - 11, 22, 22, UIColor::Accent);
                resources.Rect(item.x - 9, item.y - 9, 18, 18, 0xFF302B47);
                Text(static_cast<int>(item.x) - 5, static_cast<int>(item.y) - 9, "P", UIColor::Text, FontStyle::Caption);
            }
            else
            {
                resources.Rect(item.x - 14, item.y - 14, 28, 28, 0xE01A2030);
                resources.Draw(item.type == PickupType::Health ? ImageId::Life : ImageId::Bomb,
                               item.x - 12, item.y - 12);
            }
        }
        m_player.Render(resources);
        for (const auto& popup : m_scorePopups)
        {
            const int x = static_cast<int>(std::clamp(popup.x - 20, 8.0F, 424.0F));
            const int y = static_cast<int>(std::clamp(popup.y - 26.0F - popup.age * 32.0F, 8.0F, 556.0F));
            resources.Rect(x - 4.0F, y - 3.0F, 52, 24, 0xC0102C24);
            Text(x, y, "+100", 0xFF86E7AB, FontStyle::Caption);
        }
        for (const auto& effect : m_effects)
            resources.DrawFrame(ImageId::Explosion, std::min(5, static_cast<int>(effect.age / 0.06F)),
                                0, 64, 64, effect.x - 32.0F, effect.y - 32.0F);
        if (m_hitEffectSeconds > 0.0F)
            resources.DrawFrame(ImageId::PlayerHit, std::min(3, static_cast<int>((0.24F - m_hitEffectSeconds) / 0.06F)),
                                0, 64, 64, m_player.X() - 32.0F, m_player.Y() - 32.0F);
        if (m_bombEffectSeconds > 0.0F)
        {
            resources.Rect(0, 0, 480, 600, 0x30A99CFF);
            resources.DrawFrame(ImageId::BombEffect, std::min(5, static_cast<int>((0.36F - m_bombEffectSeconds) / 0.06F)),
                                0, 128, 128, m_player.X() - 64.0F, m_player.Y() - 64.0F);
        }
        // Draw the sidebar after the effects so sprites stay inside the playfield.
        resources.DrawFrame(ImageId::Title, 1, 0, 480, 600, 480, 0);
        resources.Rect(480, 0, 480, 600, 0xF00E111A);
        resources.Draw(ImageId::LeonArt, 688, 244, 0.35F, 0x38FFFFFF);
        resources.Rect(480, 0, 1, 600, UIColor::Border);
        std::snprintf(number, sizeof(number), "스테이지 %02d", m_stage);
        Text(520, 30, number, UIColor::Accent, FontStyle::Caption);
        Text(520, 58, stage.name, UIColor::Text, FontStyle::Heading);
        resources.Rect(520, 110, 392, 1, UIColor::Border);

        const int life = m_player.Health();
        const int bombs = m_player.Bombs();
        Text(520, 130, "생명");
        Text(520, 177, "폭탄");
        for (int i = 0; i < GamePlayer::MaxHealth; ++i)
        {
            resources.Draw(ImageId::Life, 624.0F + i * 32.0F, 129, 1.0F,
                           i < life ? 0xFFFFFFFF : 0x35FFFFFF);
        }
        for (int i = 0; i < GamePlayer::MaxBombs; ++i)
        {
            resources.Draw(ImageId::Bomb, 624.0F + i * 32.0F, 176, 1.0F,
                           i < bombs ? 0xFFFFFFFF : 0x35FFFFFF);
        }
        std::snprintf(number, sizeof(number), "%d / %d", life, GamePlayer::MaxHealth);
        Text(816, 131, number, UIColor::Text, FontStyle::Caption);
        std::snprintf(number, sizeof(number), "%d / %d", bombs, GamePlayer::MaxBombs);
        Text(816, 178, number, UIColor::Text, FontStyle::Caption);

        resources.Rect(520, 226, 392, 125, UIColor::Background);
        resources.Rect(520, 226, 392, 1, UIColor::Border);
        resources.Rect(520, 350, 392, 1, UIColor::Border);
        if (m_stagePhase == StagePhase::Waves)
        {
            Text(536, 246, "일반 적 구간", UIColor::Text, FontStyle::Heading);
            Text(536, 286, "구간 진행도", UIColor::Muted, FontStyle::Caption);
            const float progress = std::clamp(m_waveSeconds / WaveDurationSeconds, 0.0F, 1.0F);
            resources.Rect(536, 321, 360, 8, UIColor::Border);
            resources.Rect(536, 321, 360 * progress, 8, UIColor::Accent);
        }
        else if (m_stagePhase == StagePhase::Boss)
        {
            Text(536, 246, stage.bossName, UIColor::Text, FontStyle::Heading);
            Text(536, 286, stage.patternNames[m_boss.PhaseTwo() ? 1 : 0], UIColor::Accent, FontStyle::Caption);
            Text(816, 286, "보스 체력", UIColor::Muted, FontStyle::Caption);
            const float health = static_cast<float>(m_boss.Health()) / GameBossMob::MaxHealth;
            resources.Rect(536, 321, 360, 8, UIColor::Border);
            resources.Rect(536, 321, 360 * std::clamp(health, 0.0F, 1.0F), 8, UIColor::Accent);
        }
        else if (m_stagePhase == StagePhase::BossIntro)
        {
            Text(536, 246, "보스 등장", UIColor::Text, FontStyle::Heading);
            Text(536, 286, stage.bossName, UIColor::Muted, FontStyle::Caption);
        }
        else
        {
            const char* status = "도입 대사";
            if (m_cleared)
                status = "스테이지 클리어";
            else if (m_stagePhase == StagePhase::Finished)
                status = "전투 종료";
            Text(536, 246, status, UIColor::Text, FontStyle::Heading);
        }

        Text(520, 373, "점수", UIColor::Muted, FontStyle::Caption);
        std::snprintf(number, sizeof(number), "%07d", m_score);
        Text(520, 398, number, UIColor::Text, FontStyle::Title);
        Text(520, 460, "전투 시간", UIColor::Muted, FontStyle::Caption);
        const int elapsed = static_cast<int>(m_elapsedSeconds);
        std::snprintf(number, sizeof(number), "%02d:%02d", elapsed / 60, elapsed % 60);
        Text(520, 488, number);

        resources.Rect(728, 451, 184, 88, 0xE00E111A);
        Text(736, 460, "파워", UIColor::Muted, FontStyle::Caption);
        std::snprintf(number, sizeof(number), "%d / %d", m_player.Power(), GamePlayer::MaxPower);
        Text(736, 488, number);
        if (m_player.Power() == GamePlayer::MaxPower)
            Text(812, 490, "최대", UIColor::Accent, FontStyle::Caption);
        else
        {
            std::snprintf(number, sizeof(number), "P %d/%d",
                          m_player.PowerPoints() % GamePlayer::PowerPerLevel, GamePlayer::PowerPerLevel);
            Text(812, 490, number, UIColor::Muted, FontStyle::Caption);
        }
        for (int i = 0; i < GamePlayer::MaxPower; ++i)
        {
            const float fill = std::clamp((m_player.PowerPoints() - i * GamePlayer::PowerPerLevel)
                                          / static_cast<float>(GamePlayer::PowerPerLevel), 0.0F, 1.0F);
            resources.Rect(736.0F + i * 44.0F, 522, 36, 4, UIColor::Border);
            resources.Rect(736.0F + i * 44.0F, 522, 36 * fill, 4, UIColor::Accent);
        }
        Text(520, 560, "Esc  일시정지", UIColor::Muted, FontStyle::Caption);
    }
    const int dialogueCount = DialogueCount();
    if (dialogueCount > 0)
    {
        const auto& line = m_stagePhase == StagePhase::Intro ? IntroDialogue[m_stage - 1][m_dialogueIndex]
            : m_stagePhase == StagePhase::BossIntro ? BossDialogue[m_stage - 1][m_dialogueIndex]
            : m_stagePhase == StagePhase::ClearDialogue ? ClearDialogue[m_stage - 1][m_dialogueIndex]
            : EndingDialogue[m_dialogueIndex];
        const auto& speaker = Speakers[static_cast<int>(line.speaker)];
        resources.Rect(0, 0, 960, 600, 0x40000000);
        resources.Rect(0, 402, 960, 198, 0xF0080D17);
        resources.Draw(speaker.portrait, 32, 346, 0.5F);
        Text(224, 419, speaker.name, UIColor::Accent, FontStyle::Heading);
        resources.Rect(224, 458, 672, 1, UIColor::Border);
        Text(224, 478, line.line1, UIColor::Text, FontStyle::Body);
        Text(224, 510, line.line2, UIColor::Text, FontStyle::Body);
        const bool lastEndingLine = m_stagePhase == StagePhase::Ending && m_dialogueIndex + 1 == dialogueCount;
        Text(224, 550, lastEndingLine ? "Enter  결과 보기" : "Enter  다음 대사",
             UIColor::Text, FontStyle::Caption);
        if (newClassic)
            Text(460, 550, "Ctrl / ; 누르기  빠르게 넘기기", UIColor::Muted, FontStyle::Caption);
        std::snprintf(number, sizeof(number), "%02d / %02d", m_dialogueIndex + 1, dialogueCount);
        Text(824, 550, number, UIColor::Muted, FontStyle::Caption);
    }
    if (m_paused)
    {
        resources.Rect(0, 0, 960, 600, 0xF0080D17);
        Text(96, 100, "일시정지", UIColor::Text, FontStyle::Title);
        resources.Rect(96, 166, 64, 2, UIColor::Accent);
        constexpr const char* labels[] = {"계속하기", "처음부터 다시", "스테이지 선택", "타이틀로"};
        for (int i = 0; i < 4; ++i)
            MenuItem(96, 210 + i * 68, labels[i], m_selected == i, 344);
        Text(536, 140, "전투 조작", UIColor::Text, FontStyle::Heading);
        resources.Rect(536, 188, 376, 1, UIColor::Border);
        const char* keys[] = {
            newClassic ? "방향키 / 숫자패드 / WASD" : "방향키 / 숫자패드",
            newClassic ? "Z / J" : "Z",
            newClassic ? "X / K" : "X",
            newClassic ? "Shift / Space / L" : "Shift"
        };
        constexpr const char* actions[] = {"이동", "사격", "폭탄", "저속 이동"};
        for (int i = 0; i < 4; ++i)
        {
            Text(536, 207 + i * 38, actions[i], UIColor::Text, FontStyle::Caption);
            Text(652, 207 + i * 38, keys[i], UIColor::Accent, FontStyle::Caption);
        }
        resources.Rect(536, 363, 376, 1, UIColor::Border);
        Text(536, 382, "Enter  다음 대사", UIColor::Muted, FontStyle::Caption);
        if (newClassic)
        {
            Text(536, 416, "Ctrl / ; 누르기  대사 빠르게 넘기기", UIColor::Muted, FontStyle::Caption);
            Text(536, 450, "R  재도전    Q  타이틀", UIColor::Muted, FontStyle::Caption);
        }
        Text(96, 536, newClassic ? "Z / J / Enter  결정    X / K / Esc  계속"
                                 : "Z  결정    X / Esc  계속", UIColor::Muted, FontStyle::Caption);
    }
    return 0;
}
