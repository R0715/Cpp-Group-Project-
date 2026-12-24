#include <QJsonDocument>
#include "backend/battle.h"
#include "backend/type_chart.h"
#include "backend/game_engine.h"
#include <QRandomGenerator>
#include <algorithm>

Battle::Battle(QObject *parent)
    : QObject(parent)
{
}

void Battle::init(Player *player, AITrainer *ai, const TypeChart *typeChart)
{
    m_player = player;
    m_ai = ai;
    m_typeChart = typeChart;
    m_turnCount = 0;
    m_result = BattleResult::Ongoing;
    m_log.clear();
    m_weather = Weather::None;
    m_weatherTurns = 0;

    // 重置所有宝可梦的战斗状态
    for (auto &p : m_player->team) p.resetBattleState();
    for (auto &p : m_ai->team) p.resetBattleState();

    m_player->activeIndex = 0;
    m_ai->activeIndex = 0;

    // 双方首发精灵标记为已暴露
    m_player->revealedIndices.clear();
    m_ai->revealedIndices.clear();
    m_player->revealedIndices.insert(0);
    m_ai->revealedIndices.insert(0);

    // 首回合速度判定
    determineOrder();

    addLog(QString("=== 对战开始！ ==="));
    addLog(QString("%1 派出了 %2！").arg(m_player->name, m_player->active()->displayName));
    addLog(QString("%1 派出了 %2！").arg(m_ai->name, m_ai->active()->displayName));
}

