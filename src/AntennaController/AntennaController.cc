
#include "AntennaController.h"

#include <QGCApplication.h>

#include <QRegularExpression>

#include "AntennaSettings.h"
#include "AntennaAPI.h"
#include "AntennaTelemetry.h"
#include "AntennaEncryption.h"

QGC_LOGGING_CATEGORY(AntennaControllerLog, "AntennaControllerLog")

AntennaController::AntennaController(QGCApplication *app, QGCToolbox *toolbox)
    : QGCTool(app, toolbox) {}

AntennaController::~AntennaController() {}

void AntennaController::setToolbox(QGCToolbox *toolbox) {
    QGCTool::setToolbox(toolbox);
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
    qmlRegisterUncreatableType<AntennaController>("QGroundControl.antennaController", 1, 0, "AntennaController", "Reference only");

    _settings = new AntennaSettings(this);
    QQmlEngine::setObjectOwnership(_settings, QQmlEngine::CppOwnership);
    qmlRegisterUncreatableType<AntennaSettings>("QGroundControl.antennaController.settings", 1, 0, "AntennaSettings", "Reference only");

    _api = new AntennaAPI(this);
    QQmlEngine::setObjectOwnership(_api, QQmlEngine::CppOwnership);
    qmlRegisterUncreatableType<AntennaAPI>("QGroundControl.antennaController.api", 1, 0, "AntennaAPI", "Reference only");

    _telemetry = new AntennaTelemetry(this);
    QQmlEngine::setObjectOwnership(_telemetry, QQmlEngine::CppOwnership);
    qmlRegisterUncreatableType<AntennaTelemetry>("QGroundControl.antennaController.telemetry", 1, 0, "AntennaTelemetry", "Reference only");

    _encryption = new AntennaEncryption(this);
    QQmlEngine::setObjectOwnership(_encryption, QQmlEngine::CppOwnership);
    qmlRegisterUncreatableType<AntennaEncryption>("QGroundControl.antennaController.encryption", 1, 0, "AntennaEncryption", "Reference only");

    _antennaSelectionUpdateTimer.setInterval(_antennaSelectionUpdatePeriodMs);
    connect(&_antennaSelectionUpdateTimer, &QTimer::timeout, this, &AntennaController::_onAntennaSelectionUpdateTimeout);
    _onAntennaSelectionUpdateTimeout();
}

void AntennaController::setCurrentAngle(qint32 angle) {
    if (angle < _settings->minAngle() || angle > _settings->maxAngle()) {
        qCDebug(AntennaControllerLog) << "New angle is out of range:" << angle;
        angle = std::clamp(angle, _settings->minAngle(), _settings->maxAngle());
        qCDebug(AntennaControllerLog) << "New angle clamped to value:" << angle;
    }

    QJsonObject request;
    request["command"] = QStringLiteral("angle");
    request["angle"]   = angle;

    const QByteArray buffer = QJsonDocument(request).toJson(QJsonDocument::Compact);

    qCDebug(AntennaControllerLog) << "Sending set angle request. angle:" << angle;

    _api->post("api/v1/plugins/17/commands", buffer, [this, angle](const QByteArray& response){
        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(response, &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            qCWarning(AntennaControllerLog) << "Failed to parse response:" << parseError.errorString() << "raw:" << response;
            return;
        }

        const QJsonObject root = doc.object();
        const bool ok = root.value(QStringLiteral("ok")).toBool(false);

        if (!ok) {
            const QJsonObject error = root.value(QStringLiteral("error")).toObject();
            qCWarning(AntennaControllerLog)
                << "Set angle failed."
                << "request_id:" << root.value(QStringLiteral("request_id")).toString()
                << "code:"       << error.value(QStringLiteral("code")).toString()
                << "message:"    << error.value(QStringLiteral("message")).toString();
            return;
        }

        const QJsonObject data = root.value(QStringLiteral("data")).toObject();
        const QString state = data.value(QStringLiteral("state")).toString();
        if (state != QLatin1String("accepted")) {
            qCDebug(AntennaControllerLog) << "Unexpected state in response:" << state;
        }

        if (_currentAngle != angle) {
            qCDebug(AntennaControllerLog) << "Current angle changed:" << _currentAngle << "=>" << angle;
            _currentAngle = angle;
        }
        emit currentAngleChanged();
    });
}

