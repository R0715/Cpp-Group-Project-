#include "frontend/teameditpage.h"
#include "backend/game_engine.h"

#include <QVBoxLayout>
#include <QMovie>
#include <QFile>
#include <QCoreApplication>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QListWidget>
#include <QComboBox>
#include <QSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QMessageBox>

TeamEditPage::TeamEditPage(QWidget *parent)
    : QWidget(parent)
{
    auto *mainLayout = new QHBoxLayout(this);

    // ── 左侧：宝可梦列表 ──────────────────────
    auto *leftBox = new QVBoxLayout();

    auto *listLabel = new QLabel("可选宝可梦（点击选择）");
    listLabel->setStyleSheet("font-size: 14px; font-weight: bold;");
    leftBox->addWidget(listLabel);

    m_pkmList = new QListWidget();
    m_pkmList->setMaximumWidth(250);
    leftBox->addWidget(m_pkmList);

    // 精灵预览 GIF
    m_spritePreview = new QLabel();
    m_spritePreview->setAlignment(Qt::AlignCenter);
    m_spritePreview->setFixedSize(100, 100);
    m_spritePreview->setStyleSheet(
        "background: #F5F5F5; border: 2px solid #ddd; border-radius: 8px;");
    leftBox->addWidget(m_spritePreview, 0, Qt::AlignCenter);

    // 种族值预览
    m_labelBaseStats = new QLabel("种族值：");
    m_labelBaseStats->setStyleSheet("font-size: 12px; color: #555;");
    leftBox->addWidget(m_labelBaseStats);

    mainLayout->addLayout(leftBox);

    // ── 右侧：配置区 ──────────────────────────
    auto *rightLayout = new QVBoxLayout();

    // 槽位按钮（可点击编辑已确认的精灵）
    auto *slotBox = new QHBoxLayout();
    for (int i = 0; i < 3; ++i) {
        m_slotBtns[i] = new QPushButton(QString("槽位 %1：空").arg(i + 1));
        m_slotBtns[i]->setStyleSheet(
            "QPushButton { font-size: 12px; padding: 8px; border: 2px dashed #ccc;"
            "border-radius: 4px; background: #FAFAFA; text-align: left; }"
            "QPushButton:hover { border-color: #42A5F5; background: #E3F2FD; }");
        slotBox->addWidget(m_slotBtns[i]);
        connect(m_slotBtns[i], &QPushButton::clicked, this, [this, i]() { editSlot(i); });
    }
    rightLayout->addLayout(slotBox);

    // ── 宝可梦选择 ────────────────────────────
    auto *pkmBox = new QGroupBox("选择宝可梦");
    auto *pkmLayout = new QHBoxLayout(pkmBox);
    m_comboPokemon = new QComboBox();
    m_comboPokemon->setMinimumWidth(180);
    pkmLayout->addWidget(new QLabel("宝可梦："));
    pkmLayout->addWidget(m_comboPokemon);
    pkmLayout->addStretch();
    rightLayout->addWidget(pkmBox);

    // ── 昵称 ──────────────────────────────────
    auto *nickBox = new QGroupBox("昵称（可选）");
    auto *nickLayout = new QHBoxLayout(nickBox);
    m_nicknameEdit = new QLineEdit();
    m_nicknameEdit->setPlaceholderText("不填则使用精灵原名");
    m_nicknameEdit->setMaxLength(10);
    m_nicknameEdit->setStyleSheet(
        "font-size: 13px; padding: 4px 8px;"
        "background: #FFF; color: #333; border: 1px solid #CCC; border-radius: 4px;");
    nickLayout->addWidget(m_nicknameEdit);
    rightLayout->addWidget(nickBox);

    // ── 性格 ──────────────────────────────────
    auto *natBox = new QGroupBox("性格");
    auto *natLayout = new QHBoxLayout(natBox);
    m_comboNature = new QComboBox();
    for (const auto &n : NATURES)
        if (n.isNeutral())
            m_comboNature->addItem(QString("%1（无修正）").arg(n.display));
        else
            m_comboNature->addItem(QString("%1 (+%2 / -%3)").arg(n.display, n.boostStat, n.reduceStat));
    natLayout->addWidget(m_comboNature);
    natLayout->addStretch();
    rightLayout->addWidget(natBox);

    // ── 努力值 ──────────────────────────────────
    auto *evBox = new QGroupBox("努力值分配（单≤252，总≤510）");
    auto *evGrid = new QGridLayout(evBox);
    QStringList statNames = {"HP", "攻击", "防御", "特攻", "特防", "速度"};
    QSpinBox **evSpinners[] = {&m_evHP, &m_evAtk, &m_evDef, &m_evSpA, &m_evSpD, &m_evSpe};
    for (int i = 0; i < 6; ++i) {
        auto *sp = new QSpinBox();
        sp->setRange(0, 252);
        sp->setSingleStep(4);
        sp->setValue(0);
        *evSpinners[i] = sp;
        evGrid->addWidget(new QLabel(statNames[i]), i / 3, (i % 3) * 3);
        evGrid->addWidget(sp, i / 3, (i % 3) * 3 + 1);
    }
    m_evRemLabel = new QLabel("剩余：510");
    evGrid->addWidget(m_evRemLabel, 2, 0, 1, 2);
    rightLayout->addWidget(evBox);

    // 连接努力值变化
    auto connectEV = [this](QSpinBox *sp) {
        connect(sp, QOverload<int>::of(&QSpinBox::valueChanged), this, [this]() { updateEVRemaining(); });
    };
    for (auto *sp : {m_evHP, m_evAtk, m_evDef, m_evSpA, m_evSpD, m_evSpe})
        connectEV(sp);

    // ── 特性 ──────────────────────────────────
    auto *abBox = new QGroupBox("特性");
    auto *abLayout = new QHBoxLayout(abBox);
    m_comboAbility = new QComboBox();
    m_comboAbility->setMinimumWidth(250);
    abLayout->addWidget(m_comboAbility);
    abLayout->addStretch();
    rightLayout->addWidget(abBox);

    // ── 携带道具 ──────────────────────────────
    auto *itemBox = new QGroupBox("携带道具");
    auto *itemLayout = new QHBoxLayout(itemBox);
    m_comboItem = new QComboBox();
    m_comboItem->setMinimumWidth(200);
    itemLayout->addWidget(m_comboItem);
    itemLayout->addStretch();
    rightLayout->addWidget(itemBox);

    // 道具描述
    m_itemDescLabel = new QLabel("");
    m_itemDescLabel->setStyleSheet(
        "font-size: 12px; color: #555; background: #FFF8E1;"
        "border: 1px solid #FFB74D; border-radius: 4px; padding: 4px;");
    m_itemDescLabel->setWordWrap(true);
    rightLayout->addWidget(m_itemDescLabel);

    connect(m_comboItem, QOverload<int>::of(&QComboBox::currentIndexChanged),
            this, [this]() {
        int idx = m_comboItem->currentIndex();
        if (idx >= 0 && idx < GameEngine::instance().itemList().size()) {
            const Item &it = GameEngine::instance().itemList()[idx];
            if (it.isNone())
                m_itemDescLabel->setText("");
            else
                m_itemDescLabel->setText(QString("%1：%2").arg(it.displayName, it.description));
        }
    });

    // ── 技能选择 ──────────────────────────────
    auto *moveBox = new QGroupBox("技能（4 选）");
    auto *moveLayout = new QVBoxLayout(moveBox);
    for (int i = 0; i < 4; ++i) {
        auto *row = new QHBoxLayout();
        row->addWidget(new QLabel(QString("技能%1：").arg(i + 1)));
        m_moveSlots[i] = new QComboBox();
        m_moveSlots[i]->setMinimumWidth(180);
        row->addWidget(m_moveSlots[i]);
        row->addStretch();
        moveLayout->addLayout(row);
    }
    rightLayout->addWidget(moveBox);

    // 技能描述
    m_moveDescLabel = new QLabel("选择技能后此处显示效果说明");
    m_moveDescLabel->setStyleSheet(
        "font-size: 12px; color: #555; background: #FFFDE7;"
        "border: 1px solid #FFD54F; border-radius: 4px; padding: 6px;");
    m_moveDescLabel->setWordWrap(true);
    m_moveDescLabel->setMinimumHeight(36);
    rightLayout->addWidget(m_moveDescLabel);

    // ── 按钮 ──────────────────────────────────
    auto *btnLayout = new QHBoxLayout();
    m_btnConfirmSlot = new QPushButton("确认此槽位");
    m_btnConfirmSlot->setStyleSheet("font-size: 14px; padding: 8px 20px; background: #66BB6A; color: white; border-radius: 4px;");
    m_btnStartBattle = new QPushButton("开始对战！");
    m_btnStartBattle->setStyleSheet("font-size: 14px; padding: 8px 30px; background: #FF7043; color: white; border-radius: 4px;");
    m_btnStartBattle->setEnabled(false);
    m_btnReset = new QPushButton("重置全部");
    m_btnBack   = new QPushButton("返回菜单");
    btnLayout->addWidget(m_btnConfirmSlot);
    btnLayout->addWidget(m_btnStartBattle);
    btnLayout->addWidget(m_btnReset);
    btnLayout->addWidget(m_btnBack);
    btnLayout->addStretch();
    rightLayout->addLayout(btnLayout);

    mainLayout->addLayout(rightLayout);

    // ── 信号连接 ──────────────────────────────
    connect(m_pkmList, &QListWidget::currentRowChanged, this, &TeamEditPage::onPokemonSelected);
    connect(m_btnConfirmSlot, &QPushButton::clicked, this, &TeamEditPage::onConfirmSlot);
    connect(m_btnStartBattle, &QPushButton::clicked, this, &TeamEditPage::onStartBattle);
    connect(m_btnReset, &QPushButton::clicked, this, &TeamEditPage::onResetAll);
    connect(m_btnBack, &QPushButton::clicked, this, &TeamEditPage::backToMenu);
}

