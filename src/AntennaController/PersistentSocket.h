#ifndef PERSISTENTSOCKET_H
#define PERSISTENTSOCKET_H

#include <QByteArray>
#include <QWebSocket>
#include <QTimer>

class PersistentSocket : public QObject {
    Q_OBJECT
    using QObject::connect;

public:
    explicit PersistentSocket(QObject* parent = nullptr);

    void connect(const QUrl& url);
    void disconnect();
    bool isConnected() const;

    void setCredentials(const QString& user, const QString& password);
    void setAuthHeader(const QByteArray& headerValue);

    void setRetries(quint32 count);
    void setRetryDelay(quint32 ms);

    void setConnectionWatchdogInterval(quint32 ms);

signals:
    void connected();
    void disconnected();
    void error(QAbstractSocket::SocketError error);
    void textMessageReceived(const QString& message);
    void retrying(quint32 attempt, quint32 maxAttempts);

private slots:
    void _doConnect();
    void _scheduleRetry();
    void _onStateChanged(QAbstractSocket::SocketState state);
    void _onError(QAbstractSocket::SocketError error);
    void _onWatchdogTimeout();

private:
    QWebSocket _socket;
    QUrl       _url;
    QByteArray _authHeader;

    quint32 _retries         = 0;
    quint32 _retriesMax      = 3;
    quint32 _retryDelayMs    = 1000;
    quint32 _watchdogMs      = 5000;

    QTimer _retryTimer;
    QTimer _watchdogTimer;

    bool _intentionalDisconnect = false;
    bool _wasConnected          = false;
};


#endif // PERSISTENTSOCKET_H