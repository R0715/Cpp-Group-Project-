#include "frontend/battlepage.h"
#include "frontend/switchdialog.h"
#include "backend/game_engine.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QScrollBar>
#include <QTimer>
#include <QPropertyAnimation>
#include <QMovie>
#include <QFile>
#include <QCoreApplication>

BattlePage::BattlePage(QWidget *parent)
    : QWidget(parent)
{
    auto *mainLayout = new QVBoxLayout(this);

    // ── 标题行 ────────────────────────────────
    auto *topLayout = new QHBoxLayout();

    // 我方
    auto *playerBox = new QGroupBox("我方");
    auto *pLayout = new QVBoxLayout(playerBox);
    pLayout->setAlignment(Qt::AlignCenter);
    m_playerName = new QLabel("训练家");
    m_playerName->setAlignment(Qt::AlignCenter);
    m_playerName->setStyleSheet("font-size: 16px; font-weight: bold;");
    m_playerSprite = new QLabel();
    m_playerSprite->setAlignment(Qt::AlignCenter);
    m_playerSprite->setMinimumSize(100, 100);
    m_playerSprite->setStyleSheet("background: #E8F5E9; border: 2px solid #A5D6A7; border-radius: 8px;");
    m_playerPokemon = new QLabel("");
    m_playerPokemon->setAlignment(Qt::AlignCenter);
    m_playerPokemon->setStyleSheet("font-size: 16px; font-weight: bold;");
    m_playerHPBar = new QProgressBar();
    m_playerHPBar->setRange(0, 300);
    m_playerHPBar->setTextVisible(false);
    m_playerHPBar->setFixedHeight(22);
    m_playerHPBar->setStyleSheet(
        "QProgressBar { background: #EEE; border: 1px solid #999; border-radius: 4px; }"
        "QProgressBar::chunk { background: #66BB6A; border-radius: 3px; }");
    m_playerHPText = new QLabel("HP: 0/0");
    m_playerHPText->setAlignment(Qt::AlignCenter);
    m_playerStatus = new QLabel("");
    m_playerStatus->setAlignment(Qt::AlignCenter);
    m_playerStatus->setStyleSheet("color: red; font-weight: bold;");
    m_playerItem = new QLabel("");
    m_playerItem->setAlignment(Qt::AlignCenter);
    m_playerItem->setStyleSheet("color: #FF9800; font-weight: bold;");
    pLayout->addWidget(m_playerName);
    pLayout->addWidget(m_playerSprite);
    pLayout->addWidget(m_playerPokemon);
    pLayout->addWidget(m_playerHPBar);
    pLayout->addWidget(m_playerHPText);
    pLayout->addWidget(m_playerStatus);
    pLayout->addWidget(m_playerItem);
    topLayout->addWidget(playerBox);

    topLayout->addStretch();

    // 对方
    auto *aiBox = new QGroupBox("对手");
    auto *aLayout = new QVBoxLayout(aiBox);
    aLayout->setAlignment(Qt::AlignCenter);
    m_aiName = new QLabel("对手训练家");
    m_aiName->setAlignment(Qt::AlignCenter);
    m_aiName->setStyleSheet("font-size: 16px; font-weight: bold;");
    m_aiSprite = new QLabel();
    m_aiSprite->setAlignment(Qt::AlignCenter);
    m_aiSprite->setMinimumSize(100, 100);
    m_aiSprite->setStyleSheet("background: #FFEBEE; border: 2px solid #EF9A9A; border-radius: 8px;");
    m_aiPokemon = new QLabel("");
    m_aiPokemon->setAlignment(Qt::AlignCenter);
    m_aiPokemon->setStyleSheet("font-size: 16px; font-weight: bold;");
    m_aiHPBar = new QProgressBar();
    m_aiHPBar->setRange(0, 300);
    m_aiHPBar->setTextVisible(false);
    m_aiHPBar->setFixedHeight(22);
    m_aiHPBar->setStyleSheet(
        "QProgressBar { background: #EEE; border: 1px solid #999; border-radius: 4px; }"
        "QProgressBar::chunk { background: #EF5350; border-radius: 3px; }");
    m_aiHPText = new QLabel("HP: 0/0");
    m_aiHPText->setAlignment(Qt::AlignCenter);
    m_aiStatus = new QLabel("");
    m_aiStatus->setAlignment(Qt::AlignCenter);
    m_aiStatus->setStyleSheet("color: red; font-weight: bold;");
    m_aiItem = new QLabel("");
    m_aiItem->setAlignment(Qt::AlignCenter);
    m_aiItem->setStyleSheet("color: #FF9800; font-weight: bold;");
    aLayout->addWidget(m_aiName);
    aLayout->addWidget(m_aiSprite);
    aLayout->addWidget(m_aiPokemon);
    aLayout->addWidget(m_aiHPBar);
    aLayout->addWidget(m_aiHPText);
    aLayout->addWidget(m_aiStatus);
    aLayout->addWidget(m_aiItem);
    topLayout->addWidget(aiBox);

    mainLayout->addLayout(topLayout);

    // ── 场下精灵 ──────────────────────────────
    auto *benchLayout = new QHBoxLayout();
    for (int i = 0; i < 3; ++i) {
        m_benchSlots[i] = new QLabel("空");
        m_benchSlots[i]->setStyleSheet(
            "font-size: 12px; padding: 4px 8px; border: 1px solid #ccc; border-radius: 4px;"
            "background: #FFF;");
        benchLayout->addWidget(m_benchSlots[i]);
    }
    mainLayout->addLayout(benchLayout);

    // ── 对方队伍 + 能力变化 ──────────────────
    auto *infoRow = new QHBoxLayout();

    // 对方队伍
    auto *oppBox = new QGroupBox("对方队伍");
    auto *oppLayout = new QHBoxLayout(oppBox);
    for (int i = 0; i < 3; ++i) {
        m_oppTeamSlots[i] = new QLabel("???");
        m_oppTeamSlots[i]->setAlignment(Qt::AlignCenter);
        m_oppTeamSlots[i]->setStyleSheet(
            "font-size: 11px; padding: 4px; border: 1px solid #EF9A9A; border-radius: 4px;"
            "background: #FFF; min-width: 80px;");
        oppLayout->addWidget(m_oppTeamSlots[i]);
    }
    infoRow->addWidget(oppBox);

    // 能力变化
    auto *statBox = new QGroupBox("能力变化");
    auto *statLayout = new QHBoxLayout(statBox);
    m_statStagesLabel = new QLabel("");
    m_statStagesLabel->setStyleSheet("font-size: 12px; color: #333;");
    statLayout->addWidget(m_statStagesLabel);
    infoRow->addWidget(statBox);

    mainLayout->addLayout(infoRow);

    // ── 战斗记录（主体区域，可滚动回顾）─────────
    auto *logHeader = new QLabel("—— 对战记录 ——");
    logHeader->setAlignment(Qt::AlignCenter);
    logHeader->setStyleSheet("font-size: 13px; font-weight: bold; color: #555; margin-top: 6px;");
    mainLayout->addWidget(logHeader);

    m_logView = new QTextEdit();
    m_logView->setReadOnly(true);
    m_logView->setStyleSheet(
        "QTextEdit {"
        "  background: #1A1A2E; color: #E0E0E0;"
        "  border: 2px solid #333; border-radius: 4px;"
        "  font-family: 'Microsoft YaHei', sans-serif; font-size: 14px;"
        "  padding: 8px;"
        "}");
    mainLayout->addWidget(m_logView, 1);  // stretch factor 1，填满剩余空间

    // ── 操作按钮 ──────────────────────────────
    auto *btnLayout = new QVBoxLayout();

    for (int i = 0; i < 4; ++i) {
        m_moveBtns[i] = new QPushButton();
        m_moveBtns[i]->setStyleSheet(
            "QPushButton { font-size: 14px; padding: 10px; background: #42A5F5; color: white;"
            "border: none; border-radius: 4px; }"
            "QPushButton:hover:enabled { background: #1E88E5; }"
            "QPushButton:disabled { background: #BDBDBD; }");
        btnLayout->addWidget(m_moveBtns[i]);
        connect(m_moveBtns[i], &QPushButton::clicked, this, [this, i]() { onMoveButton(i); });
    }

    auto *actionRow = new QHBoxLayout();
    m_btnSwitch = new QPushButton("更换精灵");
    m_btnSwitch->setStyleSheet("font-size: 14px; padding: 8px 20px; background: #FFA726; color: white; border-radius: 4px;");
    m_btnForfeit = new QPushButton("投降");
    m_btnForfeit->setStyleSheet("font-size: 14px; padding: 8px 20px; background: #EF5350; color: white; border-radius: 4px;");
    m_btnSave   = new QPushButton("保存并退出");
    m_btnSave->setStyleSheet("font-size: 14px; padding: 8px 20px; background: #78909C; color: white; border-radius: 4px;");
    actionRow->addWidget(m_btnSwitch);
    actionRow->addWidget(m_btnForfeit);
    actionRow->addWidget(m_btnSave);
    actionRow->addStretch();
    btnLayout->addLayout(actionRow);

    connect(m_btnSwitch, &QPushButton::clicked, this, &BattlePage::onSwitchButton);
    connect(m_btnForfeit, &QPushButton::clicked, this, &BattlePage::onForfeit);
    connect(m_btnSave, &QPushButton::clicked, this, &BattlePage::onSaveAndQuit);

    mainLayout->addLayout(btnLayout);
}

