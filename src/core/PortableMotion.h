#pragma once
#include "ProjectTimeline.h"

namespace dogsc::PortableMotion {
// Keep the authored document intact. Per-clip fields only affect the rendered copy.
struct Field {
    QString name;
    QString kind;
    QString text;
};
QList<Field> editableFields(const QString &html, const QJsonObject &motion);
bool updateField(AnimationClip &clip, const QString &name, const QString &text);
QString applyFields(const QString &html, const QJsonObject &motion);
QString templateDocument(const AnimationClip &clip);
} // namespace dogsc::PortableMotion
