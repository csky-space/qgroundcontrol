#include "AntennaEncryption.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>
#include <QRandomGenerator>
#include <QRegularExpression>
#include <QDateTime>

#include "QGCApplication.h"
#include "AntennaController.h"
#include "AntennaAPI.h"

QGC_LOGGING_CATEGORY(AntennaEncryptionLog, "AntennaEncryptionLog")

AntennaEncryption::AntennaEncryption(QObject* parent) :
    QObject(parent)
{
    _statusUpdateTimer.setSingleShot(true);
    _statusUpdateTimer.setInterval(_statusUpdateDelayMs);
    connect(&_statusUpdateTimer, &QTimer::timeout, this, &AntennaEncryption::_onStatusUpdateTimeout);

    _loadPinHistory();
}

void AntennaEncryption::disableEncryption() {
    AntennaAPI* api = qgcApp()->toolbox()->antennaController()->api();

    if (api->isBusy()) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("API is busy. Disable encryption request cancelled."));
        return;
    }

    api->getActiveProfile([this, api](quint32 profileId) {
        qCDebug(AntennaEncryptionLog) << "RX profiles: active_profile =" << profileId;

        QJsonObject txRequest;
        txRequest["key_type"]   = 0;
        txRequest["aes_action"] = 1;
        txRequest["key"]        = "";

        const QString txApi = "api/v1/tx/encryption";
        const QByteArray txBuffer = QJsonDocument(txRequest).toJson(QJsonDocument::Compact);

        qCDebug(AntennaEncryptionLog) << "Disabling TX encryption. aes_action: 1";

        api->patch(txApi, txBuffer, [this, api, profileId](const QByteArray& txResponse) {
            if (!_isTxEncryptionResponseOk(txResponse)) {
                _addPinToHistory(QStringLiteral("disable"), true, false, false, false);
                return;
            }

            QJsonObject rxRequest;
            rxRequest["key_type"]   = 0;
            rxRequest["aes_action"] = 1;
            rxRequest["key"]        = "";

            const QByteArray rxBuffer = QJsonDocument(rxRequest).toJson(QJsonDocument::Compact);
            const QString rxApi = QStringLiteral("api/v1/rx/profiles/%1/encryption").arg(profileId);

            qCDebug(AntennaEncryptionLog) << "Disabling RX profile encryption. profile_id:" << profileId;

            api->patch(rxApi, rxBuffer, [this](const QByteArray& rxResponse) {
                if (!_isRxEncryptionResponseOk(rxResponse)) {
                    _addPinToHistory(QStringLiteral("disable"), true, true, true, false);
                    return;
                }

                _addPinToHistory(QStringLiteral("disable"), true, true, true, true);
                _scheduleStatusUpdate();

                qCDebug(AntennaEncryptionLog) << "Encryption disabled on TX and RX.";
                qgcApp()->showAppSuccessNotification(tr("Encryption Settings"), tr("Encryption disabled on Transmitter and Receiver. Waiting for reboot."));
            }, [this, rxApi](const QString& error) {
                _addPinToHistory(QStringLiteral("disable"), true, true, true, false);
                qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(rxApi).arg(error));
            });
        }, [this, txApi](const QString& error) {
            _addPinToHistory(QStringLiteral("disable"), true, false, false, false);
            qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(txApi).arg(error));
        });
    }, [](const QString& error) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("Error during active profile request: %1").arg(error));
    });
}

