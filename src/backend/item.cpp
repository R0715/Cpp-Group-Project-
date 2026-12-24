#include "backend/item.h"
#include <QJsonObject>

Item Item::fromJson(const QJsonObject &json)
{
    Item item;
    item.name        = json["name"].toString();
    item.displayName = json["display"].toString();
    item.effect      = json["effect"].toString();
    item.value       = json["value"].toDouble();
    item.description = json["description"].toString();
    return item;
}