void Battle::executeRound(int playerMoveSlot, int playerSwitchTo)
{
    if (m_result != BattleResult::Ongoing) return;

    m_turnCount++;
    addLog(QString("--- 第 %1 回合 ---").arg(m_turnCount));

    // AI 先决定行动（基于当前场上精灵）
    QString aiAction = m_ai->decideAction(*m_player->active());
    QString actionLabel=aiAction;
    if (aiAction.startsWith("move_")) {
        auto slot=m_ai->active()->moves[aiAction.mid(5).toInt()];
        auto md=GameEngine::instance().findMove(slot.moveName);
        actionLabel=md ? md->display : "挣扎";
    } else actionLabel="换入 "+m_ai->team[aiAction.mid(7).toInt()].shownName();
    events.append(QJsonObject{{"turn",m_turnCount},{"kind","plan"},{"text",m_ai->reason+" · "+actionLabel}});
    bool aiSwitches = aiAction.startsWith("switch_");
    int aiSwitchIdx  = aiSwitches ? aiAction.mid(7).toInt() : -1;
    int aiMoveSlot   = aiSwitches ? -1 : aiAction.mid(5).toInt();

    bool playerSwitches = (playerSwitchTo >= 0);
    bool playerAttacks  = !playerSwitches;

    // 计算双方招式优先度
    int playerPriority = 0, aiPriority = 0;
    if (playerAttacks && m_player->active()) {
        const MoveData *pmd = GameEngine::instance().findMove(
            m_player->active()->moves[playerMoveSlot].moveName);
        if (pmd) playerPriority = pmd->priority;
    }
    if (!aiSwitches && m_ai->active()) {
        const MoveData *amd = GameEngine::instance().findMove(
            m_ai->active()->moves[aiMoveSlot].moveName);
        if (amd) aiPriority = amd->priority;
    }

    determineOrder(playerPriority, aiPriority);

    // ── 第一步：换人优先于攻击（速度高者先换）──
    if (playerSwitches && aiSwitches) {
        // 双方都换人：按速度顺序
        if (m_playerFirst) {
            executeSwitch(*m_player, playerSwitchTo, true);
            if (m_result != BattleResult::Ongoing) return;
            executeSwitch(*m_ai, aiSwitchIdx, false);
        } else {
            executeSwitch(*m_ai, aiSwitchIdx, false);
            if (m_result != BattleResult::Ongoing) return;
            executeSwitch(*m_player, playerSwitchTo, true);
        }
    } else if (playerSwitches) {
        // 只有玩家换人：先换，AI再攻击新目标
        executeSwitch(*m_player, playerSwitchTo, true);
        if (m_result != BattleResult::Ongoing) return;
    } else if (aiSwitches) {
        // 只有AI换人：先换，玩家再攻击新目标
        executeSwitch(*m_ai, aiSwitchIdx, false);
        if (m_result != BattleResult::Ongoing) return;
    }

    if (m_result != BattleResult::Ongoing) return;

    // ── 第二步：攻击按速度顺序──
    // 保存当前场上精灵指针，用于判断是否被 KO 换宠
    Pokemon *playerBefore = m_player->active();
    Pokemon *aiBefore = m_ai->active();
    bool playerReplaced = false;
    bool aiReplaced = false;

    if (m_playerFirst) {
        // 玩家先攻
        if (playerAttacks) {
            executeMove(*m_player->active(), *m_ai->active(), playerMoveSlot, true);
            if (m_ai->active() != aiBefore) aiReplaced = true;

            // U-turn：先换人，AI再攻击新上场的精灵
            if (m_pendingSwitchAfterMove) {
                m_pendingSwitchAfterMove = false;
                if (m_player->availableCount() > 1) {
                    m_waitingForPlayerSwitch = true;
                    m_needOpponentAttackAfterSwitch = true;  // 换完后还需AI攻击
                    m_aiMoveSlotForResume = aiMoveSlot;
                    emit playerSwitchNeeded(true);
                    return;
                }
            }
        }
        if (m_result != BattleResult::Ongoing) return;
        if (m_waitingForPlayerSwitch) return;
        // AI 后攻
        if (!aiSwitches && !aiReplaced)
            executeMove(*m_ai->active(), *m_player->active(), aiMoveSlot, false);
    } else {
        // AI 先攻
        if (!aiSwitches) {
            executeMove(*m_ai->active(), *m_player->active(), aiMoveSlot, false);
            if (m_player->active() != playerBefore) playerReplaced = true;
        }
        if (m_result != BattleResult::Ongoing) return;
        if (m_waitingForPlayerSwitch) return;
        // 玩家后攻
        if (playerAttacks && !playerReplaced) {
            executeMove(*m_player->active(), *m_ai->active(), playerMoveSlot, true);

            // U-turn：回合末换人（AI已攻击过）
            if (m_pendingSwitchAfterMove) {
                m_pendingSwitchAfterMove = false;
                if (m_player->availableCount() > 1) {
                    m_waitingForPlayerSwitch = true;
                    m_needOpponentAttackAfterSwitch = false;
                    emit playerSwitchNeeded(true);
                    return;
                }
            }
        }
    }

    if (m_result != BattleResult::Ongoing) return;
    if (m_waitingForPlayerSwitch) return;  // 等待玩家选宠后再继续

    // ── 回合收尾 ──────────────────────────────
    endOfTurn();

    if (m_result != BattleResult::Ongoing) return;
    if (m_waitingForPlayerSwitch) return;

    checkFainted();

    // U-turn 换宠提示（回合结束后）
    if (m_pendingSwitchAfterMove && m_result == BattleResult::Ongoing) {
        m_pendingSwitchAfterMove = false;
        if (m_player->availableCount() > 1) {
            m_waitingForPlayerSwitch = true;
            emit playerSwitchNeeded(true);  // U-turn也强制换人
            return;
        }
    }

    // 回合结束后重置
    if (m_player->active()) {
        if (!m_player->active()->protectUsed) m_player->active()->protectStreak = 0;
        m_player->active()->protectUsed = false;
        m_player->active()->flinched = false;
    }
    if (m_ai->active()) {
        if (!m_ai->active()->protectUsed) m_ai->active()->protectStreak = 0;
        m_ai->active()->protectUsed = false;
        m_ai->active()->flinched = false;
    }

    emit roundExecuted();
}

void Battle::forfeit()
{
    if (m_result!=BattleResult::Ongoing) return;
    m_result = BattleResult::PlayerForfeit;
    addLog("玩家投降了！");
    addLog(QString("=== %1 获胜！ ===").arg(m_ai->name));
    emit battleEnded(m_result);
}

void Battle::determineOrder(int playerPriority, int aiPriority)
{
    // 优先度高的先动
    if (playerPriority > aiPriority) {
        m_playerFirst = true;
    } else if (aiPriority > playerPriority) {
        m_playerFirst = false;
    } else {
        // 同优先度比速度
        int playerSpeed = m_player->active() ? m_player->active()->calcSpe() : 0;
        int aiSpeed = m_ai->active() ? m_ai->active()->calcSpe() : 0;
        if (playerSpeed > aiSpeed)
            m_playerFirst = true;
        else if (aiSpeed > playerSpeed)
            m_playerFirst = false;
        else
            m_playerFirst = QRandomGenerator::global()->bounded(0, 2) == 0;
    }
}

