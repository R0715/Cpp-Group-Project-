#include "backend/trainer.h"
#include "backend/game_engine.h"
#include "backend/type_chart.h"
#include <QRandomGenerator>
#include <algorithm>

// ─────────────────────────────────────────────
// Trainer 通用方法
// ─────────────────────────────────────────────
Pokemon *Trainer::active()
{
    if (activeIndex >= 0 && activeIndex < team.size())
        return &team[activeIndex];
    return nullptr;
}

const Pokemon *Trainer::active() const
{
    if (activeIndex >= 0 && activeIndex < team.size())
        return &team[activeIndex];
    return nullptr;
}

bool Trainer::allFainted() const
{
    for (const auto &p : team)
        if (!p.isFainted()) return false;
    return true;
}

int Trainer::availableCount() const
{
    int count = 0;
    for (const auto &p : team)
        if (!p.isFainted()) count++;
    return count;
}

int Trainer::firstAvailable() const
{
    for (int i = 0; i < team.size(); ++i)
        if (!team[i].isFainted()) return i;
    return -1;
}

// ─────────────────────────────────────────────
// Player::decideAction
// ─────────────────────────────────────────────
QString Player::decideAction(const Pokemon &opponentActive)
{
    Q_UNUSED(opponentActive);
    // 玩家由 UI 驱动，不通过此函数决策
    return "ui_driven";
}

// ─────────────────────────────────────────────
// AITrainer::decideAction
// ─────────────────────────────────────────────
QString AITrainer::decideAction(const Pokemon &opponentActive)
{
    return chooseAction(opponentActive, *QRandomGenerator::global());
}

