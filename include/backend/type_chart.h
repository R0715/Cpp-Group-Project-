#ifndef TYPE_CHART_H
#define TYPE_CHART_H

#include <QString>
#include <QMap>
#include <QVector>
#include <QJsonObject>
#include <QJsonArray>

/**
 * @brief 属性克制表 —— 管理18种属性之间的克制关系
 *
 * 从 resources/type_chart.json 加载 18×18 克制矩阵。
 * 提供 getMultiplier() 查询 攻击属性→防御属性的倍率。
 *
 * 倍率含义：2.0=克制, 0.5=抵抗, 0.0=免疫, 1.0=正常
 * 双属性宝可梦：倍率相乘（如 火→草/虫 = 2.0×2.0 = 4.0）
 */
class TypeChart {
public:
    TypeChart() = default;

    /** 从 JSON 数据加载属性克制表 */
    bool loadFromJson(const QJsonObject &json);

    /**
     * @brief 查询攻击属性对防御属性的克制倍率
     * @param atkType  攻击方招式属性（如 "Fire"）
     * @param defType  防御方宝可梦属性（如 "Grass"）
     * @return 倍率：0.0 / 0.25 / 0.5 / 1.0 / 2.0 / 4.0
     */
    double getMultiplier(const QString &atkType, const QString &defType) const;

    /**
     * @brief 查询攻击属性对双属性宝可梦的综合倍率
     * @param atkType  攻击方招式属性
     * @param defType1 防御方属性1
     * @param defType2 防御方属性2（若为 "None" 则只算单属性）
     * @return 综合倍率
     */
    double getMultiplier(const QString &atkType, const QString &defType1,
                         const QString &defType2) const;

    /** 获取所有属性名列表 */
    const QStringList &types() const { return m_types; }

private:
    QStringList m_types;                        // 属性名列表（18个）
    QMap<QString, QMap<QString, double>> m_chart; // 克制矩阵
};

#endif // TYPE_CHART_H