void BattlePage::setBattle(Battle *battle)
{
    // 清理旧的结果标签
    if (m_resultOverlay) {
        m_resultOverlay->deleteLater();
        m_resultOverlay = nullptr;
    }
    m_btnForfeit->setEnabled(true);
    m_btnSave->setEnabled(true);
    m_battle = battle;
    m_logView->clear();
    m_waitingForPlayer = true;
    m_pendingMoveSlot = -1;
    m_pendingSwitchTo = -1;

    // 连接信号
    connect(m_battle, &Battle::roundExecuted, this, &BattlePage::onRoundExecuted);
    connect(m_battle, &Battle::battleEnded, this, &BattlePage::onBattleEnded);
    connect(m_battle, &Battle::playerSwitchNeeded, this, &BattlePage::onPlayerSwitchNeeded);

    // 第一次刷新日志
    refreshBattleLog();

    refreshUI();
    enableMoveButtons(true);
}

bool BattlePage::isBattleOver() const
{
    return m_battle && m_battle->result() != BattleResult::Ongoing;
}

void BattlePage::onMoveButton(int slot)
{
    if (!m_waitingForPlayer || !m_battle) return;

    const Pokemon *active = m_battle->player()->active();
    if (!active) return;
    if (slot >= 4) return;

    // 检查是否有可用 PP（挣扎除外——所有技能 PP 都耗尽时允许）
    bool allPPEmpty = true;
    for (int i = 0; i < 4; ++i)
        if (active->moves[i].currentPP > 0) allPPEmpty = false;
    if (active->moves[slot].currentPP <= 0 && !allPPEmpty && !active->charging && !active->outrageTurns) return;

    m_pendingMoveSlot = slot;
    m_pendingSwitchTo = -1;
    m_waitingForPlayer = false;
    enableMoveButtons(false);

    m_battle->executeRound(slot, -1);
    refreshUI();
    refreshBattleLog();
}