void AntennaEncryption::enableEncryption() {
    AntennaAPI* api = qgcApp()->toolbox()->antennaController()->api();

    if (api->isBusy()) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("API is busy. Enable encryption request cancelled."));
        return;
    }

    const QString pinString = _getValidatedPIN();
    if (pinString == "") {
        qCWarning(AntennaEncryptionLog) << "invalid PIN:" << _pin;
        return;
    }

    api->getActiveProfile([this, api, pinString](quint32 profileId) {
        qCDebug(AntennaEncryptionLog) << "RX profiles: active_profile =" << profileId;

        qCDebug(AntennaEncryptionLog) << "Enabling encryption. key_type: 0, aes_action: 2";

        QJsonObject rxRequest;
        rxRequest["key_type"]   = 0;
        rxRequest["aes_action"] = 2;
        rxRequest["key"]        = pinString;

        const QByteArray rxBuffer = QJsonDocument(rxRequest).toJson(QJsonDocument::Compact);
        const QString rxApi = QStringLiteral("api/v1/rx/profiles/%1/encryption").arg(profileId);

        api->patch(rxApi, rxBuffer, [this, pinString](const QByteArray& rxResponse) {
            if (!_isRxEncryptionResponseOk(rxResponse)) {
                _addPinToHistory(pinString, true, false, true, false);
                return;
            }

            _addPinToHistory(pinString, true, true, true, true);
            _scheduleStatusUpdate();

            qCDebug(AntennaEncryptionLog) << "Encryption enabled on TX and RX. PIN:" << pinString;
            qgcApp()->showAppSuccessNotification(tr("Encryption Settings"), tr("Encryption PIN %1 set on Transmitter and Receiver. Waiting for reboot.").arg(pinString));
        }, [this, pinString, rxApi](const QString& error) {
            _addPinToHistory(pinString, true, false, true, false);
            qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(rxApi).arg(error));
        });
    }, [](const QString& error) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("Error during active profile request: %1").arg(error));
    });
}

void AntennaEncryption::disableRxEncryption() {
    AntennaAPI* api = qgcApp()->toolbox()->antennaController()->api();

    if (api->isBusy()) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("API is busy. Disable RX encryption request cancelled."));
        return;
    }

    api->getActiveProfile([this, api](quint32 profileId) {
        qCDebug(AntennaEncryptionLog) << "RX profiles: active_profile =" << profileId;

        QJsonObject rxRequest;
        rxRequest["key_type"]   = 0;
        rxRequest["aes_action"] = 1;
        rxRequest["key"]        = "";

        const QByteArray rxBuffer = QJsonDocument(rxRequest).toJson(QJsonDocument::Compact);
        const QString rxApi = QStringLiteral("api/v1/rx/profiles/%1/encryption").arg(profileId);

        qCDebug(AntennaEncryptionLog) << "Disabling RX profile encryption. profile_id:" << profileId;

        api->patch(rxApi, rxBuffer, [this](const QByteArray& rxResponse) {
            if (!_isRxEncryptionResponseOk(rxResponse)) {
                _addPinToHistory(QStringLiteral("disable"), false, false, true, false);
                return;
            }

            _addPinToHistory(QStringLiteral("disable"), false, false, true, true);
            _scheduleStatusUpdate();

            qCDebug(AntennaEncryptionLog) << "Encryption disabled on RX.";
            qgcApp()->showAppSuccessNotification(tr("Encryption Settings"), tr("Encryption disabled for Receiver. Waiting for reboot."));
        }, [this, rxApi](const QString& error) {
            _addPinToHistory(QStringLiteral("disable"), false, false, true, false);
            qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(rxApi).arg(error));
        });
    }, [](const QString& error) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("Error during active profile request: %1").arg(error));
    });
}

void AntennaEncryption::enableRxEncryption() {
    AntennaAPI* api = qgcApp()->toolbox()->antennaController()->api();

    if (api->isBusy()) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("API is busy. Enable RX encryption request cancelled."));
        return;
    }

    const QString pinString = _getValidatedPIN();
    if (pinString == "") {
        qCWarning(AntennaEncryptionLog) << "invalid PIN:" << _pin;
        return;
    }

    api->getActiveProfile([this, api, pinString](quint32 profileId) {
        qCDebug(AntennaEncryptionLog) << "RX profiles: active_profile =" << profileId;

        QJsonObject rxRequest;
        rxRequest["key_type"]   = 0;
        rxRequest["aes_action"] = 3;
        rxRequest["key"]        = pinString;

        const QByteArray rxBuffer = QJsonDocument(rxRequest).toJson(QJsonDocument::Compact);
        const QString rxApi = QStringLiteral("api/v1/rx/profiles/%1/encryption").arg(profileId);

        qCDebug(AntennaEncryptionLog) << "Enabling RX profile encryption. profile_id:" << profileId;

        api->patch(rxApi, rxBuffer, [this, pinString](const QByteArray& rxResponse) {
            if (!_isRxEncryptionResponseOk(rxResponse)) {
                _addPinToHistory(pinString, false, false, true, false);
                return;
            }

            _addPinToHistory(pinString, false, false, true, true);
            _scheduleStatusUpdate();

            qCDebug(AntennaEncryptionLog) << "Encryption enabled on RX. PIN:" << pinString;
            qgcApp()->showAppSuccessNotification(tr("Encryption Settings"), tr("Encryption PIN %1 set for Receiver. Waiting for reboot.").arg(pinString));
        }, [this, pinString, rxApi](const QString& error) {
            _addPinToHistory(pinString, false, false, true, false);
            qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(rxApi).arg(error));
        });
    }, [](const QString& error) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("Error during active profile request: %1").arg(error));
    });
}


