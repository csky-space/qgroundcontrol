#include "PersistentSocket.h"

PersistentSocket::PersistentSocket(QObject* parent)
    : QObject(parent)
{
    _retryTimer.setSingleShot(true);
    _watchdogTimer.setSingleShot(true);

    connect(&_retryTimer, &QTimer::timeout, this, &PersistentSocket::_doConnect);
    connect(&_watchdogTimer, &QTimer::timeout, this, &PersistentSocket::_onWatchdogTimeout);

    connect(&_socket, &QWebSocket::stateChanged, this, &PersistentSocket::_onStateChanged);
    connect(&_socket, QOverload<QAbstractSocket::SocketError>::of(&QWebSocket::error), this, &PersistentSocket::_onError);
    connect(&_socket, &QWebSocket::textMessageReceived, this, &PersistentSocket::textMessageReceived);
}

void PersistentSocket::connect(const QUrl& url) {
    _url = url;
    _retries = 0;
    _intentionalDisconnect = false;
    _retryTimer.stop();
    _watchdogTimer.stop();

    if (_socket.state() != QAbstractSocket::UnconnectedState) {
        _intentionalDisconnect = true;
        _socket.abort();
        _intentionalDisconnect = false;
    }

    _doConnect();
}

void PersistentSocket::disconnect() {
    _intentionalDisconnect = true;
    _retryTimer.stop();
    _watchdogTimer.stop();
    _socket.close();
}

bool PersistentSocket::isConnected() const {
    return _socket.state() == QAbstractSocket::ConnectedState;
}

void PersistentSocket::setCredentials(const QString& user, const QString& password) {
    const QByteArray raw = (user + QStringLiteral(":") + password).toUtf8();
    _authHeader = "Basic " + raw.toBase64();
}

void PersistentSocket::setAuthHeader(const QByteArray& headerValue) {
    _authHeader = headerValue;
}

void PersistentSocket::setRetries(quint32 count) {
    _retriesMax = count;
    _retries = 0;
}

void PersistentSocket::setRetryDelay(quint32 ms) {
    _retryDelayMs = ms;
}

void PersistentSocket::setConnectionWatchdogInterval(quint32 ms) {
    _watchdogMs = ms;
}

void PersistentSocket::_doConnect() {
    if (!_url.isValid()) {
        return;
    }
    if (_socket.state() != QAbstractSocket::UnconnectedState) {
        return;
    }

    QNetworkRequest req(_url);
    if (!_authHeader.isEmpty()) {
        req.setRawHeader("Authorization", _authHeader);
    }

    if (_watchdogMs > 0) {
        _watchdogTimer.start(_watchdogMs);
    }

    _socket.open(req);

    if (_socket.state() == QAbstractSocket::UnconnectedState) {
        _watchdogTimer.stop();
        _scheduleRetry();
    }
}

void PersistentSocket::_scheduleRetry() {
    if (_intentionalDisconnect) {
        return;
    }
    if (_retryTimer.isActive()) {
        return;
    }
    if (_retries >= _retriesMax) {
        return;
    }

    _retries++;
    emit retrying(_retries, _retriesMax);

    _retryTimer.start(_retryDelayMs);
}

void PersistentSocket::_onStateChanged(QAbstractSocket::SocketState state) {
    if (state == QAbstractSocket::ConnectedState) {
        _retryTimer.stop();
        _watchdogTimer.stop();
        _retries = 0;
        _wasConnected = true;
        emit connected();
        return;
    }

    if (state == QAbstractSocket::UnconnectedState) {
        _watchdogTimer.stop();

        if (_wasConnected) {
            _wasConnected = false;
            emit disconnected();
        }

        if (_intentionalDisconnect) {
            return;
        }

        _scheduleRetry();
    }
}

void PersistentSocket::_onError(QAbstractSocket::SocketError err) {
    emit error(err);
    if (_socket.state() == QAbstractSocket::UnconnectedState) {
        _scheduleRetry();
    }
}

void PersistentSocket::_onWatchdogTimeout() {
    if (_socket.state() == QAbstractSocket::ConnectedState) {
        return;
    }

    _socket.abort();

    if (_socket.state() == QAbstractSocket::UnconnectedState) {
        _scheduleRetry();
    }
}