void TeamEditPage::refreshPokemonList(bool battleMode)
{
    m_battleMode = battleMode;
    m_pkmList->clear();
    m_comboPokemon->clear();

    // 清空旧的上局队伍数据
    GameEngine::instance().player().team.clear();
    GameEngine::instance().player().revealedIndices.clear();

    const auto &list = GameEngine::instance().pokemonList();
    for (const auto &p : list) {
        QString text = QString("%1 (%2/%3)")
                           .arg(p.displayName, p.type1, p.type2 == "None" ? "-" : p.type2);
        m_pkmList->addItem(text);
        m_comboPokemon->addItem(text);
    }
    // 道具列表（必须在 onPokemonSelected 之前填充）
    m_comboItem->clear();
    for (const auto &item : GameEngine::instance().itemList()) {
        m_comboItem->addItem(item.displayName);
    }

    // 主动选中第一个，触发配置重置（此时道具列表已填充，可以正确恢复预设）
    if (!list.isEmpty()) {
        m_pkmList->setCurrentRow(0);
        m_comboPokemon->setCurrentIndex(0);
        onPokemonSelected(0);
    }

    // 重置槽位（默认选中槽位0）
    m_currentSlot = 0;
    for (int i = 0; i < 3; ++i)
        m_selectedNames[i].clear();
    refreshSlotStyles();
    m_btnStartBattle->setEnabled(false);
}

