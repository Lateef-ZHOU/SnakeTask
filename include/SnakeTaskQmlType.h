#pragma once
#include <QtQml/qqml.h>
#include <QtQml/qqmlregistration.h>
#include "SnakeTask.h"

QML_DECLARE_TYPEINFO(SnakeTask, QML_HAS_ATTACHED_PROPERTIES)

struct SnakeTaskQmlType
{
    Q_GADGET
    QML_FOREIGN(SnakeTask)
    QML_NAMED_ELEMENT(SnakeTask)
    QML_ATTACHED(SnakeTask)
    QML_UNCREATABLE("由对应 QML 官邸创建和拥有")
};

static_assert(ValueObject<SnakeTaskQmlType>);
