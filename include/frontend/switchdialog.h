#ifndef SWITCHDIALOG_H
#define SWITCHDIALOG_H

#include <QDialog>
#include <QVector>
#include "backend/pokemon.h"

class QPushButton;
class QLabel;

/**
 * @brief 换宠选择弹窗 —— 显示场下宝可梦供玩家选择切换
 *
 * 展示可替换上场的宝可梦（名称/HP/属性/状态），
 * 玩家选择一只并确认，或取消返回。
 */
class SwitchDialog : public QDialog {
    Q_OBJECT

public:
    /**
     * @param pokemons  所有3只宝可梦
     * @param activeIdx 当前场上宝可梦的索引（此只不会显示）
     * @param parent    父窗口
     */
    SwitchDialog(const QVector<Pokemon> &pokemons, int activeIdx,
                 QWidget *parent = nullptr, bool forced = false);

    /** 返回选中的宝可梦索引，-1 表示取消 */
    int selectedIndex() const { return m_selected; }

private slots:
    void onSelect(int index);
    void onConfirm();
    void onCancel();

private:
    QVector<Pokemon> m_pokemons;
    int m_activeIdx;
    int m_selected = -1;

    QPushButton *m_slotBtns[3];
    QLabel *m_slotLabels[3];
    QPushButton *m_btnConfirm;
    QPushButton *m_btnCancel;

    void refreshSlots();
};

#endif // SWITCHDIALOG_H
