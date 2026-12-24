#include "backend/type_chart.h"
#include <QFile>
#include <QJsonDocument>

bool TypeChart::loadFromJson(const QJsonObject &json)
{
    // 解析属性列表
    QJsonArray typeArr = json["types"].toArray();
    m_types.clear();
    for (const auto &t : typeArr)
        m_types.append(t.toString());

    // 解析克制矩阵
    QJsonArray chartArr = json["chart"].toArray();
    if (chartArr.size() != m_types.size())
        return false;

    m_chart.clear();
    for (int i = 0; i < chartArr.size(); ++i) {
        QJsonArray row = chartArr[i].toArray();
        QMap<QString, double> rowMap;
        for (int j = 0; j < row.size() && j < m_types.size(); ++j)
            rowMap[m_types[j]] = row[j].toDouble();
        m_chart[m_types[i]] = rowMap;
    }

    return true;
}

double TypeChart::getMultiplier(const QString &atkType, const QString &defType) const
{
    if (!m_chart.contains(atkType) || !m_chart[atkType].contains(defType))
        return 1.0;
    return m_chart[atkType][defType];
}

double TypeChart::getMultiplier(const QString &atkType, const QString &defType1,
                                 const QString &defType2) const
{
    double mult = getMultiplier(atkType, defType1);
    if (defType2 != "None")
        mult *= getMultiplier(atkType, defType2);
    return mult;
}