void TeamEditPage::onPokemonSelected(int index)
{
    if (index < 0 || index >= GameEngine::instance().pokemonList().size()) return;
    const auto &pkm = GameEngine::instance().pokemonList()[index];
    m_comboPokemon->setCurrentIndex(index);

    // ── 精灵 GIF 预览（多路径搜索）──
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

    QMovie *oldMovie = m_spritePreview->movie();
    if (oldMovie) { oldMovie->stop(); m_spritePreview->setMovie(nullptr); }

    if (!gifPath.isEmpty()) {
        QMovie *movie = new QMovie(gifPath);
        movie->setScaledSize(QSize(96, 96));
        m_spritePreview->setMovie(movie);
        movie->start();
    } else if (!pngPath.isEmpty()) {
        m_spritePreview->setPixmap(QPixmap(pngPath).scaled(96, 96, Qt::KeepAspectRatio, Qt::SmoothTransformation));
    } else {
        m_spritePreview->setText("?");
    }

    // 先填充特性和技能下拉（必须在恢复预设之前）
    updateAbilityCombo(pkm);
    updateMoveCombos(pkm);

    // 尝试加载该精灵的上次配置
    int natIdx = 0, abIdx = 0, itemIdx = 0;
    EffortValues savedEVs = {};
    QStringList savedMoves;
    QString savedNickname;
    bool hasPreset = GameEngine::instance().loadPreset(
        pkm.name, natIdx, savedEVs, abIdx, itemIdx, savedMoves, savedNickname);

    // 应用预设或默认值
    m_comboNature->setCurrentIndex(hasPreset ? natIdx : 0);
    m_comboItem->setCurrentIndex(hasPreset ? itemIdx : 0);
    m_comboAbility->setCurrentIndex(hasPreset ? qMin(abIdx, pkm.abilities.size() - 1) : 0);
    m_evHP->setValue(hasPreset ? savedEVs.hp : 0);
    m_evAtk->setValue(hasPreset ? savedEVs.atk : 0);
    m_evDef->setValue(hasPreset ? savedEVs.def : 0);
    m_evSpA->setValue(hasPreset ? savedEVs.spa : 0);
    m_evSpD->setValue(hasPreset ? savedEVs.spd : 0);
    m_evSpe->setValue(hasPreset ? savedEVs.spe : 0);
    m_nicknameEdit->setText(hasPreset ? savedNickname : "");
    m_moveDescLabel->setText("选择技能后此处显示效果说明");

    // 恢复技能选择（此时 combo 已经填好了）
    if (hasPreset) {
        for (int i = 0; i < 4; ++i) {
            int idx = m_moveSlots[i]->findData(savedMoves.value(i));
            if (idx >= 0) m_moveSlots[i]->setCurrentIndex(idx);
        }
    }

    // 显示种族值
    m_labelBaseStats->setText(
        QString("种族值 — HP:%1 攻:%2 防:%3 特攻:%4 特防:%5 速度:%6 | 属性：%7/%8")
            .arg(pkm.baseHP).arg(pkm.baseAtk).arg(pkm.baseDef)
            .arg(pkm.baseSpA).arg(pkm.baseSpD).arg(pkm.baseSpe)
            .arg(pkm.type1, pkm.type2));
}