void BattlePage::onSwitchButton()
{
    if (!m_waitingForPlayer || !m_battle) return;

    const Player *player = m_battle->player();
    if (!player || player->availableCount() <= 1) return; // 无可用替补

    // 弹出换宠选择对话框
    SwitchDialog dialog(player->team, player->activeIndex, this);
    if (dialog.exec() != QDialog::Accepted) {
        // 用户取消，回到技能选择
        return;
    }

    int idx = dialog.selectedIndex();
    if (idx < 0 || idx >= player->team.size()
        || idx == player->activeIndex
        || player->team[idx].isFainted()) {
        return;
    }

    m_pendingSwitchTo = idx;
    m_pendingMoveSlot = -1;
    m_waitingForPlayer = false;
    enableMoveButtons(false);
    m_battle->executeRound(-1, idx);
    refreshUI();
    refreshBattleLog();
}

void BattlePage::onForfeit()
{
    if (m_battle)
        m_battle->forfeit();
    emit backToMenu();
}

void BattlePage::onSaveAndQuit()
{
    emit saveRequested();
}

void BattlePage::onRoundExecuted()
{
    refreshUI();
    refreshBattleLog();

    if (m_battle && m_battle->result() == BattleResult::Ongoing) {
        m_waitingForPlayer = true;
        enableMoveButtons(true);
    }
}

