#ifndef C_ANTENNA_TELEMETRY_H
#define C_ANTENNA_TELEMETRY_H

#include <QObject>
#include <QByteArray>
#include <QTimer>
#include <QUrl>
#include <QMap>

#include "QGCLoggingCategory.h"

#include "PersistentSocket.h"
#include "TelemetryValue.h"

Q_DECLARE_LOGGING_CATEGORY(AntennaTelemetryLog)

class AntennaTelemetry : public QObject {
    Q_OBJECT

public:
    AntennaTelemetry(QObject* parent = nullptr);
    virtual ~AntennaTelemetry();

    Q_PROPERTY(QVariantList    telemetryValues   READ telemetryValues   NOTIFY telemetryValuesChanged)

    QVariantList telemetryValues () const { return _telemetryValues; }

signals:
    void telemetryValuesChanged();

private:
    PersistentSocket _telemetrySocket;
    QTimer _telemetrySocketWatchdog;
    static inline const qint32 _telemetrySocketWatchdogTimeout = 30000;

    QMap<QString, TelemetryValue*> _telemetryValuesMap;
    QVariantList _telemetryValues;

    void _createTelemetryEntry(const QString& name, const QString& units, quint32 precision);

    void _connectTelemetrySocket();
    void _handleTelemetryRx(const QJsonObject& data);
    void _handleTelemetryField(const QJsonObject& data, const QString& fieldName, const QString& telemName);
    void _handleConfigChanged(const QJsonObject& data);
    void _handleOperationUpdated(const QJsonObject& data);
    void _markTelemetryStale();

private slots:
    void _onTelemetrySocketConnected();
    void _onTelemetrySocketDisconnected();
    void _onTelemetrySocketError(QAbstractSocket::SocketError error);
    void _onTelemetrySocketMessage(const QString &message);
    void _onTelemetrySocketRetry(quint32 attempt, quint32 maxAttempts);
    void _onTelemetrySocketWatchdogTimeout();
};

#endif // C_ANTENNA_TELEMETRY_H