void Battle::executeMove(Pokemon &user, Pokemon &target, int moveSlot, bool isPlayer)
{
    if (moveSlot < 0 || moveSlot > 3 || (user.moves[moveSlot].currentPP <= 0 && !user.charging && user.outrageTurns<=0)) {
        addLog(QString("%1 使用了挣扎！").arg(user.shownName()));
        int dmg = user.maxHP / 4;
        int hp=target.currentHP;
        target.takeDamage(dmg);
        recordMove(isPlayer,user,target,hp,m_log.size(),"挣扎");
        user.takeDamage(user.maxHP / 4);  // 挣扎反伤 1/4
        return;
    }

    MoveSlot *slot = &user.moves[moveSlot];

    // 检查是否畏缩
    if (user.flinched) {
        addLog(QString("%1 畏缩了，不能行动！").arg(user.shownName()));
        user.flinched = false;
        return;
    }

    // 查找招式数据
    const MoveData *moveData = GameEngine::instance().findMove(slot->moveName);
    if (!moveData) {
        addLog("内部错误：找不到招式数据");
        return;
    }

    // 检查是否麻痹不能动
    if (user.status == StatusCondition::Paralyze) {
        int roll = QRandomGenerator::global()->bounded(1, 101);
        if (roll <= 25) {
            addLog(QString("%1 因为麻痹而不能行动！").arg(user.shownName()));
            return;
        }
    }

    // 检查是否睡眠
    if (user.status == StatusCondition::Sleep) {
        if (user.sleepTurns > 0) {
            user.sleepTurns--;
            addLog(QString("%1 正在睡觉……").arg(user.shownName()));
            return;
        } else {
            user.status = StatusCondition::None;
            addLog(QString("%1 醒来了！").arg(user.shownName()));
        }
    }

    // 检查是否冰冻
    if (user.status == StatusCondition::Freeze) {
        int roll = QRandomGenerator::global()->bounded(1, 101);
        if (roll <= 20) {
            user.status = StatusCondition::None;
            addLog(QString("%1 从冰冻中解冻了！").arg(user.shownName()));
        } else {
            addLog(QString("%1 被冻住了，不能行动！").arg(user.shownName()));
            return;
        }
    }

    // 检查是否混乱
    if (user.confused) {
        user.confuseTurns--;
        if (user.confuseTurns <= 0) {
            user.confused = false;
            addLog(QString("%1 不再混乱了！").arg(user.shownName()));
        } else {
            int roll = QRandomGenerator::global()->bounded(1, 101);
            if (roll <= 33) {
                int selfDmg = user.maxHP / 8;
                user.takeDamage(selfDmg);
                addLog(QString("%1 混乱中攻击了自己！").arg(user.shownName()));
                return;
            }
        }
    }

    // ── 讲究道具锁招重定向（必须在蓄力/逆鳞之前）──
    if (user.choiceLocked && slot->moveName != user.choiceMove) {
        const Item &cItem = GameEngine::instance().getItem(user.heldItemIndex);
        if (cItem.locksMove()) {
            for (int i = 0; i < 4; ++i) {
                if (user.moves[i].moveName == user.choiceMove && user.moves[i].currentPP > 0) {
                    slot = &user.moves[i];
                    moveSlot = i;
                    moveData = GameEngine::instance().findMove(user.moves[i].moveName);
                    addLog(QString("%1 只能使用被锁定的 %2！")
                               .arg(user.shownName(), moveData ? moveData->display : "???"));
                    break;
                }
            }
        }
    }

    // ── 逆鳞锁定：强制使用锁定的招式 ──
    bool outrageLocked = false;
    if (user.outrageTurns > 0 && !user.outrageMove.isEmpty()) {
        const MoveData *lockedMD = GameEngine::instance().findMove(user.outrageMove);
        if (lockedMD) {
            moveData = lockedMD;
            for (int i = 0; i < 4; ++i) {
                if (user.moves[i].moveName == user.outrageMove) {
                    slot = &user.moves[i];
                    moveSlot = i;
                    break;
                }
            }
            outrageLocked = true;  // 后续回合不扣PP
        }
    }

    // ── 蓄力状态：本回合释放蓄力招式 ──
    if (user.charging) {
        user.charging = false;
        const MoveData *chargedMD = GameEngine::instance().findMove(user.chargingMove);
        if (chargedMD) {
            Move *chargedMove = Move::createFromData(*chargedMD);
            if (chargedMove) {
                addLog(QString("%1 释放了 %2！").arg(user.shownName(), chargedMD->display));
                int before=target.currentHP, offset=m_log.size();
                chargedMove->execute(user, target, *m_typeChart, m_log);
                recordMove(isPlayer,user,target,before,offset,chargedMD->display);
                delete chargedMove;
                // PP 在蓄力时已扣，此处不重复扣
            }
        }
        user.chargingMove.clear();
        return;
    }

    // ── 蓄力招式：本回合开始蓄力 ──
    if (moveData->effect == "charge") {
        user.charging = true;
        user.chargingMove = slot->moveName;
        slot->currentPP--;

        // 讲究道具锁招（蓄力时也触发）
        const Item &chargeItem = GameEngine::instance().getItem(user.heldItemIndex);
        if (chargeItem.locksMove() && !user.choiceLocked) {
            user.choiceLocked = true;
            user.choiceMove = slot->moveName;
            addLog(QString("%1 使用了 %2，正在蓄力……同时被 %3 锁定了招式！")
                       .arg(user.shownName(), moveData->display, chargeItem.displayName));
            return;
        }

        addLog(QString("%1 使用了 %2，正在蓄力……").arg(user.shownName(), moveData->display));
        return;
    }


    // PP 扣减（逆鳞锁定回合不重复扣）
    if (!outrageLocked)
        slot->currentPP--;

    // ── 目标使用了守住：完全免疫伤害和变化效果 ──
    if (target.protectUsed) {
        addLog(QString("%1 使用了 %2，但 %3 保护了自己！")
                   .arg(user.shownName(), moveData->display, target.shownName()));
        return;
    }

    // 记录招式前 HP（气势披带判定用）
    int offset=m_log.size();
    int targetHPBeforeMove = target.currentHP;

    // 创建招式并执行
    Move *move = Move::createFromData(*moveData);
    if (move) {
        move->execute(user, target, *m_typeChart, m_log);

        // 讲究道具：首次使用技能时锁定，之后只能使用该技能
        const Item &userItem = GameEngine::instance().getItem(user.heldItemIndex);
        if (userItem.locksMove()) {
            user.itemRevealed = true;
            if (!user.choiceLocked) {
                user.choiceLocked = true;
                user.choiceMove = slot->moveName;
                addLog(QString("%1 被 %2 锁定了招式 %3！")
                           .arg(user.shownName(), userItem.displayName, moveData->display));
            }
        }

        delete move;
    }

    // ── 逆鳞：首次使用锁定2-3回合，结束后混乱 ──
    if (moveData->effect == "outrage") {
        if (user.outrageTurns == 0) {
            user.outrageTurns = QRandomGenerator::global()->bounded(2, 4);  // 2-3回合
            user.outrageMove = moveData->name;
            addLog(QString("%1 陷入了逆鳞的狂暴！").arg(user.shownName()));
        }
        user.outrageTurns--;
        if (user.outrageTurns <= 0) {
            user.outrageMove.clear();
            user.confused = true;
            user.confuseTurns = QRandomGenerator::global()->bounded(2, 5);
            addLog(QString("%1 的逆鳞结束了，混乱了！").arg(user.shownName()));
        }
    }

    // ── 气势披带判定（满血受致命伤时保留1HP）──
    if (target.isFainted() && targetHPBeforeMove >= target.maxHP) {
        const Item &targetItem = GameEngine::instance().getItem(target.heldItemIndex);
        if (targetItem.canEndure() && !target.focusSashUsed) {
            target.currentHP = 1;
            target.focusSashUsed = true;
            target.itemRevealed = true;
            addLog(QString("%1 的气势披带挡住了致命一击！").arg(target.shownName()));
        }
    }

    recordMove(isPlayer,user,target,targetHPBeforeMove,offset,moveData->display);
    // ── 招式后置效果 ──────────────────────────
    // 拍落
    if (moveData->effect == "knock_off" && target.heldItemIndex > 0) {
        addLog(QString("拍落了 %1 的 %2！")
                   .arg(target.shownName(),
                        GameEngine::instance().getItem(target.heldItemIndex).displayName));
        target.heldItemIndex = 0;
    }
    // 求雨
    if (moveData->effect == "rain") {
        m_weather = Weather::Rain;
        m_weatherTurns = 5;
        addLog("开始下雨了！");
    }
    // 伏特替换/急速折返
    if (moveData->effect == "switch") {
        if (!isPlayer) {
            // AI 自动换
            int avail = -1;
            for (int i = 0; i < m_ai->team.size(); ++i) {
                if (i != m_ai->activeIndex && !m_ai->team[i].isFainted()) {
                    avail = i; break;
                }
            }
            if (avail >= 0) {
                executeSwitch(*m_ai, avail, false);
            }
        } else {
            // 玩家：弹窗选换
            m_pendingSwitchAfterMove = true;
        }
    }

    // 生命宝珠扣血（user的道具）
    const Item &userItem = GameEngine::instance().getItem(user.heldItemIndex);
    if (userItem.effect == "power_boost") {
        user.itemRevealed = true;
        int recoil = user.maxHP / 10;
        user.takeDamage(recoil);
    }

    // 弱点保险（target的道具，被克制攻击时触发）
    const Item &targetItem = GameEngine::instance().getItem(target.heldItemIndex);
    if (targetItem.isWeaknessPolicy()) {
        double mult = m_typeChart->getMultiplier(moveData->type, target.type1, target.type2);
        if (mult >= 2.0) {
            target.itemRevealed = true;
            target.stages.atk = std::min(target.stages.atk + 2, 6);
            target.stages.spa = std::min(target.stages.spa + 2, 6);
            addLog(QString("%1 的弱点保险触发了！攻击和特攻大幅提升！").arg(target.shownName()));
        }
    }

    // 濒死判定
    if (target.isFainted()) {
        addLog(QString("%1 倒下了！").arg(target.shownName()));
        checkFainted();
    }
}