void BattlePage::refreshBattleLog()
{
    if (!m_battle) return;

    const auto &log = m_battle->log();
    m_logView->clear();

    for (const QString &msg : log) {
        QString color = "#E0E0E0";
        if (msg.startsWith("==="))
            color = "#FFD54F";
        else if (msg.startsWith("---"))
            color = "#81D4FA";
        else if (msg.startsWith("我方"))
            color = "#81C784";
        else if (msg.startsWith("对方"))
            color = "#EF5350";
        else if (msg.contains("效果拔群"))
            color = "#FF8A65";
        else if (msg.contains("收效甚微"))
            color = "#90A4AE";
        else if (msg.contains("没有效果"))
            color = "#B0BEC5";
        else if (msg.contains("会心一击"))
            color = "#FFD740";
        else if (msg.contains("烧伤了") || msg.contains("中毒了") ||
                 msg.contains("麻痹了") || msg.contains("冻住了") ||
                 msg.contains("睡着了"))
            color = "#CE93D8";
        else if (msg.contains("倒下了"))
            color = "#FF5252";
        else if (msg.contains("对") && msg.contains("使用了"))
            color = "#FFFFFF";

        m_logView->append(
            QString("<span style='color:%1'>%2</span>").arg(color, msg.toHtmlEscaped()));
    }

    // 滚到底部
    QScrollBar *sb = m_logView->verticalScrollBar();
    sb->setValue(sb->maximum());
}

void BattlePage::onPlayerSwitchNeeded(bool forced)
{
    if (!m_battle) return;
    const Player *player = m_battle->player();
    if (!player) return;

    // 弹出换宠对话框（forced=true 时不允许取消）
    SwitchDialog dialog(player->team, player->activeIndex, this, forced);
    if (dialog.exec() == QDialog::Accepted && dialog.selectedIndex() >= 0) {
        m_battle->resumeAfterSwitch(dialog.selectedIndex());
        refreshUI();
        refreshBattleLog();
        if (m_battle->result() == BattleResult::Ongoing) {
            m_waitingForPlayer = true;
            enableMoveButtons(true);
        }
    }
}

void BattlePage::onBattleEnded(BattleResult result)
{
    refreshBattleLog();
    m_waitingForPlayer=false;
    m_btnForfeit->setEnabled(false);
    m_btnSave->setEnabled(false);
    showResult(result);
}