void AntennaController::setCurrentAntenna(qint32 index) {
    if (index < 0 || index >= _antennasCount) {
        qCDebug(AntennaControllerLog) << "Antenna index is out of range:" << index << "/" << _antennasCount;
        return;
    }

    const qint32 id = index + 1;

    QJsonObject request;
    request["command"] = QStringLiteral("antenna");
    request["antenna"] = id;

    const QByteArray buffer = QJsonDocument(request).toJson(QJsonDocument::Compact);

    qCDebug(AntennaControllerLog) << "Sending set antenna request. antenna id:" << id << "payload:" << buffer;

    _api->post("api/v1/plugins/18/commands", buffer, [this, index](const QByteArray& response) {
        QJsonParseError parseError{};
        const QJsonDocument doc = QJsonDocument::fromJson(response, &parseError);
        if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
            qCWarning(AntennaControllerLog) << "Failed to parse response:" << parseError.errorString() << "raw:" << response;
            return;
        }

        const QJsonObject root = doc.object();
        const bool ok = root.value(QStringLiteral("ok")).toBool(false);

        if (!ok) {
            const QJsonObject error = root.value(QStringLiteral("error")).toObject();
            qCWarning(AntennaControllerLog)
                << "Set antenna failed."
                << "request_id:" << root.value(QStringLiteral("request_id")).toString()
                << "code:"       << error.value(QStringLiteral("code")).toString()
                << "message:"    << error.value(QStringLiteral("message")).toString();
            return;
        }

        const QJsonObject data  = root.value(QStringLiteral("data")).toObject();
        const QString     state = data.value(QStringLiteral("state")).toString();
        if (state != QLatin1String("accepted")) {
            qCDebug(AntennaControllerLog) << "Unexpected state in response:" << state;
        }

        if (_currentAntenna != index) {
            qCDebug(AntennaControllerLog) << "Current antenna changed:" << _currentAntenna << "=>" << index;
            _currentAntenna = index;
        }
        emit currentAntennaChanged();
    });
}

void AntennaController::_handleDeviceConfigResponse(const QByteArray& response) {
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(response, &err);

    if (err.error != QJsonParseError::NoError) {
        qCDebug(AntennaControllerLog) << "Error: failed to parse device config JSON:" << err.errorString();
        return;
    }

    if (!doc.isObject()) {
        qCDebug(AntennaControllerLog) << "Error: device config response is not a JSON object.";
        return;
    }

    const QJsonObject root = doc.object();

    if (!root.value("ok").toBool(false)) {
        qCDebug(AntennaControllerLog)
            << "Error: device config request was not successful."
            << "request_id:" << root.value("request_id").toString();
        return;
    }

    const QJsonObject data = root.value("data").toObject();
    if (data.isEmpty()) {
        qCDebug(AntennaControllerLog) << "Error: device config response has no 'data' object.";
        return;
    }

    const QJsonValue voltageValue = data.value("voltage_5v");
    if (!voltageValue.isBool()) {
        qCDebug(AntennaControllerLog)
            << "Error: 'voltage_5v' is missing or not a boolean."
            << "actual type:" << voltageValue.type();
        return;
    }

    const qint32 antennaIndex = voltageValue.toBool() ? 1 : 0;

    qCDebug(AntennaControllerLog)
        << "Successfully received device config. voltage_5v ="
        << voltageValue.toBool() << "-> antenna index =" << antennaIndex;

    if (_currentAntenna != antennaIndex) {
        _currentAntenna = antennaIndex;
        emit currentAntennaChanged();
    }
}

void AntennaController::_onAntennaSelectionUpdateTimeout() {
    _antennaSelectionUpdateTimer.stop();
    _api->getDeviceSettings([this](const QByteArray& response) {
        _handleDeviceConfigResponse(response);
    });
    _antennaSelectionUpdateTimer.start();
}