void Battle::executeSwitch(Trainer &trainer, int newIndex, bool isPlayer)
{
    if (newIndex < 0 || newIndex >= trainer.team.size()) return;
    if (trainer.team[newIndex].isFainted()) return;

    Pokemon *old = trainer.active();
    QString oldName = old ? old->displayName : "";
    trainer.activeIndex = newIndex;
    recordSwitch(isPlayer,*trainer.active());
    Pokemon *newPkm = trainer.active();

    addLog(QString("%1 收回了 %2，派出了 %3！")
               .arg(trainer.name, oldName, newPkm->displayName));

    // 标记为已暴露，清除旧精灵的寄生种子/剧毒计数/讲究锁定
    trainer.revealedIndices.insert(newIndex);
    if (old) {
        old->leechSeeded = false;
        old->toxicCounter = 0;
        old->choiceLocked = false;
        old->choiceMove.clear();
    }

    // 入场时触发沙暴/降雪特性
    // 简化处理：在回合收尾中统一处理天气
}

void Battle::endOfTurn()
{
    // ── 状态伤害 ──────────────────────────────
    auto applyStatusDamage = [this](Pokemon &p) {
        if (p.isFainted()) return;
        switch (p.status) {
        case StatusCondition::Burn:
            p.takeDamage(p.maxHP / 16);
            addLog(QString("%1 因烧伤受到了伤害！").arg(p.shownName()));
            break;
        case StatusCondition::Poison:
            p.takeDamage(p.maxHP / 8);
            addLog(QString("%1 因中毒受到了伤害！").arg(p.shownName()));
            break;
        case StatusCondition::Toxic:
            p.toxicCounter++;
            p.takeDamage((p.maxHP * p.toxicCounter) / 16);
            addLog(QString("%1 因剧毒受到了伤害！").arg(p.shownName()));
            break;
        default: break;
        }
    };

    if (m_player->active()) applyStatusDamage(*m_player->active());
    if (m_ai->active()) applyStatusDamage(*m_ai->active());

    // ── 寄生种子吸血 ───────────────────────────
    auto applyLeechSeed = [this](Pokemon &victim, Pokemon &healer) {
        if (victim.isFainted() || healer.isFainted()) return;
        if (victim.leechSeeded) {
            int drain = victim.maxHP / 8;
            if (drain < 1) drain = 1;
            victim.takeDamage(drain);
            healer.healHP(drain);
            addLog(QString("%1 被寄生种子吸取了 HP！").arg(victim.shownName()));
        }
    };
    // 玩家精灵被寄生 → AI 回血
    if (m_player->active() && m_ai->active()) {
        applyLeechSeed(*m_player->active(), *m_ai->active());
        applyLeechSeed(*m_ai->active(), *m_player->active());
    }

    // ── 道具触发（剩饭回血）─────────────────────
    auto applyItemHeal = [this](Pokemon &p) {
        if (p.isFainted()) return;
        const Item &item = GameEngine::instance().getItem(p.heldItemIndex);
        if (item.healsPerTurn()) {
            p.itemRevealed = true;
            int heal = p.maxHP / 16;
            p.healHP(heal);
            addLog(QString("%1 的 %2 回复了HP！").arg(p.shownName(), item.displayName));
        }
    };

    if (m_player->active()) applyItemHeal(*m_player->active());
    if (m_ai->active()) applyItemHeal(*m_ai->active());

    // ── 天气持续伤害 ─────────────────────────────
    if (m_weather != Weather::None) {
        m_weatherTurns--;
        if (m_weatherTurns <= 0)
            m_weather = Weather::None;
    }

    // 再次检查濒死
    checkFainted();
}

