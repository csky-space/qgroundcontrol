#include "DialogController.h"

#include <QMetaObject>
#include <QMutexLocker>
#include <QQmlEngine>

DialogController::DialogController(QGCApplication *app, QGCToolbox *toolbox)
    : QGCTool(app, toolbox) {}

void DialogController::setToolbox(QGCToolbox *toolbox) {
    QGCTool::setToolbox(toolbox);
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
    qmlRegisterUncreatableType<DialogController>("QGroundControl.dialogController", 1, 0, "DialogController", "Reference only");
}

void DialogController::requestUserConfirmation(const QString& title, const QString& message, Callback onAccepted, Callback onRejected) {
    {
        QMutexLocker locker(&_mutex);
        _dialogQueue.enqueue({title, message, std::move(onAccepted), std::move(onRejected)});
        if (_dialogActive) {
            return;
        }
        _dialogActive = true;
    }
    QMetaObject::invokeMethod(this, &DialogController::_showNextDialog, Qt::QueuedConnection);
}

void DialogController::onConfirmationAccepted() {
    Callback cb;
    bool hasMore = false;

    {
        QMutexLocker locker(&_mutex);
        if (!_dialogQueue.isEmpty()) {
            cb = std::move(_dialogQueue.dequeue().onAccepted);
        }
        hasMore = !_dialogQueue.isEmpty();
        _dialogActive = hasMore;
    }

    if (cb) {
        cb();
    }
    if (hasMore) {
        QMetaObject::invokeMethod(this, &DialogController::_showNextDialog, Qt::QueuedConnection);
    }
}

void DialogController::onConfirmationRejected() {
    Callback cb;
    bool hasMore = false;

    {
        QMutexLocker locker(&_mutex);
        if (!_dialogQueue.isEmpty()) {
            cb = std::move(_dialogQueue.dequeue().onRejected);
        }
        hasMore = !_dialogQueue.isEmpty();
        _dialogActive = hasMore;
    }

    if (cb) {
        cb();
    }
    if (hasMore) {
        QMetaObject::invokeMethod(this, &DialogController::_showNextDialog, Qt::QueuedConnection);
    }
}

void DialogController::_showNextDialog() {
    QString title;
    QString message;

    {
        QMutexLocker locker(&_mutex);
        if (_dialogQueue.isEmpty()) {
            _dialogActive = false;
            return;
        }
        title = _dialogQueue.head().title;
        message = _dialogQueue.head().message;
    }

    emit showConfirmationPopup(title, message);
}