void AntennaEncryption::disableTxEncryption() {
    AntennaAPI* api = qgcApp()->toolbox()->antennaController()->api();

    if (api->isBusy()) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("API is busy. Disable TX encryption request cancelled."));
        return;
    }

    QJsonObject txRequest;
    txRequest["key_type"]   = 0;
    txRequest["aes_action"] = 1;
    txRequest["key"]        = "";

    const QByteArray txBuffer = QJsonDocument(txRequest).toJson(QJsonDocument::Compact);
    const QString txApi = QStringLiteral("api/v1/tx/encryption");

    qCDebug(AntennaEncryptionLog) << "Disabling TX encryption.";

    api->patch(txApi, txBuffer, [this](const QByteArray& txResponse) {
        if (!_isTxEncryptionResponseOk(txResponse)) {
            _addPinToHistory(QStringLiteral("disable"), true, false, false, false);
            return;
        }

        _addPinToHistory(QStringLiteral("disable"), true, true, false, false);
        _scheduleStatusUpdate();

        qCDebug(AntennaEncryptionLog) << "Encryption disabled on TX.";
        qgcApp()->showAppSuccessNotification(tr("Encryption Settings"), tr("Encryption disabled for Transmitter. Waiting for reboot."));

    }, [this, txApi](const QString& error) {
        _addPinToHistory(QStringLiteral("disable"), true, false, false, false);
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(txApi).arg(error));
    });
}

void AntennaEncryption::enableTxEncryption  (){
    AntennaAPI* api = qgcApp()->toolbox()->antennaController()->api();

    if (api->isBusy()) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("API is busy. Enable TX encryption request cancelled."));
        return;
    }

    const QString pinString = _getValidatedPIN();
    if (pinString == "") {
        qCWarning(AntennaEncryptionLog) << "invalid PIN:" << _pin;
        return;
    }

    QJsonObject txRequest;
    txRequest["key_type"]   = 0;
    txRequest["aes_action"] = 3;
    txRequest["key"]        = pinString;

    const QByteArray txBuffer = QJsonDocument(txRequest).toJson(QJsonDocument::Compact);
    const QString txApi = QStringLiteral("api/v1/tx/encryption");

    qCDebug(AntennaEncryptionLog) << "Enabling TX profile encryption.";

    api->patch(txApi, txBuffer, [this, pinString](const QByteArray& txResponse) {
        if (!_isTxEncryptionResponseOk(txResponse)) {
            _addPinToHistory(pinString, true, false, false, false);
            return;
        }

        _addPinToHistory(pinString, true, true, false, false);
        _scheduleStatusUpdate();

        qCDebug(AntennaEncryptionLog) << "Encryption enabled on TX. PIN:" << pinString;
        qgcApp()->showAppSuccessNotification(tr("Encryption Settings"), tr("Encryption PIN %1 set for Receiver. Waiting for reboot.").arg(pinString));
    }, [this, pinString, txApi](const QString& error) {
        _addPinToHistory(pinString, true, false, false, false);
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(txApi).arg(error));
    });
}

