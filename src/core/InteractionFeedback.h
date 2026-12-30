#pragma once
#include "InteractionSound.h"

namespace dogsc {
// Procedural, non-musical feedback for portable builds without sample banks.
QVector<InteractionSoundBank::Take> synthesizeFeedback(const QString &key);
} // namespace dogsc