void BattlePage::refreshUI()
{
    if (!m_battle) return;

    const Player *player = m_battle->player();
    const AITrainer *ai = m_battle->ai();

    // 场上精灵
    if (player && player->active()) {
        refreshPokemonDisplay(*player->active(), m_playerPokemon, m_playerSprite,
                               m_playerStatus, m_playerHPBar, m_playerHPText, m_playerItem, true);
        const Item &item = GameEngine::instance().getItem(player->active()->heldItemIndex);
        m_playerItem->setText(item.isNone() ? "" : item.displayName);
    }
    if (ai && ai->active()) {
        refreshPokemonDisplay(*ai->active(), m_aiPokemon, m_aiSprite,
                               m_aiStatus, m_aiHPBar, m_aiHPText, m_aiItem, false);
        const Item &aiItem = GameEngine::instance().getItem(ai->active()->heldItemIndex);
        m_aiItem->setText((aiItem.isNone() || !ai->active()->itemRevealed) ? "" : aiItem.displayName);
    }

    // 场下精灵（我方）
    if (player) {
        for (int i = 0; i < 3 && i < player->team.size(); ++i) {
            const auto &p = player->team[i];
            if (p.isFainted())
                m_benchSlots[i]->setText(QString("[☠] %1").arg(p.shownName()));
            else if (i == player->activeIndex)
                m_benchSlots[i]->setText(QString("[▲] %1").arg(p.shownName()));
            else
                m_benchSlots[i]->setText(QString("%1 HP:%2/%3")
                    .arg(p.shownName()).arg(p.currentHP).arg(p.maxHP));
        }
    }

    // 对方队伍（仅已暴露的）
    if (ai) {
        for (int i = 0; i < 3 && i < ai->team.size(); ++i) {
            if (!ai->revealedIndices.contains(i)) {
                m_oppTeamSlots[i]->setText("???");
                m_oppTeamSlots[i]->setStyleSheet(
                    "font-size: 11px; padding: 4px; border: 1px solid #ccc; border-radius: 4px;"
                    "background: #F5F5F5; color: #999; min-width: 80px;");
                continue;
            }
            const auto &p = ai->team[i];
            QString statusStr;
            switch (p.status) {
            case StatusCondition::Burn:     statusStr = " [烧伤]"; break;
            case StatusCondition::Poison:   statusStr = " [中毒]"; break;
            case StatusCondition::Toxic:    statusStr = " [剧毒]"; break;
            case StatusCondition::Paralyze: statusStr = " [麻痹]"; break;
            case StatusCondition::Sleep:    statusStr = " [睡眠]"; break;
            case StatusCondition::Freeze:   statusStr = " [冰冻]"; break;
            default: break;
            }
            int pct = (p.currentHP * 100 + p.maxHP / 2) / p.maxHP;
            if (p.isFainted()) {
                m_oppTeamSlots[i]->setText(QString("%1 [☠]").arg(p.shownName()));
                m_oppTeamSlots[i]->setStyleSheet(
                    "font-size: 11px; padding: 4px; border: 1px solid #EF9A9A; border-radius: 4px;"
                    "background: #FFEBEE; color: #999; min-width: 80px;");
            } else if (i == ai->activeIndex) {
                m_oppTeamSlots[i]->setText(QString("[▲] %1\n%2%%3")
                    .arg(p.shownName()).arg(pct).arg(statusStr));
                m_oppTeamSlots[i]->setStyleSheet(
                    "font-size: 11px; padding: 4px; border: 2px solid #EF5350; border-radius: 4px;"
                    "background: #FFEBEE; min-width: 80px; font-weight: bold;");
            } else {
                m_oppTeamSlots[i]->setText(QString("%1\n%2%%3")
                    .arg(p.shownName()).arg(pct).arg(statusStr));
                m_oppTeamSlots[i]->setStyleSheet(
                    "font-size: 11px; padding: 4px; border: 1px solid #EF9A9A; border-radius: 4px;"
                    "background: #FFF; min-width: 80px;");
            }
        }
    }

    // ── 能力变化面板 ──
    auto formatStages = [](const QString &who, const StatStages &st) -> QString {
        QStringList parts;
        if (st.atk != 0) parts.append(QString("攻击%1").arg(st.atk > 0 ? "+" + QString::number(st.atk) : QString::number(st.atk)));
        if (st.def != 0) parts.append(QString("防御%1").arg(st.def > 0 ? "+" + QString::number(st.def) : QString::number(st.def)));
        if (st.spa != 0) parts.append(QString("特攻%1").arg(st.spa > 0 ? "+" + QString::number(st.spa) : QString::number(st.spa)));
        if (st.spd != 0) parts.append(QString("特防%1").arg(st.spd > 0 ? "+" + QString::number(st.spd) : QString::number(st.spd)));
        if (st.spe != 0) parts.append(QString("速度%1").arg(st.spe > 0 ? "+" + QString::number(st.spe) : QString::number(st.spe)));
        if (parts.isEmpty()) return QString("%1: 无变化").arg(who);
        return QString("%1: %2").arg(who, parts.join(" / "));
    };

    QString playerStats = player && player->active()
        ? formatStages("我方", player->active()->stages) : "";
    QString aiStats = ai && ai->active()
        ? formatStages("对方", ai->active()->stages) : "";

    QString allStats;
    if (!playerStats.isEmpty()) allStats += playerStats;
    if (!aiStats.isEmpty()) {
        if (!allStats.isEmpty()) allStats += "\n";
        allStats += aiStats;
    }
    if (allStats.isEmpty()) allStats = "双方无能力变化";
    m_statStagesLabel->setText(allStats);

    // 更新技能按钮
    if (player && player->active()) {
        const auto &p = *player->active();
        bool isCharging = p.charging;
        bool isOutrageLocked = p.outrageTurns > 0;
        bool isChoiceLocked = p.choiceLocked;

        // 检查是否所有技能 PP 耗尽
        bool allPPEmpty = true;
        for (int i = 0; i < 4; ++i)
            if (p.moves[i].currentPP > 0 && !p.moves[i].moveName.isEmpty()) allPPEmpty = false;

        for (int i = 0; i < 4; ++i) {
            if (!p.moves[i].moveName.isEmpty()) {
                const MoveData *md = GameEngine::instance().findMove(p.moves[i].moveName);
                if (md) {
                    QString extra;
                    if (isCharging && p.moves[i].moveName == p.chargingMove)
                        extra = " [蓄力中]";
                    else if (isOutrageLocked && p.moves[i].moveName == p.outrageMove)
                        extra = " [狂暴中]";
                    else if (isChoiceLocked && p.moves[i].moveName == p.choiceMove)
                        extra = " [锁定]";

                    m_moveBtns[i]->setText(
                        QString("%1 (%2) PP:%3/%4%5")
                            .arg(md->display, md->type)
                            .arg(p.moves[i].currentPP).arg(md->maxPP).arg(extra));
                }
                bool isLockedMove = (isCharging && p.moves[i].moveName == p.chargingMove)
                                 || (isOutrageLocked && p.moves[i].moveName == p.outrageMove)
                                 || (isChoiceLocked && p.moves[i].moveName == p.choiceMove);
                bool locked = isCharging || isOutrageLocked || isChoiceLocked;
                m_moveBtns[i]->setEnabled(
                    (!locked || isLockedMove) && (p.moves[i].currentPP > 0 || isCharging || isOutrageLocked) && m_waitingForPlayer && !isBattleOver());
            } else {
                m_moveBtns[i]->setText("- 空 -");
                m_moveBtns[i]->setEnabled(false);
            }
        }

        // 所有技能 PP 耗尽时显示挣扎按钮
        if (allPPEmpty && !isCharging && !isOutrageLocked && !isChoiceLocked && m_waitingForPlayer) {
            m_moveBtns[0]->setText("挣扎（无PP）");
            m_moveBtns[0]->setEnabled(true);
        }
    }
}