void Battle::checkFainted()
{
    if (m_result!=BattleResult::Ongoing) return;
    // AI 方自动换宠
    if (m_ai->active() && m_ai->active()->isFainted()) {
        if (m_ai->allFainted()) {
            m_result = BattleResult::PlayerWin;
            addLog(QString("=== %1 获胜！ ===").arg(m_player->name));
            emit battleEnded(m_result);
            return;
        } else {
            int next = forceSwitch(*m_ai, false);
            if (next >= 0) {
                m_ai->activeIndex = next;
                recordSwitch(false,*m_ai->active());
                m_ai->revealedIndices.insert(next);
                addLog(QString("%1 派出了 %2！")
                           .arg(m_ai->name, m_ai->active()->shownName()));
            }
        }
    }

    // 玩家方 → 暂停等手动选择
    if (m_player->active() && m_player->active()->isFainted()) {
        if (m_player->allFainted()) {
            m_result = BattleResult::AIWin;
            addLog(QString("=== %1 获胜！ ===").arg(m_ai->name));
            emit battleEnded(m_result);
            return;
        } else if (m_player->availableCount() > 0) {
            m_waitingForPlayerSwitch = true;
            emit playerSwitchNeeded(true);
            return;
        }
    }
}

void Battle::resumeAfterSwitch(int switchToIndex)
{
    if (!m_waitingForPlayerSwitch) return;
    m_waitingForPlayerSwitch = false;

    if (switchToIndex < 0 || switchToIndex >= m_player->team.size()) return;
    if (m_player->team[switchToIndex].isFainted()) return;

    m_player->activeIndex = switchToIndex;
    recordSwitch(true,*m_player->active());
    m_player->revealedIndices.insert(switchToIndex);
    addLog(QString("%1 派出了 %2！")
               .arg(m_player->name, m_player->active()->shownName()));

    // U-turn 后需要对手攻击新上场的精灵
    if (m_needOpponentAttackAfterSwitch) {
        m_needOpponentAttackAfterSwitch = false;
        if (m_result == BattleResult::Ongoing) {
            executeMove(*m_ai->active(), *m_player->active(), m_aiMoveSlotForResume, false);
            // 攻击完后才做回合收尾
            endOfTurn();
            checkFainted();
        }
    }
    // 注意：濒死换宠时 endOfTurn 已在 executeRound 中调用过，这里不再重复

    if (m_player->active()) m_player->active()->protectUsed = false;
    if (m_ai->active()) m_ai->active()->protectUsed = false;
    emit roundExecuted();
}