void AntennaEncryption::updateStatus() {
    AntennaAPI* api = qgcApp()->toolbox()->antennaController()->api();

    api->get("api/v1/rx/profiles", [this, api](const QByteArray& response) {
        _rxState = _parseRxState(response);
        emit rxStateChanged();

        api->get("api/v1/tx/config", [this](const QByteArray& txResponse) {
            _txState = _parseTxState(txResponse);
            emit txStateChanged();
        }, [this](const QString& error) {
            _txState = EncryptionState::Undefined;
            emit txStateChanged();
            qCDebug(AntennaEncryptionLog) << "TX encryption state failed. error:" << error;
        });
    }, [this, api](const QString& error) {
        _rxState = EncryptionState::Undefined;
        emit rxStateChanged();
        qCDebug(AntennaEncryptionLog) << "RX encryption state failed. error:" << error;

        api->get("api/v1/tx/config", [this](const QByteArray& txResponse) {
            _txState = _parseTxState(txResponse);
            emit txStateChanged();
        }, [this](const QString& err2) {
            _txState = EncryptionState::Undefined;
            emit txStateChanged();
            qCDebug(AntennaEncryptionLog) << "TX encryption state failed. error:" << err2;
        });
    });
}

void AntennaEncryption::setPin(QString pin) {
    _pin = pin;
    emit pinChanged();
}

QVariantList AntennaEncryption::pinHistory() const {
    QVariantList out;
    out.reserve(_pinHistory.size());
    for (const auto& e : _pinHistory) {
        QVariantMap m;
        m["pin"]         = e.pin;
        m["timeStr"]     = e.timestamp.toString(QStringLiteral("yyyy-MM-dd hh:mm:ss"));
        m["isDisable"]   = (e.pin == QLatin1String("disable"));
        m["txAttempted"] = e.txAttempted;
        m["txOk"]        = e.txOk;
        m["rxAttempted"] = e.rxAttempted;
        m["rxOk"]        = e.rxOk;

        const QString ok   = QString(QChar(0x2713));
        const QString fail = QString(QChar(0x2717));
        QStringList parts;
        if (e.txAttempted) parts << QStringLiteral("TX ") + (e.txOk ? ok : fail);
        if (e.rxAttempted) parts << QStringLiteral("RX ") + (e.rxOk ? ok : fail);
        m["statusStr"] = parts.join(QStringLiteral("  "));

        out.append(m);
    }
    return out;
}

bool AntennaEncryption::_isTxEncryptionResponseOk(const QByteArray& response) {
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(response, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qCWarning(AntennaEncryptionLog) << "TX encryption: failed to parse response:" << parseError.errorString() << "raw:" << response;
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("tx/encryption: failed to parse response"));
        return false;
    }

    const QJsonObject root = doc.object();
    if (!root.value(QStringLiteral("ok")).toBool(false)) {
        const QJsonObject error = root.value(QStringLiteral("error")).toObject();
        qCWarning(AntennaEncryptionLog)
            << "TX encryption request failed:"
            << "request_id:" << root.value(QStringLiteral("request_id")).toString()
            << "code:"       << error.value(QStringLiteral("code")).toString()
            << "message:"    << error.value(QStringLiteral("message")).toString();
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("tx/encryption: returned not 'ok'"));
        return false;
    }

    const QString txState = root.value(QStringLiteral("data")).toObject().value(QStringLiteral("state")).toString();
    if (txState != QLatin1String("accepted")) {
        qCDebug(AntennaEncryptionLog) << "TX encryption: unexpected state:" << txState;
    }

    return true;
}

bool AntennaEncryption::_isRxEncryptionResponseOk(const QByteArray& response) {
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(response, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qCWarning(AntennaEncryptionLog) << "RX encryption: failed to parse response:" << parseError.errorString() << "raw:" << response;
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("rx/profiles/encryption: failed to parse response"));
        return false;
    }

    const QJsonObject root = doc.object();
    if (!root.value(QStringLiteral("ok")).toBool(false)) {
        const QJsonObject error = root.value(QStringLiteral("error")).toObject();
        qCWarning(AntennaEncryptionLog)
            << "RX encryption request failed:"
            << "request_id:" << root.value(QStringLiteral("request_id")).toString()
            << "code:"       << error.value(QStringLiteral("code")).toString()
            << "message:"    << error.value(QStringLiteral("message")).toString();
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("rx/profiles/encryption: returned not 'ok'"));
        return false;
    }

    const QJsonObject operation = root.value(QStringLiteral("operation")).toObject();
    qCDebug(AntennaEncryptionLog)
        << "RX response accepted."
        << "operation_id:"    << operation.value(QStringLiteral("id")).toString()
        << "operation_state:" << operation.value(QStringLiteral("state")).toString()
        << "requires_reboot:" << operation.value(QStringLiteral("requires_reboot")).toBool(false);

    return true;
}