void BattlePage::refreshPokemonDisplay(const Pokemon &pkm, QLabel *nameLabel,
                                        QLabel *spriteLabel, QLabel *statusLabel,
                                        QProgressBar *hpBar, QLabel *hpText,
                                        QLabel *itemLabel, bool isPlayer)
{
    Q_UNUSED(itemLabel);
    nameLabel->setText(pkm.shownName());

    // ── 精灵动态 GIF（多路径搜索，兼容双击exe运行）──
    QString imgName = pkm.name.toLower();
    if (pkm.name == "AlolanNinetales") imgName = "ninetalesalola";

    QStringList imgDirs = {
        "resources/images/",
        "../resources/images/",
        QCoreApplication::applicationDirPath() + "/resources/images/",
        QCoreApplication::applicationDirPath() + "/../resources/images/"
    };
    QString gifPath, pngPath;
    for (const auto &d : imgDirs) {
        if (QFile::exists(d + imgName + ".gif")) { gifPath = d + imgName + ".gif"; break; }
    }
    for (const auto &d : imgDirs) {
        if (QFile::exists(d + imgName + ".png")) { pngPath = d + imgName + ".png"; break; }
    }

    QMovie *oldMovie = spriteLabel->movie();
    if (oldMovie) { oldMovie->stop(); spriteLabel->setMovie(nullptr); }

    if (!gifPath.isEmpty()) {
        QMovie *movie = new QMovie(gifPath);
        movie->setScaledSize(QSize(96, 96));
        spriteLabel->setMovie(movie);
        movie->start();
    } else if (!pngPath.isEmpty()) {
        spriteLabel->setPixmap(QPixmap(pngPath).scaled(96, 96, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        spriteLabel->setText("?");
    }

    hpBar->setRange(0, pkm.maxHP);

    // ── HP 血条动画 ──
    int targetHP = pkm.currentHP;
    if (hpBar->value() != targetHP) {
        auto *anim = new QPropertyAnimation(hpBar, "value", hpBar);
        anim->setDuration(400);
        anim->setStartValue(hpBar->value());
        anim->setEndValue(targetHP);
        anim->setEasingCurve(QEasingCurve::InOutCubic);
        anim->start(QAbstractAnimation::DeleteWhenStopped);
    }

    // HP 文字：玩家显示具体数值，对手只显示百分比
    if (isPlayer) {
        hpText->setText(QString("HP: %1 / %2").arg(pkm.currentHP).arg(pkm.maxHP));
    } else {
        int pct = (pkm.currentHP * 100 + pkm.maxHP / 2) / pkm.maxHP;
        if (pct > 100) pct = 100;
        hpText->setText(QString("HP: %1%").arg(pct));
    }

    // HP 条颜色
    double pct = pkm.hpPercent();
    QString color;
    if (pct > 0.5) color = "#66BB6A";
    else if (pct > 0.2) color = "#FFA726";
    else color = "#EF5350";
    hpBar->setStyleSheet(
        QString("QProgressBar::chunk { background: %1; } QProgressBar { border: 1px solid #999; }")
            .arg(color));

    // 状态
    QString statusText;
    switch (pkm.status) {
    case StatusCondition::Burn:     statusText = "[烧伤]"; break;
    case StatusCondition::Poison:   statusText = "[中毒]"; break;
    case StatusCondition::Toxic:    statusText = "[剧毒]"; break;
    case StatusCondition::Paralyze: statusText = "[麻痹]"; break;
    case StatusCondition::Sleep:    statusText = QString("[睡眠 %1回合]").arg(pkm.sleepTurns); break;
    case StatusCondition::Freeze:   statusText = "[冰冻]"; break;
    default: break;
    }
    statusLabel->setText(statusText);
}

void BattlePage::enableMoveButtons(bool enable)
{
    if (enable) refreshUI();
    else for (auto button:m_moveBtns) button->setEnabled(false);
    m_btnSwitch->setEnabled(enable);
}

void BattlePage::showResult(BattleResult result)
{
    QString msg;
    if (result == BattleResult::PlayerWin)
        msg = "🏆 你赢了！";
    else if (result == BattleResult::AIWin)
        msg = "💀 你输了……";
    else if (result == BattleResult::PlayerForfeit)
        msg = "你投降了。";
    else return;

    // 弹出结果
    if (m_resultOverlay) m_resultOverlay->deleteLater();
    m_resultOverlay = new QLabel(msg, this);
    m_resultOverlay->setAlignment(Qt::AlignCenter);
    m_resultOverlay->setStyleSheet("font-size: 24px; font-weight: bold; color: white;"
                                    "background: rgba(0,0,0,0.7); padding: 20px; border-radius: 10px;");
    m_resultOverlay->setGeometry(rect().center().x() - 150, rect().center().y() - 50, 300, 100);
    m_resultOverlay->show();

    // 禁用按钮
    enableMoveButtons(false);

    // 正常结束3秒后回菜单；投降已通过 onForfeit 直接跳转，这里不重复
    if (result != BattleResult::PlayerForfeit) {
        QTimer::singleShot(650, this, [this]() {
            emit backToMenu();
        });
    }
}
