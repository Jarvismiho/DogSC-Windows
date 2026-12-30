// EditorShortcuts.swift equivalents. Actions, aliases and displayed hints share one table.
#include "AppSettingsController.h"
#include <QKeySequence>

namespace dogsc {
namespace {
struct Command {
    QString id, title;
    QStringList keys;
};
struct Group {
    QString title;
    QList<Command> items;
};
const QList<Group> groups = {
    {"剪辑", {
        {"split", "在播放头切分", {"S"}},
        {"marker", "在播放头添加或移除标记", {}},
        {"remove", "删除当前选中项", {"D", "Del", "Backspace"}},
        {"trimBefore", "修剪播放头之前的部分", {"Q"}},
        {"trimAfter", "修剪播放头之后的部分", {"W"}},
        {"select", "选择工具", {"A"}},
        {"blade", "切割主片段", {"B"}},
        {"hand", "平移时间线", {"H"}},
        {"snap", "切换吸附", {"N"}},
        {"fit", "显示完整时间线", {"F"}},
    }},
    {"播放与浏览", {
        {"play", "播放或暂停", {"Space"}},
        {"focus", "专注预览", {"Ctrl+Shift+F"}},
        {"previousFrame", "后退 1 帧", {"Left"}},
        {"nextFrame", "前进 1 帧", {"Right"}},
        {"backFive", "后退 5 帧", {"Shift+Left"}},
        {"forwardFive", "前进 5 帧", {"Shift+Right"}},
        {"previousCut", "上一个剪辑点", {"Up"}},
        {"nextCut", "下一个剪辑点", {"Down"}},
    }},
    {"复制与导出", {
        {"duplicate", "在所选效果后制作副本", {"Ctrl+D"}},
        {"copy", "复制效果或主片段属性", {"Ctrl+C"}},
        {"cut", "剪切所选效果", {"Ctrl+X"}},
        {"paste", "粘贴片段或图片", {"Ctrl+V"}},
        {"pasteAttributes", "选择要粘贴的属性", {"Ctrl+Shift+V", "Ctrl+Alt+V"}},
        {"exportSelection", "导出所选主片段", {"Alt+X"}},
    }},
    {"项目与窗口", {
        {"undo", "撤销", {"Ctrl+Z"}},
        {"redo", "重做", {"Ctrl+Y", "Ctrl+Shift+Z"}},
        {"open", "打开项目", {"Ctrl+O"}},
        {"exportVideo", "打开导出面板", {"Ctrl+E"}},
        {"shortcuts", "打开快捷键设置", {"Ctrl+/"}},
    }},
};
const QString storageKey = QStringLiteral("editor/shortcuts.v1");

QString change(AppPreferences &prefs, const QString &id, const QString &key) {
    auto overrides = prefs.value(storageKey).toMap();
    const Command *target = nullptr;
    for (const auto &group : groups)
        for (const auto &item : group.items)
            if (item.id == id)
                target = &item;
    if (!target)
        return QStringLiteral("未知操作");
    const bool reset = key.isEmpty() || key == target->keys.value(0);
    const QStringList proposed = reset ? target->keys : QStringList{key};
    for (const auto &group : groups) {
        for (const auto &item : group.items) {
            if (item.id == id)
                continue;
            const auto active = overrides.value(item.id, item.keys).toStringList();
            for (const auto &candidate : proposed)
                if (active.contains(candidate))
                    return QStringLiteral("%1 已用于“%2”").arg(candidate, item.title);
        }
    }
    if (reset)
        overrides.remove(id);
    else
        overrides.insert(id, proposed);
    prefs.setValue(storageKey, overrides);
    return {};
}
} // namespace

QVariantMap AppSettingsController::shortcutBindings() const {
    auto map = m_preferences->value(storageKey).toMap();
    for (const auto &group : groups)
        for (const auto &item : group.items)
            if (!map.contains(item.id))
                map.insert(item.id, item.keys);
    return map;
}

QVariantList AppSettingsController::shortcutGroups() const {
    const auto bindings = shortcutBindings();
    QVariantList result;
    for (const auto &group : groups) {
        QVariantList items;
        for (const auto &item : group.items) {
            const auto keys = bindings.value(item.id).toStringList();
            items.append(QVariantMap{{"id", item.id}, {"action", item.title},
                                     {"keys", keys.isEmpty() ? QStringLiteral("未设置") : keys.join(" / ")},
                                     {"custom", keys != item.keys}});
        }
        result.append(QVariantMap{{"title", group.title}, {"items", items}});
    }
    return result;
}

QString AppSettingsController::assignShortcut(const QString &action, int key, int modifiers) {
    if (key <= 0 || key == Qt::Key_unknown || key == Qt::Key_Escape ||
        (key >= Qt::Key_Shift && key <= Qt::Key_ScrollLock) ||
        (modifiers & Qt::MetaModifier))
        return QStringLiteral("请使用字母、数字、方向键或功能键");
    const auto mods = Qt::KeyboardModifiers(modifiers) &
                      (Qt::ControlModifier | Qt::ShiftModifier | Qt::AltModifier);
    const QKeySequence seq(QKeyCombination(mods, Qt::Key(key)));
    const auto text = seq.toString(QKeySequence::PortableText);
    if (text.isEmpty() || text == "Alt+F4" || text == "Alt+Tab" || text == "Ctrl+Alt+M" ||
        QKeySequence::fromString(text, QKeySequence::PortableText) != seq)
        return QStringLiteral("此组合键无法使用，请换一个");
    const auto error = change(*m_preferences, action, text);
    if (error.isEmpty())
        emit shortcutsChanged();
    return error;
}

QString AppSettingsController::resetShortcut(const QString &action) {
    const auto error = change(*m_preferences, action, {});
    if (error.isEmpty())
        emit shortcutsChanged();
    return error;
}

void AppSettingsController::resetAllShortcuts() {
    m_preferences->setValue(storageKey, QVariantMap{});
    emit shortcutsChanged();
}
} // namespace dogsc