void TeamEditPage::updateAbilityCombo(const Pokemon &pkm)
{
    m_comboAbility->clear();
    for (int i = 0; i < pkm.abilities.size(); ++i) {
        QString text = pkm.abilities[i].display;
        if (pkm.abilities[i].isHidden) text += " (梦特)";
        text += " — " + pkm.abilities[i].description;
        m_comboAbility->addItem(text);
    }
}

void TeamEditPage::updateMoveCombos(const Pokemon &pkm)
{
    // 技能效果 → 描述映射
    static const QMap<QString, QString> effectDesc = {
        {"none", "无追加效果"},
        {"burn", "概率使对手烧伤"},
        {"paralyze", "概率使对手麻痹"},
        {"freeze", "概率使对手冰冻"},
        {"poison", "概率使对手中毒"},
        {"flinch", "概率使对手畏缩"},
        {"recoil", "自身受到反作用伤害"},
        {"drain", "吸取对手HP回复自身"},
        {"crit_boost", "容易击中要害"},
        {"def_down", "概率降低对手防御"},
        {"spdef_down", "概率降低对手特防"},
        {"spa_down", "概率降低对手特攻"},
        {"atk_down", "概率降低对手攻击"},
        {"atk_up", "概率提升自身攻击"},
        {"atk_up2", "大幅提升自身攻击"},
        {"spa_up2", "大幅提升自身特攻"},
        {"atkspe_up", "提升自身攻击和速度"},
        {"spasdef_up", "提升自身特攻和特防"},
        {"atkdef_up", "提升自身攻击和防御"},
        {"quiver_dance", "提升特攻、特防和速度"},
        {"def_up", "概率提升自身防御"},
        {"burn_target", "使对手陷入烧伤状态"},
        {"paralyze_target", "使对手陷入麻痹状态"},
        {"sleep_target", "使对手陷入睡眠状态"},
        {"toxic_target", "使对手陷入剧毒状态"},
        {"hex", "对手异常状态时威力翻倍"},
        {"charge", "第1回合蓄力，第2回合攻击"},
        {"phys_def", "以特攻计算伤害但攻击对方物防"},
        {"protect", "本回合免受任何攻击"},
        {"heal_half", "回复最大HP的一半"},
        {"heal_variable", "回复HP（晴天时更多）"},
        {"switch", "攻击后自身替换下场"},
        {"rain", "将天气变为雨天"},
        {"self_defsdef_down", "自身防御和特防降低"},
        {"self_spa_down2", "自身特攻大幅降低"},
        {"outrage", "连续攻击2-3回合后混乱"},
        {"sucker_punch", "对手使用攻击技能时先制攻击"},
        {"knock_off", "拍落对手携带的道具"},
        {"never_miss", "必定命中"},
        {"aurora_veil", "减弱受到的伤害"},
        {"stealth_rock", "对手换上精灵时受到伤害"},
        {"leech_seed", "每回合吸取对手HP"},
        {"spikes", "对手换上精灵时受到伤害"},
        {"toxic_spikes", "对手换上精灵时陷入中毒"},
        {"substitute", "制造替身抵挡伤害"},
        {"clear_hazards", "清除场地上的陷阱"},
        {"break_screen", "破坏光墙和反射壁"},
        {"swap_item", "与对手交换携带道具"},
    };

    for (int i = 0; i < 4; ++i) {
        m_moveSlots[i]->blockSignals(true);
        m_moveSlots[i]->clear();
        m_moveSlots[i]->addItem("(选择技能)", "");

        // 存储 effect 作为 userData
        for (const auto &mn : pkm.learnableMoves) {
            const MoveData *md = GameEngine::instance().findMove(mn);
            if (md) {
                QString label = QString("%1 [%2] PP:%3 威力:%4")
                    .arg(md->display, md->type)
                    .arg(md->maxPP)
                    .arg(md->category == MoveCategory::Status ? "-" : QString::number(md->power));
                m_moveSlots[i]->addItem(label, mn);  // 用技能名作 userData
            } else {
                m_moveSlots[i]->addItem(mn, mn);
            }
        }
        m_moveSlots[i]->blockSignals(false);

        // 选中技能时显示效果描述
        connect(m_moveSlots[i], QOverload<int>::of(&QComboBox::currentIndexChanged),
                this, [this]() {
            auto *combo = qobject_cast<QComboBox *>(sender());
            if (!combo) return;
            QString moveName = combo->currentData().toString();
            if (moveName.isEmpty()) {
                m_moveDescLabel->setText("选择技能后此处显示效果说明");
            } else {
                const MoveData *md = GameEngine::instance().findMove(moveName);
                if (md) {
                    QString desc = effectDesc.value(md->effect, md->effect);
                    QString chanceStr = md->effectChance > 0
                        ? QString(" (%1%)").arg(md->effectChance) : "";
                    QString cat = md->category == MoveCategory::Physical ? "物攻"
                                : md->category == MoveCategory::Special ? "特攻" : "变化";
                    m_moveDescLabel->setText(
                        QString("%1 | %2 | %3%4")
                            .arg(md->display, cat, desc, chanceStr));
                }
            }
        });
    }
}