QString AITrainer::chooseAction(const Pokemon &opponentActive, QRandomGenerator &random)
{
    auto *rng = &random;
    Pokemon *act = active();
    if (!act) return "move_0";

    const TypeChart &tc = GameEngine::instance().typeChart();

    // 辅助函数：判断目标是否已有状态
    auto hasStatus = [&]() { return opponentActive.status != StatusCondition::None; };

    // 辅助函数：技能是否是无效的变化技
    auto isBadStatusMove = [&](const MoveData *md) -> bool {
        if (!md || md->category != MoveCategory::Status) return false;
        QString e = md->effect;
        // 已状态异常：不使用其他状态技
        if (hasStatus() && (e == "burn_target" || e == "paralyze_target"
                         || e == "sleep_target" || e == "toxic_target"))
            return true;
        // 已达能力上限：不使用提升技
        if ((e == "atk_up2" || e == "atkspe_up" || e == "atkdef_up") && act->stages.atk >= 6)
            return true;
        if ((e == "spa_up2" || e == "spasdef_up" || e == "quiver_dance") && act->stages.spa >= 6)
            return true;
        if (e == "spasdef_up" && act->stages.spd >= 6) return true;
        if (e == "atkspe_up" && act->stages.spe >= 6) return true;
        if (e == "atkdef_up" && act->stages.def >= 6) return true;
        // 属性免疫：不用无效状态技
        if (e == "burn_target" && (opponentActive.type1 == "Fire" || opponentActive.type2 == "Fire"))
            return true;
        if (e == "paralyze_target" && (opponentActive.type1 == "Electric" || opponentActive.type2 == "Electric"))
            return true;
        if (e == "toxic_target" && (opponentActive.type1 == "Poison" || opponentActive.type2 == "Poison"
                                 || opponentActive.type1 == "Steel" || opponentActive.type2 == "Steel"))
            return true;
        if (e == "sleep_target" && (opponentActive.type1 == "Grass" || opponentActive.type2 == "Grass"))
            return true;
        return false;
    };

    reason = "标准策略 · 比较威力与属性";
    QVector<int> legal;
    for (int i=0;i<4;++i) {
        const auto &slot=act->moves[i];
        if (!GameEngine::instance().findMove(slot.moveName)) continue;
        if ((act->charging && act->chargingMove==slot.moveName) ||
            (act->outrageTurns>0 && act->outrageMove==slot.moveName)) {
            reason="延续锁定招式";
            return QString("move_%1").arg(i);
        }
        if (slot.currentPP>0 && (!act->choiceLocked || act->choiceMove==slot.moveName))
            legal.append(i);
    }
    if (difficulty==0 && !legal.isEmpty()) {
        reason="入门策略 · 随机选择可用招式";
        return QString("move_%1").arg(legal[rng->bounded(int(legal.size()))]);
    }
    // HP < 30% 时考虑换宠
    if (difficulty==1 && act->hpPercent() < 0.3 && availableCount() > 1 && rng->bounded(1, 101) <= 25) {
        reason="标准策略 · 低血量尝试换人";
        for (int i = 0; i < team.size(); ++i)
            if (i != activeIndex && !team[i].isFainted())
                return QString("switch_%1").arg(i);
    }

    // 收集可用技能并评分
    struct ScoredMove { int slot; int score; };
    QVector<ScoredMove> candidates;

    for (int i : legal) {
        if (act->moves[i].currentPP <= 0 || act->moves[i].moveName.isEmpty())
            continue;

        const MoveData *md = GameEngine::instance().findMove(act->moves[i].moveName);
        if (!md) continue;

        // 过滤无效的变化技
        if (isBadStatusMove(md)) continue;

        int score = 0;
        // 伤害技能：按属性克制加分
        if (md->category != MoveCategory::Status && md->power > 0) {
            double mult = tc.getMultiplier(md->type, opponentActive.type1, opponentActive.type2);
            if (mult >= 4.0)      score = 100 + md->power;
            else if (mult >= 2.0) score = 70 + md->power;
            else if (mult >= 1.0) score = 40 + md->power;
            else if (mult >= 0.5) score = 10 + md->power;
            else                  score = 0;  // 免疫
            // STAB 加分
            if (md->type == act->type1 || md->type == act->type2)
                score += 15;
        } else if (md->category == MoveCategory::Status) {
            // 变化技能基础分
            if (md->effect == "heal_half" && act->hpPercent() < 0.5)
                score = 80;
            else
                score = 30;
        }

        if (difficulty==2 && md->category!=MoveCategory::Status) {
            bool physical=md->category==MoveCategory::Physical;
            int attack=physical?act->calcAtk():act->calcSpA();
            int defense=physical?opponentActive.calcDef():opponentActive.calcSpD();
            double factor=tc.getMultiplier(md->type,opponentActive.type1,opponentActive.type2);
            if (act->type1==md->type || act->type2==md->type) factor*=1.5;
            double estimate=(22.0*md->power*attack/defense/50+2)*factor*0.925;
            bool faster=md->priority>0 || (md->priority==0 && act->calcSpe()>=opponentActive.calcSpe());
            double hit=md->accuracy==0?1:md->accuracy/100.0;
            score=int(hit*(estimate+(estimate>=opponentActive.currentHP?(faster?160:90):0)));
        }
        candidates.append({i, score});
    }

    // 选最高分技能
    if (!candidates.isEmpty()) {
        std::sort(candidates.begin(), candidates.end(),
                  [](const ScoredMove &a, const ScoredMove &b) { return a.score > b.score; });

        if (difficulty==2) {
            int best=candidates.first().score;
            if (best<40 && act->hpPercent()<0.35) {
                auto risk=[&](const Pokemon &p) {
                    return tc.getMultiplier(opponentActive.type1,p.type1,p.type2);
                };
                int pick=activeIndex;
                for (int i=0;i<team.size();++i)
                    if (!team[i].isFainted() && risk(team[i])<risk(team[pick])) pick=i;
                if (pick!=activeIndex) {
                    reason="低血量且输出不足，换入更能抵抗对方主属性的队员";
                    return QString("switch_%1").arg(pick);
                }
            }
            reason=QString("挑战策略 · 最高评分 %1（估算伤害、命中、先手击倒或状态收益）").arg(best);
            return QString("move_%1").arg(candidates.first().slot);
        }
        // 如果最高分足够高，或者随机判定，使用最佳技能
        if (candidates[0].score >= 40 || rng->bounded(1, 101) <= 80)
            return QString("move_%1").arg(candidates[0].slot);
    }

    reason="候选不足，尝试换人或保留可用招式";
    if (availableCount()==1 && !legal.isEmpty()) return QString("move_%1").arg(legal.first());
    // 没可用技能：换宠或挣扎
    if (availableCount() > 1) {
        for (int i = 0; i < team.size(); ++i)
            if (i != activeIndex && !team[i].isFainted())
                return QString("switch_%1").arg(i);
    }
    return QString("move_0");
}