int Battle::forceSwitch(Trainer &trainer, bool isPlayer)
{
    for (int i = 0; i < trainer.team.size(); ++i) {
        if (!trainer.team[i].isFainted() && i != trainer.activeIndex)
            return i;
    }
    return -1;
}

void Battle::addLog(const QString &msg)
{
    m_log.append(msg);
    emit logUpdated(msg);
}

void Battle::recordMove(bool player,const Pokemon &actor,const Pokemon &target,
                        int before,int offset,QString move)
{
    const QStringList lines=m_log.mid(offset);
    events.append(QJsonObject{{"turn",m_turnCount},{"kind","move"},{"player",player},
        {"slot",player?m_player->activeIndex:m_ai->activeIndex},{"actor",actor.shownName()},
        {"move",move},{"target",target.shownName()},{"hp",target.currentHP},
        {"damage",qMax(0,before-target.currentHP)},{"ko",before>0 && target.isFainted()},
        {"crit",lines.contains("会心一击！")},{"miss",lines.join("").contains("没有命中！")}});
}

void Battle::recordSwitch(bool player,const Pokemon &actor)
{
    events.append(QJsonObject{{"turn",m_turnCount},{"kind","switch"},
        {"player",player},{"actor",actor.shownName()}});
}

QByteArray Battle::report() const
{
    return QJsonDocument(QJsonObject{{"events",events},{"turns",m_turnCount},
        {"log",QJsonArray::fromStringList(m_log)},{"level",m_ai->difficulty},
        {"result",int(m_result)}}).toJson(QJsonDocument::Compact);
}
