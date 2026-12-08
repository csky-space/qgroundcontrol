#ifndef DIALOGCONTROLLER_H
#define DIALOGCONTROLLER_H

#include <QLoggingCategory>
#include <QObject>
#include <QVariant>
#include <QQmlEngine>
#include <QSettings>
#include <QMutex>
#include <QQueue>
#include <QString>

#include <functional>

#include "QGCToolbox.h"

class DialogController : public QGCTool {
    Q_OBJECT
public:
    using Callback = std::function<void()>;

    explicit DialogController(QGCApplication *app, QGCToolbox *toolbox);

    void setToolbox(QGCToolbox *toolbox);

    void requestUserConfirmation(const QString& title,
                                 const QString& message,
                                 Callback onAccepted = nullptr,
                                 Callback onRejected = nullptr);

    Q_INVOKABLE void onConfirmationAccepted();
    Q_INVOKABLE void onConfirmationRejected();

signals:
    void showConfirmationPopup(const QString& title, const QString& message);

private:
    struct PendingDialog {
        QString title;
        QString message;
        Callback onAccepted;
        Callback onRejected;
    };

    void _showNextDialog();

    QMutex _mutex;
    QQueue<PendingDialog> _dialogQueue;
    bool _dialogActive = false;
};

#endif // QIALOGCONTROLLER_H
