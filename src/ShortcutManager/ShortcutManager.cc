#include "ShortcutManager.h"

#include <QGuiApplication>
#include <QKeyEvent>
#include <QQuickItem>
#include <QQuickWindow>
#include <QWindow>

#include "QGCApplication.h"

QGC_LOGGING_CATEGORY(ShortcutManagerLog, "ShortcutManagerLog")

ShortcutManager::ShortcutManager(QGCApplication* app, QGCToolbox* toolbox)
    : QGCTool(app, toolbox)
{
}

ShortcutManager::~ShortcutManager()
{
    if (qApp) {
        qApp->removeEventFilter(this);
    }
}

void ShortcutManager::setToolbox(QGCToolbox* toolbox)
{
    QGCTool::setToolbox(toolbox);
    qApp->installEventFilter(this);
    qCDebug(ShortcutManagerLog) << "Installed application-level key filter";
}

void ShortcutManager::registerShortcut(const QString& id,
                                       const QStringList& sequences,
                                       bool allowRepeat)
{
    ShortcutEntry entry;
    entry.allowRepeat = allowRepeat;

    for (const QString& seqStr : sequences) {
        // QKeySequence default parser uses PortableText ("Num+4", "Ctrl+N", ...)
        const QKeySequence seq(seqStr);
        if (seq.isEmpty()) {
            qCWarning(ShortcutManagerLog) << "Failed to parse sequence:" << seqStr;
            continue;
        }
        entry.sequences.append(seq);
    }

    if (entry.sequences.isEmpty()) {
        qCWarning(ShortcutManagerLog) << "No valid sequences for shortcut:" << id;
        return;
    }

    _shortcuts.insert(id, entry);
    qCDebug(ShortcutManagerLog) << "Registered shortcut" << id
                                << "seqs:" << sequences
                                << "repeat:" << allowRepeat;
}

void ShortcutManager::unregisterShortcut(const QString& id)
{
    if (_shortcuts.remove(id) > 0) {
        qCDebug(ShortcutManagerLog) << "Unregistered shortcut:" << id;
    }
}

void ShortcutManager::unregisterPrefix(const QString& prefix)
{
    for (auto it = _shortcuts.begin(); it != _shortcuts.end(); ) {
        if (it.key().startsWith(prefix)) {
            qCDebug(ShortcutManagerLog) << "Unregistered shortcut (prefix):" << it.key();
            it = _shortcuts.erase(it);
        } else {
            ++it;
        }
    }
}

void ShortcutManager::clearAllShortcuts()
{
    _shortcuts.clear();
    qCDebug(ShortcutManagerLog) << "Cleared all shortcuts";
}

QStringList ShortcutManager::registeredIds() const
{
    return _shortcuts.keys();
}

bool ShortcutManager::isPureModifier(int key)
{
    switch (key) {
    case Qt::Key_Shift:
    case Qt::Key_Control:
    case Qt::Key_Alt:
    case Qt::Key_Meta:
    case Qt::Key_AltGr:
        return true;
    default:
        return false;
    }
}

bool ShortcutManager::isTextInputFocused() const
{
    QWindow* activeWindow = QGuiApplication::focusWindow();
    if (!activeWindow) {
        return false;
    }

    QQuickWindow* quickWindow = qobject_cast<QQuickWindow*>(activeWindow);
    if (!quickWindow) {
        return true;
    }

    QQuickItem* focusItem = quickWindow->activeFocusItem();
    if (!focusItem) {
        return false;
    }

    const QString className = QString::fromLatin1(focusItem->metaObject()->className());
    if (className.contains(QStringLiteral("TextInput"))  ||
        className.contains(QStringLiteral("TextField"))  ||
        className.contains(QStringLiteral("TextEdit"))   ||
        className.contains(QStringLiteral("TextArea"))   ||
        className.contains(QStringLiteral("SpinBox"))) {
        return true;
    }

    return focusItem->inputMethodQuery(Qt::ImEnabled).toBool();
}

bool ShortcutManager::eventFilter(QObject* watched, QEvent* event)
{
    if (event->type() != QEvent::KeyPress) {
        return QGCTool::eventFilter(watched, event);
    }

    // 1) Never steal keys when a text input is focused
    if (isTextInputFocused()) {
        return QGCTool::eventFilter(watched, event);
    }

    QKeyEvent* keyEvent = static_cast<QKeyEvent*>(event);

    if (isPureModifier(keyEvent->key())) {
        return QGCTool::eventFilter(watched, event);
    }

    const bool isAutoRepeat = keyEvent->isAutoRepeat();

    const QKeySequence eventSequence(keyEvent->key() | int(keyEvent->modifiers()));
    if (eventSequence.isEmpty()) {
        return QGCTool::eventFilter(watched, event);
    }

    for (auto it = _shortcuts.constBegin(); it != _shortcuts.constEnd(); ++it) {
        if (isAutoRepeat && !it.value().allowRepeat) {
            continue;
        }
        for (const QKeySequence& seq : it.value().sequences) {
            if (seq == eventSequence) {
                qCDebug(ShortcutManagerLog) << "Shortcut activated:" << it.key();
                emit shortcutActivated(it.key());
                return true;
            }
        }
    }

    return QGCTool::eventFilter(watched, event);
}