AntennaEncryption::EncryptionState AntennaEncryption::_parseTxState(const QByteArray& response) {
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(response, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qCWarning(AntennaEncryptionLog) << "TX config: failed to parse response:" << parseError.errorString() << "raw:" << response;
        return EncryptionState::Undefined;
    }

    const QJsonObject root = doc.object();
    if (!root.value(QStringLiteral("ok")).toBool(false)) {
        const QJsonObject error = root.value(QStringLiteral("error")).toObject();
        qCWarning(AntennaEncryptionLog)
            << "TX config request failed."
            << "request_id:" << root.value(QStringLiteral("request_id")).toString()
            << "code:"       << error.value(QStringLiteral("code")).toString()
            << "message:"    << error.value(QStringLiteral("message")).toString();
        return EncryptionState::Undefined;
    }

    const QJsonObject data = root.value(QStringLiteral("data")).toObject();
    const QJsonValue aesValue = data.value(QStringLiteral("aes_type"));
    if (!aesValue.isDouble()) {
        qCWarning(AntennaEncryptionLog) << "TX config: 'aes_type' missing or not a number";
        return EncryptionState::Undefined;
    }

    switch (aesValue.toInt(-1)) {
    case 0:  return EncryptionState::Disabled;
    case 1:  return EncryptionState::Enabled;
    default:
        qCDebug(AntennaEncryptionLog) << "TX config: unexpected aes_type:" << aesValue.toInt();
        return EncryptionState::Undefined;
    }
}

AntennaEncryption::EncryptionState AntennaEncryption::_parseRxState(const QByteArray& response) {
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(response, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qCWarning(AntennaEncryptionLog) << "RX profiles: failed to parse response:" << parseError.errorString() << "raw:" << response;
        return EncryptionState::Undefined;
    }

    const QJsonObject root = doc.object();
    if (!root.value(QStringLiteral("ok")).toBool(false)) {
        const QJsonObject error = root.value(QStringLiteral("error")).toObject();
        qCWarning(AntennaEncryptionLog)
            << "RX profiles request failed."
            << "request_id:" << root.value(QStringLiteral("request_id")).toString()
            << "code:"       << error.value(QStringLiteral("code")).toString()
            << "message:"    << error.value(QStringLiteral("message")).toString();
        return EncryptionState::Undefined;
    }

    const QJsonObject data = root.value(QStringLiteral("data")).toObject();

    const QJsonValue activeValue = data.value(QStringLiteral("active_profile"));
    if (!activeValue.isDouble()) {
        qCWarning(AntennaEncryptionLog) << "RX profiles: 'active_profile' missing or not a number";
        return EncryptionState::Undefined;
    }

    const int activeProfileId = activeValue.toInt(-1);
    if (activeProfileId < 0) {
        qCWarning(AntennaEncryptionLog) << "RX profiles: invalid active_profile:" << activeValue.toVariant();
        return EncryptionState::Undefined;
    }

    const QJsonArray profiles = data.value(QStringLiteral("profiles")).toArray();
    if (profiles.isEmpty()) {
        qCWarning(AntennaEncryptionLog) << "RX profiles: 'profiles' array is missing or empty";
        return EncryptionState::Undefined;
    }

    for (const QJsonValue& v : profiles) {
        if (!v.isObject()) continue;
        const QJsonObject profile = v.toObject();
        if (profile.value(QStringLiteral("profile_id")).toInt(-1) != activeProfileId) continue;

        const QJsonValue aesValue = profile.value(QStringLiteral("aes_type"));
        if (!aesValue.isDouble()) {
            qCWarning(AntennaEncryptionLog) << "RX profiles: 'aes_type' missing on active profile" << activeProfileId;
            return EncryptionState::Undefined;
        }

        switch (aesValue.toInt(-1)) {
        case 0:  return EncryptionState::Disabled;
        case 1:  return EncryptionState::Enabled;
        default:
            qCDebug(AntennaEncryptionLog) << "RX profiles: unexpected aes_type:" << aesValue.toInt() << "on active profile" << activeProfileId;
            return EncryptionState::Undefined;
        }
    }

    qCWarning(AntennaEncryptionLog) << "RX profiles: active profile" << activeProfileId << "not found in 'profiles' array";
    return EncryptionState::Undefined;
}