void TeamEditPage::onConfirmSlot()
{
    if (m_currentSlot >= 3) return;

    int pkmIdx = m_comboPokemon->currentIndex();
    if (pkmIdx < 0) return;

    const auto &baseList = GameEngine::instance().pokemonList();
    if (pkmIdx >= baseList.size()) return;

    QString pkmName = baseList[pkmIdx].name;

    // 检查是否已在队伍其他槽位
    const auto &team = GameEngine::instance().player().team;
    for (int i = 0; i < team.size(); ++i) {
        if (i != m_currentSlot && team[i].name == pkmName) {
            QMessageBox::warning(this, "重复", "此宝可梦已选择！");
            return;
        }
    }

    // 检查技能选择（至少1个）
    bool hasMove = false;
    for (int i = 0; i < 4; ++i) {
        if (m_moveSlots[i]->currentIndex() > 0) { hasMove = true; break; }
    }
    if (!hasMove) {
        QMessageBox::warning(this, "技能未选", "请至少选择一个技能！");
        return;
    }

    // 检查是否有重复技能
    QStringList selectedMoves;
    for (int i = 0; i < 4; ++i) {
        QString moveName = m_moveSlots[i]->currentData().toString();
        if (!moveName.isEmpty()) {
            if (selectedMoves.contains(moveName)) {
                QMessageBox::warning(this, "技能重复",
                    QString("技能「%1」已被选择，不能重复！")
                        .arg(GameEngine::instance().findMove(moveName)->display));
                return;
            }
            selectedMoves.append(moveName);
        }
    }

    // 保存到玩家队伍
    m_selectedNames[m_currentSlot] = pkmName;

    // 构建 Pokemon
    Pokemon pkm = baseList[pkmIdx];
    pkm.nature = NATURES[m_comboNature->currentIndex()];
    pkm.evs.hp  = m_evHP->value();
    pkm.evs.atk = m_evAtk->value();
    pkm.evs.def = m_evDef->value();
    pkm.evs.spa = m_evSpA->value();
    pkm.evs.spd = m_evSpD->value();
    pkm.evs.spe = m_evSpe->value();
    pkm.abilityIndex = m_comboAbility->currentIndex();
    pkm.heldItemIndex = m_comboItem->currentIndex();
    pkm.nickname = m_nicknameEdit->text().trimmed();
    if (pkm.nickname.length() > 10) pkm.nickname = pkm.nickname.left(10);

    for (int i = 0; i < 4; ++i) {
        QString moveName = m_moveSlots[i]->currentData().toString();
        if (!moveName.isEmpty()) {
            pkm.moves[i].moveName = moveName;
            const MoveData *md = GameEngine::instance().findMove(moveName);
            pkm.moves[i].currentPP = md ? md->maxPP : 10;
        } else {
            pkm.moves[i].moveName.clear();
            pkm.moves[i].currentPP = 0;
        }
    }

    pkm.recalcStats();
    pkm.currentHP = pkm.maxHP;

    // 保存为预设，下次自动恢复
    GameEngine::instance().savePreset(pkm);

    // 添加到玩家队伍的正确槽位
    Player &player = GameEngine::instance().player();
    while (player.team.size() <= m_currentSlot)
        player.team.append(Pokemon());  // 占位
    player.team[m_currentSlot] = pkm;

    // 刷新槽位样式
    refreshSlotStyles();

    // 3个槽位都填满才能开始对战
    m_btnStartBattle->setEnabled(player.team.size() >= 3);
    if (player.team.size() >= 3 && !m_battleMode)
        emit backToMenu();

    // 重置努力值
    for (auto *sp : {m_evHP, m_evAtk, m_evDef, m_evSpA, m_evSpD, m_evSpe})
        sp->setValue(0);
    m_moveDescLabel->setText("选择技能后此处显示效果说明");
}

