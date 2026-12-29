/// @file ShortcutManager.h

#pragma once

#include <QHash>
#include <QKeySequence>
#include <QObject>
#include <QStringList>

#include "QGCToolbox.h"
#include "QGCLoggingCategory.h"

Q_DECLARE_LOGGING_CATEGORY(ShortcutManagerLog)

class QGCApplication;

class ShortcutManager : public QGCTool {
    Q_OBJECT

public:
    ShortcutManager(QGCApplication* app, QGCToolbox* toolbox);
    ~ShortcutManager() override;

    void setToolbox(QGCToolbox* toolbox) override;

    /// Register a shortcut.
    /// @param id          unique id, emitted back via shortcutActivated()
    /// @param sequences   list of key sequences, e.g. ["Num+4", "Num+Left"]
    /// @param allowRepeat if true, holding the key fires shortcutActivated()
    ///                    repeatedly (useful for continuous rotation).
    Q_INVOKABLE void registerShortcut(const QString& id, const QStringList& sequences, bool allowRepeat = false);

    Q_INVOKABLE void unregisterShortcut(const QString& id);
    Q_INVOKABLE void unregisterPrefix(const QString& prefix); // e.g. "flyview."
    Q_INVOKABLE void clearAllShortcuts();
    Q_INVOKABLE QStringList registeredIds() const;

signals:
    void shortcutActivated(const QString& id);

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    bool isTextInputFocused() const;
    static bool isPureModifier(int key);

    struct ShortcutEntry {
        QList<QKeySequence> sequences;
        bool allowRepeat = false;
    };

    QHash<QString, ShortcutEntry> _shortcuts;
};