QString AntennaEncryption::_getValidatedPIN() {
    if (_pin.isEmpty()) {
        const qint32 pin = QRandomGenerator::global()->bounded(10000, 100000);
        _pin = QString::number(pin);
        emit pinChanged();
    }

    static const QRegularExpression pinRe(QStringLiteral("^[0-9]{5}$"));
    if (!pinRe.match(_pin).hasMatch()) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("PIN must consist of exactly 5 digits, got: '%1'").arg(_pin));
        return QString();
    }

    return _pin;
}

void AntennaEncryption::_scheduleStatusUpdate() {
    qCDebug(AntennaEncryptionLog) << "Scheduling encryption status update in" << _statusUpdateDelayMs << "ms";
    _statusUpdateTimer.stop();
    _isLocked = true;
    emit isLockedChanged();
    _statusUpdateTimer.start();
}

void AntennaEncryption::_onStatusUpdateTimeout() {
    qCDebug(AntennaEncryptionLog) << "Encryption status update timer fired, requesting status";
    updateStatus();
    _isLocked = false;
    emit isLockedChanged();
}

void AntennaEncryption::_addPinToHistory(const QString& pin, bool txAttempted, bool txOk, bool rxAttempted, bool rxOk) {
    if (pin.isEmpty()) return;

    _pinHistory.prepend({ pin, QDateTime::currentDateTime(), txAttempted, txOk, rxAttempted, rxOk });
    while (_pinHistory.size() > _pinHistoryMaxSize) {
        _pinHistory.removeLast();
    }
    _savePinHistory();
    emit pinHistoryChanged();

    qCDebug(AntennaEncryptionLog)
        << "PIN history: added" << pin
        << "TX" << (txAttempted ? (txOk ? "ok" : "fail") : "-")
        << "RX" << (rxAttempted ? (rxOk ? "ok" : "fail") : "-");
}

void AntennaEncryption::_savePinHistory() {
    QSettings settings;
    settings.beginGroup(_settingsGroup);

    settings.beginWriteArray(_pinHistoryKey, _pinHistory.size());
    for (int i = 0; i < _pinHistory.size(); ++i) {
        const PinHistoryEntry& e = _pinHistory.at(i);
        settings.setArrayIndex(i);
        settings.setValue(QStringLiteral("pin"),         e.pin);
        settings.setValue(QStringLiteral("timestamp"),   e.timestamp.toString(Qt::ISODate));
        settings.setValue(QStringLiteral("txAttempted"), e.txAttempted);
        settings.setValue(QStringLiteral("txOk"),        e.txOk);
        settings.setValue(QStringLiteral("rxAttempted"), e.rxAttempted);
        settings.setValue(QStringLiteral("rxOk"),        e.rxOk);
    }
    settings.endArray();
}

void AntennaEncryption::_loadPinHistory() {
    QSettings settings;
    settings.beginGroup(_settingsGroup);

    _pinHistory.clear();

    const int size = settings.beginReadArray(_pinHistoryKey);
    for (int i = 0; i < size; ++i) {
        if (_pinHistory.size() >= _pinHistoryMaxSize) break;
        settings.setArrayIndex(i);

        PinHistoryEntry e;
        e.pin         = settings.value(QStringLiteral("pin")).toString();
        e.timestamp   = QDateTime::fromString(settings.value(QStringLiteral("timestamp")).toString(), Qt::ISODate);
        e.txAttempted = settings.value(QStringLiteral("txAttempted"), false).toBool();
        e.txOk        = settings.value(QStringLiteral("txOk"),        false).toBool();
        e.rxAttempted = settings.value(QStringLiteral("rxAttempted"), false).toBool();
        e.rxOk        = settings.value(QStringLiteral("rxOk"),        false).toBool();

        if (e.pin.isEmpty() || !e.timestamp.isValid()) {
            qCWarning(AntennaEncryptionLog) << "PIN history: skipping invalid entry at index" << i;
            continue;
        }
        _pinHistory.append(e);
    }
    settings.endArray();

    emit pinHistoryChanged();
    qCDebug(AntennaEncryptionLog) << "PIN history loaded, entries:" << _pinHistory.size();
}