void TeamEditPage::onResetAll()
{
    m_currentSlot = 0;
    for (int i = 0; i < 3; ++i)
        m_selectedNames[i].clear();
    GameEngine::instance().player().team.clear();
    m_btnStartBattle->setEnabled(false);
    refreshSlotStyles();
    refreshPokemonList();
}

void TeamEditPage::onStartBattle()
{
    if (GameEngine::instance().player().team.size() < 3) {
        QMessageBox::warning(this, "队伍不完整", "请选择3只宝可梦！");
        return;
    }
    emit teamReady();
}

void TeamEditPage::refreshSlotStyles()
{
    Player &player = GameEngine::instance().player();
    for (int i = 0; i < 3; ++i) {
        bool filled = i < player.team.size() && !player.team[i].name.isEmpty();
        bool editing = (i == m_currentSlot);

        QString border, bg, text;
        if (editing) {
            border = "2px solid #42A5F5"; bg = "#BBDEFB";  // 蓝色：正在编辑
        } else if (filled) {
            border = "2px solid #66BB6A"; bg = "#E8F5E9";  // 绿色：已确认
        } else {
            border = "2px dashed #BDBDBD"; bg = "#FAFAFA"; // 灰色虚线：空槽位
        }

        if (filled) {
            text = QString("槽位 %1：%2").arg(i + 1).arg(player.team[i].shownName());
        } else {
            text = QString("槽位 %1：空").arg(i + 1);
        }

        m_slotBtns[i]->setText(text);
        m_slotBtns[i]->setStyleSheet(
            QString("QPushButton { font-size: 12px; padding: 8px; border: %1;"
                    "border-radius: 4px; background: %2; text-align: left; }"
                    "QPushButton:hover { border-color: #42A5F5; }")
                .arg(border, bg));
    }
}

