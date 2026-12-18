#include "AntennaTelemetry.h"

#include <QQmlContext>
#include <QQmlEngine>
#include <QSettings>
#include <QQuickWindow>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>

#include "QGCApplication.h"

#include "AntennaController.h"
#include "AntennaSettings.h"

QGC_LOGGING_CATEGORY(AntennaTelemetryLog, "AntennaTelemetryLog")

AntennaTelemetry::AntennaTelemetry(QObject* parent) :
    QObject(parent)
{
    _createTelemetryEntry("SA", "dBm", 1);
    _createTelemetryEntry("GA", "", 1);
    _createTelemetryEntry("SB", "dBm", 1);
    _createTelemetryEntry("GB", "", 1);
    _createTelemetryEntry("FQ", "%", 0);
    _createTelemetryEntry("RQ", "%", 0);
    _createTelemetryEntry("distance", "m", 0);
    emit telemetryValuesChanged();

    connect(&_telemetrySocket, &PersistentSocket::connected, this, &AntennaTelemetry::_onTelemetrySocketConnected);
    connect(&_telemetrySocket, &PersistentSocket::disconnected, this, &AntennaTelemetry::_onTelemetrySocketDisconnected);
    connect(&_telemetrySocket, &PersistentSocket::error, this, &AntennaTelemetry::_onTelemetrySocketError);
    connect(&_telemetrySocket, &PersistentSocket::textMessageReceived, this, &AntennaTelemetry::_onTelemetrySocketMessage);
    connect(&_telemetrySocket, &PersistentSocket::retrying, this, &AntennaTelemetry::_onTelemetrySocketRetry);

    connect(&_telemetrySocketWatchdog, &QTimer::timeout, this, &AntennaTelemetry::_onTelemetrySocketWatchdogTimeout);
    _telemetrySocketWatchdog.setInterval(_telemetrySocketWatchdogTimeout);
    _telemetrySocketWatchdog.start();

    AntennaSettings* settings = qgcApp()->toolbox()->antennaController()->settings();
    connect(settings, &AntennaSettings::connectionSettingsChanged, this, &AntennaTelemetry::_connectTelemetrySocket);

    _connectTelemetrySocket();
}

AntennaTelemetry::~AntennaTelemetry() {}

void AntennaTelemetry::_createTelemetryEntry(const QString& name, const QString& units, quint32 precision) {
    TelemetryValue* entry = new TelemetryValue(name, units, precision, this);
    QQmlEngine::setObjectOwnership(entry, QQmlEngine::CppOwnership);
    _telemetryValues.append(QVariant::fromValue(entry));
    _telemetryValuesMap[name] = entry;
}

void AntennaTelemetry::_connectTelemetrySocket() {
    _markTelemetryStale();

    AntennaSettings* settings = qgcApp()->toolbox()->antennaController()->settings();
    _telemetrySocket.setAuthHeader(settings->getAuthHeader());
    _telemetrySocket.connect(QUrl(QString("ws://%1:%2/api/v1/ws/telemetry").arg(settings->address()).arg(settings->port())));
}

void AntennaTelemetry::_handleTelemetryRx(const QJsonObject& data) {
    _handleTelemetryField(data, "signal_a_dbm", "SA");
    _handleTelemetryField(data, "gain_a", "GA");
    _handleTelemetryField(data, "signal_b_dbm", "SB");
    _handleTelemetryField(data, "gain_b", "GB");
    _handleTelemetryField(data, "forward_quality_percent", "FQ");
    _handleTelemetryField(data, "reverse_quality_percent", "RQ");
    _handleTelemetryField(data, "distance_m", "distance");
}

void AntennaTelemetry::_handleTelemetryField(const QJsonObject& data, const QString& fieldName, const QString& telemName) {
    if (!_telemetryValuesMap.contains(telemName)) {
        qCDebug(AntennaTelemetryLog) << "Telemetry map is missing value:" << telemName;
        return;
    }

    // Check existence of availability flag
    QJsonValue available = data.value("available");
    if (available.isObject()) {
        QJsonObject availableObj = available.toObject();
        QJsonValue flag = availableObj.value(fieldName);
        if (flag.isBool()) {
            if (flag.toBool(true) == false) {
                _telemetryValuesMap[telemName]->setStale(true);
                return;
            }
        }
    }

    QJsonValue value = data.value(fieldName);
    if (!value.isDouble()) {
        qCDebug(AntennaTelemetryLog) << "Telemetry data field is not double:" << fieldName;
        return;
    }
    _telemetryValuesMap[telemName]->setValue(value.toDouble());
}

void AntennaTelemetry::_handleConfigChanged(const QJsonObject& data) {
    const QString resource = data.value(QStringLiteral("resource")).toString();
    qCDebug(AntennaTelemetryLog) << "config.changed. resource:" << resource;
}

void AntennaTelemetry::_handleOperationUpdated(const QJsonObject& data) {
    const QString id    = data.value(QStringLiteral("id")).toString();
    const QString state = data.value(QStringLiteral("state")).toString();
    const QString msg   = data.value(QStringLiteral("message")).toString();
    qCDebug(AntennaTelemetryLog) << "operation.updated. id:" << id << "state:" << state << "message:" << msg;
}

void AntennaTelemetry::_markTelemetryStale() {
    for (auto& value : _telemetryValuesMap) {
        value->setStale(true);
    }
    qCWarning(AntennaTelemetryLog) << "Force marked all telemetry as stale.";
}

void AntennaTelemetry::_onTelemetrySocketConnected() {
    qCDebug(AntennaTelemetryLog) << "TelemetrySocket connected";
}

void AntennaTelemetry::_onTelemetrySocketDisconnected() {
    qCDebug(AntennaTelemetryLog) << "TelemetrySocket disconnected";
    _markTelemetryStale();
}

void AntennaTelemetry::_onTelemetrySocketError(QAbstractSocket::SocketError error) {
    qCDebug(AntennaTelemetryLog) << "TelemetrySocket error:" << error;
}

void AntennaTelemetry::_onTelemetrySocketMessage(const QString &message) {
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(message.toUtf8(), &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        qCWarning(AntennaTelemetryLog) << "WS: failed to parse:" << err.errorString() << "raw:" << message;
        return;
    }

    const QJsonObject root = doc.object();
    const QString type = root.value(QStringLiteral("type")).toString();
    const QJsonObject data = root.value(QStringLiteral("data")).toObject();

    const QString seq = root.value(QStringLiteral("sequence")).toString();

    if (type == QLatin1String("telemetry.rx")) {
        _handleTelemetryRx(data);
    } else if (type == QLatin1String("config.changed")) {
        _handleConfigChanged(data);
    } else if (type == QLatin1String("operation.updated")) {
        _handleOperationUpdated(data);
    } else if (type == QLatin1String("telemetry.device") || type == QLatin1String("telemetry.tx")) {
    } else {
        qCDebug(AntennaTelemetryLog) << "WS: unknown message type:" << type << "sequence:" << seq;
    }
}

void AntennaTelemetry::_onTelemetrySocketRetry(quint32 attempt, quint32 maxAttempts) {
    qCDebug(AntennaTelemetryLog) << QString("TelemetrySocket retry: %1/%2").arg(attempt).arg(maxAttempts);
}

void AntennaTelemetry::_onTelemetrySocketWatchdogTimeout() {
    if (_telemetrySocket.isConnected()) {
        return;
    }
    qCDebug(AntennaTelemetryLog) << "TelemetrySocket watchdog: forcing reconnect." << "connected:" << _telemetrySocket.isConnected();
    _connectTelemetrySocket();
}