void TeamEditPage::editSlot(int slotIndex)
{
    if (slotIndex < 0 || slotIndex >= 3) return;
    Player &player = GameEngine::instance().player();
    m_currentSlot = slotIndex;

    // 刷新所有槽位样式
    refreshSlotStyles();

    // 空槽位：重置表单
    if (slotIndex >= player.team.size() || player.team[slotIndex].name.isEmpty()) {
        onPokemonSelected(0);
        return;
    }

    const Pokemon &pkm = player.team[slotIndex];

    // 选中对应的宝可梦
    int pkmIdx = -1;
    const auto &list = GameEngine::instance().pokemonList();
    for (int i = 0; i < list.size(); ++i) {
        if (list[i].name == pkm.name) { pkmIdx = i; break; }
    }
    if (pkmIdx < 0) return;

    m_pkmList->setCurrentRow(pkmIdx);
    m_comboPokemon->setCurrentIndex(pkmIdx);
    onPokemonSelected(pkmIdx);

    // 覆盖预设值为已确认的面板
    m_comboNature->setCurrentIndex(pkm.nature.index());
    m_comboItem->setCurrentIndex(pkm.heldItemIndex);
    m_comboAbility->setCurrentIndex(pkm.abilityIndex);
    m_evHP->setValue(pkm.evs.hp);
    m_evAtk->setValue(pkm.evs.atk);
    m_evDef->setValue(pkm.evs.def);
    m_evSpA->setValue(pkm.evs.spa);
    m_evSpD->setValue(pkm.evs.spd);
    m_evSpe->setValue(pkm.evs.spe);
    m_nicknameEdit->setText(pkm.nickname);
    for (int i = 0; i < 4; ++i) {
        int idx = m_moveSlots[i]->findData(pkm.moves[i].moveName);
        if (idx >= 0) m_moveSlots[i]->setCurrentIndex(idx);
    }

    // 高亮当前编辑的槽位
    for (int i = 0; i < 3; ++i) {
        if (i < player.team.size() && !player.team[i].name.isEmpty()) {
            m_slotBtns[i]->setStyleSheet(
                QString("QPushButton { font-size: 12px; padding: 8px; border: 2px solid %1;"
                        "border-radius: 4px; background: %2; text-align: left; }")
                    .arg(i == slotIndex ? "#42A5F5" : "#66BB6A")
                    .arg(i == slotIndex ? "#BBDEFB" : "#E8F5E9"));
        }
    }
}

void TeamEditPage::updateEVRemaining()
{
    int total = m_evHP->value() + m_evAtk->value() + m_evDef->value()
              + m_evSpA->value() + m_evSpD->value() + m_evSpe->value();
    int rem = EV_TOTAL_MAX - total;
    m_evRemLabel->setText(QString("已分配：%1 / 510   剩余：%2").arg(total).arg(rem));
    if (rem < 0) m_evRemLabel->setStyleSheet("color: red; font-weight: bold;");
    else m_evRemLabel->setStyleSheet("");

    // 超出时限制
    if (total > EV_TOTAL_MAX) {
        sender()->blockSignals(true);
        auto *sp = qobject_cast<QSpinBox *>(sender());
        if (sp) sp->setValue(sp->value() - 1);
        sender()->blockSignals(false);
    }
}
