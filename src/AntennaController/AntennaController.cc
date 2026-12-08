#include "AntennaController.h"

#include <QGCApplication.h>

#include <QRegularExpression>

QGC_LOGGING_CATEGORY(AntennaControllerLog, "AntennaControllerLog")

const char* AntennaController::_settingsGroup = "AntennaController";
const char* AntennaController::_addressKey    = "address";
const char* AntennaController::_portKey       = "port";
const char* AntennaController::_loginKey      = "login";
const char* AntennaController::_passwordKey   = "password";
const char* AntennaController::_minAngleKey   = "minAngle";
const char* AntennaController::_maxAngleKey   = "maxAngle";
const char* AntennaController::_pinHistoryKey = "pinHistory";

AntennaController::AntennaController(QGCApplication *app, QGCToolbox *toolbox)
    : QGCTool(app, toolbox) {
    _loadSettings();

    _encryptionStatusUpdateTimer.setSingleShot(true);
    _encryptionStatusUpdateTimer.setInterval(_encryptionStatusUpdateDelayMs);
    connect(&_encryptionStatusUpdateTimer, &QTimer::timeout, this, &AntennaController::_encryptionStatusUpdateTimeout);

    _antennaSelectionUpdateTimer.setInterval(_antennaSelectionUpdatePeriodMs);
    connect(&_antennaSelectionUpdateTimer, &QTimer::timeout, this, &AntennaController::_onAntennaSelectionUpdateTimeout);
    _onAntennaSelectionUpdateTimeout();
}

AntennaController::~AntennaController() {}

void AntennaController::setAddress(QString address) {
    if (!_isValidIP(address)) {
        qCDebug(AntennaControllerLog) << "Address is not a valid IP:" << address;
        return;
    }
    if (_address == address) {
        emit addressChanged();
        return;
    }
    qCDebug(AntennaControllerLog) << "Address changed:" << _address << "=>" << address;
    _address = address;
    _saveSettings();
    emit addressChanged();
}

void AntennaController::setPort(quint16 port) {
    if (_port == port) {
        emit portChanged();
        return;
    }
    qCDebug(AntennaControllerLog) << "Port changed:" << _port << "=>" << port;
    _port = port;
    _saveSettings();
    emit portChanged();
}

void AntennaController::setLogin(QString login) {
    if (_login == login) {
        emit loginChanged();
        return;
    }
    qCDebug(AntennaControllerLog) << "Login changed:" << _login << "=>" << login;
    _login = login;
    _saveSettings();
    emit loginChanged();
}

void AntennaController::setPassword(QString password) {
    if (_password == password) {
        emit passwordChanged();
        return;
    }
    qCDebug(AntennaControllerLog) << "Password changed.";
    _password = password;
    _saveSettings();
    emit passwordChanged();
}

void AntennaController::setMinAngle(qint32 angle) {
    if (angle > _maxAngle) {
        angle = _maxAngle;
        qCDebug(AntennaControllerLog) << "New min angle is clamped to max angle:" << _maxAngle;
    }
    if (angle < _minAngleLimit || angle > _maxAngleLimit) {
        qCDebug(AntennaControllerLog) << "New min angle is out of range:" << angle;
        angle = std::clamp(angle, _minAngleLimit, _maxAngleLimit);
        qCDebug(AntennaControllerLog) << "New min angle is clamped to value:" << angle;
    }
    if (_minAngle == angle) {
        emit minAngleChanged();
        return;
    }
    qCDebug(AntennaControllerLog) << "Min angle changed:" << _minAngle << "=>" << angle;
    _minAngle = angle;
    _saveSettings();
    emit minAngleChanged();
}

void AntennaController::setMaxAngle(qint32 angle) {
    if (angle < _minAngle) {
        angle = _minAngle;
        qCDebug(AntennaControllerLog) << "New max angle is clamped to min angle:" << _minAngle;
    }
    if (angle < _minAngleLimit || angle > _maxAngleLimit) {
        qCDebug(AntennaControllerLog) << "New max angle is out of range:" << angle;
        angle = std::clamp(angle, _minAngleLimit, _maxAngleLimit);
        qCDebug(AntennaControllerLog) << "New max angle clamped to value:" << angle;
    }
    if (_maxAngle == angle) {
        emit maxAngleChanged();
        return;
    }
    qCDebug(AntennaControllerLog) << "Max angle changed:" << _maxAngle << "=>" << angle;
    _maxAngle = angle;
    _saveSettings();
    emit maxAngleChanged();
}

void AntennaController::setCurrentAngle(qint32 angle) {
    if (_isBusy) {
        qCDebug(AntennaControllerLog) << "Can not set current angle. Antenna controller is busy.";
        return;
    }

    if (angle < _minAngle || angle > _maxAngle) {
        qCDebug(AntennaControllerLog) << "New angle is out of range:" << angle;
        angle = std::clamp(angle, _minAngle, _maxAngle);
        qCDebug(AntennaControllerLog) << "New angle clamped to value:" << angle;
    }

    QJsonObject request;
    request["command"] = QStringLiteral("angle");
    request["angle"]   = angle;

    const QByteArray buffer = QJsonDocument(request).toJson(QJsonDocument::Compact);

    qCDebug(AntennaControllerLog) << "Sending set angle request. angle:" << angle;

    _sendCommand("api/v1/plugins/17/commands", buffer, [this, angle](const QByteArray& response){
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
    if (_isBusy) {
        qCDebug(AntennaControllerLog) << "Can not change current antenna. Waiting for response.";
        return;
    }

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

    _sendCommand("api/v1/plugins/18/commands", buffer, [this, index](const QByteArray& response) {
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

void AntennaController::setEncryptionPin(QString pin) {
    _encryptionPin = pin;
    emit encryptionPinChanged();
}

void AntennaController::setToolbox(QGCToolbox *toolbox) {
    QGCTool::setToolbox(toolbox);
    QQmlEngine::setObjectOwnership(this, QQmlEngine::CppOwnership);
    qmlRegisterUncreatableType<AntennaController>("QGroundControl.antennaController", 1, 0, "AntennaController", "Reference only");
}

void AntennaController::resetAccessSettings() {
    if (_address != _defaultAddress) {
        _address = _defaultAddress;
        emit addressChanged();
    }

    if (_port != _defaultPort) {
        _port = _defaultPort;
        emit portChanged();
    }

    if (_login != _defaultLogin) {
        _login = _defaultLogin;
        emit loginChanged();
    }

    if (_password != _defaultPassword) {
        _password = _defaultPassword;
        emit passwordChanged();
    }

    qCDebug(AntennaControllerLog) << "access settings are set to default";

    _saveSettings();
}

void AntennaController::resetConfiguration() {
    if (_minAngle != _defaultMinAngle) {
        _minAngle = _defaultMinAngle;
        emit minAngleChanged();
    }

    if (_maxAngle != _defaultMaxAngle) {
        _maxAngle = _defaultMaxAngle;
        emit maxAngleChanged();
    }

    qCDebug(AntennaControllerLog) << "configuration is set to default";

    _saveSettings();
}

void AntennaController::disableEncryption() {
    if (_isBusy) {
        qCDebug(AntennaControllerLog) << "Can not disable encryption. Antenna controller is busy.";
        return;
    }

    const QString profilesApi = "api/v1/rx/profiles";

    _sendGetCommand(profilesApi, [this](const QByteArray& response) {
        qint32 profileId = 0;
        if (!_parseActiveProfile(response, profileId)) {
            return;
        }

        qCDebug(AntennaControllerLog) << "RX profiles: active_profile =" << profileId;

        QJsonObject txRequest;
        txRequest["key_type"]   = 0;
        txRequest["aes_action"] = 1;
        txRequest["key"]        = "";

        const QString txApi = "api/v1/tx/encryption";
        const QByteArray txBuffer = QJsonDocument(txRequest).toJson(QJsonDocument::Compact);

        qCDebug(AntennaControllerLog) << "Disabling TX encryption. aes_action: 1";

        _sendPatchCommand(txApi, txBuffer, [this, profileId](const QByteArray& txResponse) {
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

            qCDebug(AntennaControllerLog) << "Disabling RX profile encryption. profile_id:" << profileId;

            _sendPatchCommand(rxApi, rxBuffer, [this](const QByteArray& rxResponse) {
                if (!_isRxEncryptionResponseOk(rxResponse)) {
                    _addPinToHistory(QStringLiteral("disable"), true, true, true, false);
                    return;
                }

                _addPinToHistory(QStringLiteral("disable"), true, true, true, true);
                _scheduleEncryptionStatusUpdate();

                qCDebug(AntennaControllerLog) << "Encryption disabled on TX and RX.";
                qgcApp()->showAppSuccessNotification(tr("Encryption Settings"), tr("Encryption disabled on Transmitter and Receiver. Waiting for reboot."));
            }, [this, rxApi](const QString& error) {
                _addPinToHistory(QStringLiteral("disable"), true, true, true, false);
                qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(rxApi).arg(error));
            });
        }, [this, txApi](const QString& error) {
            _addPinToHistory(QStringLiteral("disable"), true, false, false, false);
            qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(txApi).arg(error));
        });
    }, [profilesApi](const QString& error) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 get request error: %2").arg(profilesApi).arg(error));
    });
}

void AntennaController::enableEncryption() {
    if (_isBusy) {
        qCDebug(AntennaControllerLog) << "Can not enable encryption. Antenna controller is busy.";
        return;
    }

    const QString pinString = _getPIN();
    if (pinString == "") {
        qCWarning(AntennaControllerLog) << "invalid PIN:" << _encryptionPin;
        return;
    }

    const QString profilesApi = "api/v1/rx/profiles";

    _sendGetCommand(profilesApi, [this, pinString](const QByteArray& response) {
        qint32 profileId = 0;
        if (!_parseActiveProfile(response, profileId)) {
            return;
        }

        qCDebug(AntennaControllerLog) << "RX profiles: active_profile =" << profileId;

        qCDebug(AntennaControllerLog) << "Enabling encryption. key_type: 0, aes_action: 2";

        QJsonObject rxRequest;
        rxRequest["key_type"]   = 0;
        rxRequest["aes_action"] = 2;
        rxRequest["key"]        = pinString;

        const QByteArray rxBuffer = QJsonDocument(rxRequest).toJson(QJsonDocument::Compact);
        const QString rxApi = QStringLiteral("api/v1/rx/profiles/%1/encryption").arg(profileId);

        _sendPatchCommand(rxApi, rxBuffer, [this, pinString](const QByteArray& rxResponse) {
            if (!_isRxEncryptionResponseOk(rxResponse)) {
                _addPinToHistory(pinString, true, false, true, false);
                return;
            }

            _addPinToHistory(pinString, true, true, true, true);
            _scheduleEncryptionStatusUpdate();

            qCDebug(AntennaControllerLog) << "Encryption enabled on TX and RX. PIN:" << pinString;
            qgcApp()->showAppSuccessNotification(tr("Encryption Settings"), tr("Encryption PIN %1 set on Transmitter and Receiver. Waiting for reboot.").arg(pinString));
        }, [this, pinString, rxApi](const QString& error) {
            _addPinToHistory(pinString, true, false, true, false);
            qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(rxApi).arg(error));
        });
    }, [profilesApi](const QString& error) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 get request error: %2").arg(profilesApi).arg(error));
    });
}

void AntennaController::disableRxEncryption (){
    if (_isBusy) {
        qCDebug(AntennaControllerLog) << "Can not disable encryption. Antenna controller is busy.";
        return;
    }

    const QString profilesApi = "api/v1/rx/profiles";

    _sendGetCommand(profilesApi, [this](const QByteArray& response) {
        qint32 profileId = 0;
        if (!_parseActiveProfile(response, profileId)) {
            return;
        }

        qCDebug(AntennaControllerLog) << "RX profiles: active_profile =" << profileId;

        QJsonObject rxRequest;
        rxRequest["key_type"]   = 0;
        rxRequest["aes_action"] = 1;
        rxRequest["key"]        = "";

        const QByteArray rxBuffer = QJsonDocument(rxRequest).toJson(QJsonDocument::Compact);
        const QString rxApi = QStringLiteral("api/v1/rx/profiles/%1/encryption").arg(profileId);

        qCDebug(AntennaControllerLog) << "Disabling RX profile encryption. profile_id:" << profileId;

        _sendPatchCommand(rxApi, rxBuffer, [this](const QByteArray& rxResponse) {
            if (!_isRxEncryptionResponseOk(rxResponse)) {
                _addPinToHistory(QStringLiteral("disable"), false, false, true, false);
                return;
            }

            _addPinToHistory(QStringLiteral("disable"), false, false, true, true);
            _scheduleEncryptionStatusUpdate();

            qCDebug(AntennaControllerLog) << "Encryption disabled on RX.";
            qgcApp()->showAppSuccessNotification(tr("Encryption Settings"), tr("Encryption disabled for Receiver. Waiting for reboot."));
        }, [this, rxApi](const QString& error) {
            _addPinToHistory(QStringLiteral("disable"), false, false, true, false);
            qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(rxApi).arg(error));
        });
    }, [profilesApi](const QString& error) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 get request error: %2").arg(profilesApi).arg(error));
    });
}

void AntennaController::enableRxEncryption() {
    if (_isBusy) {
        qCDebug(AntennaControllerLog) << "Can not enable encryption. Antenna controller is busy.";
        return;
    }

    const QString pinString = _getPIN();
    if (pinString == "") {
        qCWarning(AntennaControllerLog) << "invalid PIN:" << _encryptionPin;
        return;
    }

    const QString profilesApi = "api/v1/rx/profiles";

    _sendGetCommand(profilesApi, [this, pinString](const QByteArray& response) {
        qint32 profileId = 0;
        if (!_parseActiveProfile(response, profileId)) {
            return;
        }

        qCDebug(AntennaControllerLog) << "RX profiles: active_profile =" << profileId;

        QJsonObject rxRequest;
        rxRequest["key_type"]   = 0;
        rxRequest["aes_action"] = 3;
        rxRequest["key"]        = pinString;

        const QByteArray rxBuffer = QJsonDocument(rxRequest).toJson(QJsonDocument::Compact);
        const QString rxApi = QStringLiteral("api/v1/rx/profiles/%1/encryption").arg(profileId);

        qCDebug(AntennaControllerLog) << "Enabling RX profile encryption. profile_id:" << profileId;

        _sendPatchCommand(rxApi, rxBuffer, [this, pinString](const QByteArray& rxResponse) {
            if (!_isRxEncryptionResponseOk(rxResponse)) {
                _addPinToHistory(pinString, false, false, true, false);
                return;
            }

            _addPinToHistory(pinString, false, false, true, true);
            _scheduleEncryptionStatusUpdate();

            qCDebug(AntennaControllerLog) << "Encryption enabled on RX. PIN:" << pinString;
            qgcApp()->showAppSuccessNotification(tr("Encryption Settings"), tr("Encryption PIN %1 set for Receiver. Waiting for reboot.").arg(pinString));
        }, [this, pinString, rxApi](const QString& error) {
            _addPinToHistory(pinString, false, false, true, false);
            qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(rxApi).arg(error));
        });
    }, [profilesApi](const QString& error) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 get request error: %2").arg(profilesApi).arg(error));
    });
}


void AntennaController::disableTxEncryption() {
    if (_isBusy) {
        qCDebug(AntennaControllerLog) << "Can not disable encryption. Antenna controller is busy.";
        return;
    }

    QJsonObject txRequest;
    txRequest["key_type"]   = 0;
    txRequest["aes_action"] = 1;
    txRequest["key"]        = "";

    const QByteArray txBuffer = QJsonDocument(txRequest).toJson(QJsonDocument::Compact);
    const QString txApi = QStringLiteral("api/v1/tx/encryption");

    qCDebug(AntennaControllerLog) << "Disabling TX encryption.";

    _sendPatchCommand(txApi, txBuffer, [this](const QByteArray& txResponse) {
        if (!_isTxEncryptionResponseOk(txResponse)) {
            _addPinToHistory(QStringLiteral("disable"), true, false, false, false);
            return;
        }

        _addPinToHistory(QStringLiteral("disable"), true, true, false, false);
        _scheduleEncryptionStatusUpdate();

        qCDebug(AntennaControllerLog) << "Encryption disabled on TX.";
        qgcApp()->showAppSuccessNotification(tr("Encryption Settings"), tr("Encryption disabled for Transmitter. Waiting for reboot."));

    }, [this, txApi](const QString& error) {
        _addPinToHistory(QStringLiteral("disable"), true, false, false, false);
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(txApi).arg(error));
    });
}

void AntennaController::enableTxEncryption  (){
    if (_isBusy) {
        qCDebug(AntennaControllerLog) << "Can not enable encryption. Antenna controller is busy.";
        return;
    }

    const QString pinString = _getPIN();
    if (pinString == "") {
        qCWarning(AntennaControllerLog) << "invalid PIN:" << _encryptionPin;
        return;
    }

    QJsonObject txRequest;
    txRequest["key_type"]   = 0;
    txRequest["aes_action"] = 3;
    txRequest["key"]        = pinString;

    const QByteArray txBuffer = QJsonDocument(txRequest).toJson(QJsonDocument::Compact);
    const QString txApi = QStringLiteral("api/v1/tx/encryption");

    qCDebug(AntennaControllerLog) << "Enabling TX profile encryption.";

    _sendPatchCommand(txApi, txBuffer, [this, pinString](const QByteArray& txResponse) {
        if (!_isTxEncryptionResponseOk(txResponse)) {
            _addPinToHistory(pinString, true, false, false, false);
            return;
        }

        _addPinToHistory(pinString, true, true, false, false);
        _scheduleEncryptionStatusUpdate();

        qCDebug(AntennaControllerLog) << "Encryption enabled on TX. PIN:" << pinString;
        qgcApp()->showAppSuccessNotification(tr("Encryption Settings"), tr("Encryption PIN %1 set for Receiver. Waiting for reboot.").arg(pinString));
    }, [this, pinString, txApi](const QString& error) {
        _addPinToHistory(pinString, true, false, false, false);
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("%1 patch request error: %2").arg(txApi).arg(error));
    });
}

void AntennaController::updateEncryptionStatus() {
    _sendGetCommand("api/v1/rx/profiles", [this](const QByteArray& response) {
        _rxEncryptionState = _parseRxEncryptionState(response);
        emit rxEncryptionStateChanged();

        _sendGetCommand("api/v1/tx/config", [this](const QByteArray& txResponse) {
            _txEncryptionState = _parseTxEncryptionState(txResponse);
            emit txEncryptionStateChanged();
        }, [this](const QString& error) {
            _txEncryptionState = EncryptionState::Undefined;
            emit txEncryptionStateChanged();
            qCDebug(AntennaControllerLog) << "TX encryption state failed. error:" << error;
        });
    }, [this](const QString& error) {
        _rxEncryptionState = EncryptionState::Undefined;
        emit rxEncryptionStateChanged();
        qCDebug(AntennaControllerLog) << "RX encryption state failed. error:" << error;

        _sendGetCommand("api/v1/tx/config", [this](const QByteArray& txResponse) {
            _txEncryptionState = _parseTxEncryptionState(txResponse);
            emit txEncryptionStateChanged();
        }, [this](const QString& err2) {
            _txEncryptionState = EncryptionState::Undefined;
            emit txEncryptionStateChanged();
            qCDebug(AntennaControllerLog) << "TX encryption state failed. error:" << err2;
        });
    });
}

QString AntennaController::address() const {
    return _address;
}

quint16 AntennaController::port() const {
    return _port;
}

QString AntennaController::login() const {
    return _login;
}

QString AntennaController::password() const {
    return _password;
}

bool AntennaController::isBusy() const {
    return _isBusy;
}

qint32 AntennaController::minAngle() const {
    return _minAngle;
}

qint32 AntennaController::maxAngle() const {
    return _maxAngle;
}

qint32 AntennaController::currentAngle() const {
    return _currentAngle;
}

qint32 AntennaController::currentAntenna() const {
    return _currentAntenna;
}

QString AntennaController::encryptionPin() const {
    return _encryptionPin;
}

AntennaController::EncryptionState AntennaController::rxEncryptionState () const {
    return _rxEncryptionState;
}

AntennaController::EncryptionState AntennaController::txEncryptionState () const {
    return _txEncryptionState;
}

QVariantList AntennaController::pinHistory() const {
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

void AntennaController::_saveSettings() {
    QSettings settings;
    settings.beginGroup(_settingsGroup);

    settings.setValue(QString(_addressKey), _address);
    settings.setValue(QString(_portKey), _port);
    settings.setValue(QString(_loginKey), _login);
    settings.setValue(QString(_passwordKey), _password);
    settings.setValue(QString(_minAngleKey), _minAngle);
    settings.setValue(QString(_maxAngleKey), _maxAngle);

    _savePinHistory(settings);

    qCDebug(AntennaControllerLog) << "settings saved";
}

void AntennaController::_loadSettings() {
    QSettings settings;
    settings.beginGroup(_settingsGroup);

    QString newAddress = settings.value(_addressKey, _defaultAddress).toString();
    _address = newAddress;
    emit addressChanged();

    bool ok = false;
    quint16 newPort = static_cast<quint16>(settings.value(_portKey, _defaultPort).toUInt(&ok));
    if (ok) {
        _port = newPort;
        emit portChanged();
    }

    QString newLogin = settings.value(_loginKey, _defaultLogin).toString();
    _login = newLogin;
    emit loginChanged();

    QString newPassword = settings.value(_passwordKey, _defaultPassword).toString();
    _password = newPassword;
    emit passwordChanged();

    qint32 newMinAngle = settings.value(_minAngleKey, _defaultMinAngle).toInt(&ok);
    if (ok) {
        _minAngle = newMinAngle;
        emit minAngleChanged();
    }

    qint32 newMaxAngle = settings.value(_maxAngleKey, _defaultMaxAngle).toInt(&ok);
    if (ok) {
        _maxAngle = newMaxAngle;
        emit maxAngleChanged();
    }

    _loadPinHistory(settings);

    qCDebug(AntennaControllerLog) << "settings loaded";
}

void AntennaController::_sendCommand(const QString& apiAddress, const QByteArray& bytes, std::function<void(const QByteArray& response)> callback, std::function<void(const QString& error)> errorCallback) {
    if (_isBusy) {
        qCDebug(AntennaControllerLog) << "Sending command request failed. Waiting for response.";
        return;
    }

    _isBusy = true;
    emit isBusyChanged();

    QNetworkRequest request = _createRequest(apiAddress);
    QNetworkReply *reply = m_networkManager.post(request, bytes);
    _connectReply(reply, callback, errorCallback);
}

void AntennaController::_sendGetCommand(const QString& apiAddress, std::function<void(const QByteArray& response)> callback, std::function<void(const QString& error)> errorCallback) {
    if (_isBusy) {
        qCDebug(AntennaControllerLog) << "Sending command request failed. Waiting for response.";
        return;
    }

    _isBusy = true;
    emit isBusyChanged();

    QNetworkRequest request = _createRequest(apiAddress);
    QNetworkReply *reply = m_networkManager.get(request);
    _connectReply(reply, callback, errorCallback);
}

void AntennaController::_sendPatchCommand(const QString& apiAddress, const QByteArray& bytes, std::function<void(const QByteArray& response)> callback, std::function<void(const QString& error)> errorCallback) {
    if (_isBusy) {
        qCDebug(AntennaControllerLog) << "Sending PATCH request failed. Waiting for response.";
        return;
    }

    _isBusy = true;
    emit isBusyChanged();

    QNetworkRequest request = _createRequest(apiAddress);
    QNetworkReply *reply = m_networkManager.sendCustomRequest(request, "PATCH", bytes);
    _connectReply(reply, callback, errorCallback);
}

void AntennaController::_getDeviceSettings(std::function<void(const QByteArray& response)> callback) {
    if (_isBusy) {
        qCDebug(AntennaControllerLog) << "Sending get device settings request failed. Waiting for response.";
        return;
    }

    _isBusy = true;
    emit isBusyChanged();

    QNetworkRequest request = _createRequest("api/v1/device/config");
    request.setTransferTimeout(_antennaSettingRequestTimeout);
    QNetworkReply* reply = m_networkManager.get(request);
    _connectReply(reply, callback);
}

QNetworkRequest AntennaController::_createRequest(const QString& apiAddress) {
    const QUrl url(QString("http://%1:%2/" + apiAddress).arg(_address).arg(_port));

    qCDebug(AntennaControllerLog) << "Creating request. url:" << url;

    const QString concatenated = _login + ":" + _password;

    QNetworkRequest request(url);
    request.setTransferTimeout(_requestTimeout);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", "Basic " + concatenated.toUtf8().toBase64());

    return request;
}

bool AntennaController::_parseActiveProfile(const QByteArray& response, qint32& outId) {
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(response, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qCWarning(AntennaControllerLog) << "RX profiles: failed to parse response:" << parseError.errorString() << "raw:" << response;
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("rx/profiles: Failed to parse response."));
        return false;
    }

    const QJsonObject root = doc.object();
    if (!root.value(QStringLiteral("ok")).toBool(false)) {
        const QJsonObject error = root.value(QStringLiteral("error")).toObject();
        qCWarning(AntennaControllerLog)
            << "RX profiles request failed."
            << "request_id:" << root.value(QStringLiteral("request_id")).toString()
            << "code:"       << error.value(QStringLiteral("code")).toString()
            << "message:"    << error.value(QStringLiteral("message")).toString();
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("rx/profiles: returned not 'ok'."));
        return false;
    }

    const QJsonObject data = root.value(QStringLiteral("data")).toObject();
    const QJsonValue profileValue = data.value(QStringLiteral("active_profile"));
    if (!profileValue.isDouble()) {
        qCWarning(AntennaControllerLog) << "RX profiles: 'active_profile' missing or not a number";
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("rx/profiles: 'active_profile' missing or not a number."));
        return false;
    }

    const qint32 profileId = profileValue.toInt(-1);

    if (profileId < 0 || profileId > 63) {
        qCWarning(AntennaControllerLog) << "RX profiles: invalid active_profile:" << profileValue.toVariant();
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("rx/profiles: invalid active_profile: %1").arg(profileValue.toVariant().toString()));
        return false;
    }

    outId = profileId;

    return true;
}

bool AntennaController::_isTxEncryptionResponseOk(const QByteArray& response) {
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(response, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qCWarning(AntennaControllerLog) << "TX encryption: failed to parse response:" << parseError.errorString() << "raw:" << response;
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("tx/encryption: failed to parse response"));
        return false;
    }

    const QJsonObject root = doc.object();
    if (!root.value(QStringLiteral("ok")).toBool(false)) {
        const QJsonObject error = root.value(QStringLiteral("error")).toObject();
        qCWarning(AntennaControllerLog)
            << "TX encryption request failed:"
            << "request_id:" << root.value(QStringLiteral("request_id")).toString()
            << "code:"       << error.value(QStringLiteral("code")).toString()
            << "message:"    << error.value(QStringLiteral("message")).toString();
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("tx/encryption: returned not 'ok'"));
        return false;
    }

    const QString txState = root.value(QStringLiteral("data")).toObject().value(QStringLiteral("state")).toString();
    if (txState != QLatin1String("accepted")) {
        qCDebug(AntennaControllerLog) << "TX encryption: unexpected state:" << txState;
    }

    return true;
}

bool AntennaController::_isRxEncryptionResponseOk(const QByteArray& response) {
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(response, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qCWarning(AntennaControllerLog) << "RX encryption: failed to parse response:" << parseError.errorString() << "raw:" << response;
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("rx/profiles/encryption: failed to parse response"));
        return false;
    }

    const QJsonObject root = doc.object();
    if (!root.value(QStringLiteral("ok")).toBool(false)) {
        const QJsonObject error = root.value(QStringLiteral("error")).toObject();
        qCWarning(AntennaControllerLog)
            << "RX encryption request failed:"
            << "request_id:" << root.value(QStringLiteral("request_id")).toString()
            << "code:"       << error.value(QStringLiteral("code")).toString()
            << "message:"    << error.value(QStringLiteral("message")).toString();
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("rx/profiles/encryption: returned not 'ok'"));
        return false;
    }

    const QJsonObject operation = root.value(QStringLiteral("operation")).toObject();
    qCDebug(AntennaControllerLog)
        << "RX response accepted."
        << "operation_id:"    << operation.value(QStringLiteral("id")).toString()
        << "operation_state:" << operation.value(QStringLiteral("state")).toString()
        << "requires_reboot:" << operation.value(QStringLiteral("requires_reboot")).toBool(false);

    return true;
}

AntennaController::EncryptionState AntennaController::_parseTxEncryptionState(const QByteArray& response) {
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(response, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qCWarning(AntennaControllerLog) << "TX config: failed to parse response:" << parseError.errorString() << "raw:" << response;
        return EncryptionState::Undefined;
    }

    const QJsonObject root = doc.object();
    if (!root.value(QStringLiteral("ok")).toBool(false)) {
        const QJsonObject error = root.value(QStringLiteral("error")).toObject();
        qCWarning(AntennaControllerLog)
            << "TX config request failed."
            << "request_id:" << root.value(QStringLiteral("request_id")).toString()
            << "code:"       << error.value(QStringLiteral("code")).toString()
            << "message:"    << error.value(QStringLiteral("message")).toString();
        return EncryptionState::Undefined;
    }

    const QJsonObject data = root.value(QStringLiteral("data")).toObject();
    const QJsonValue aesValue = data.value(QStringLiteral("aes_type"));
    if (!aesValue.isDouble()) {
        qCWarning(AntennaControllerLog) << "TX config: 'aes_type' missing or not a number";
        return EncryptionState::Undefined;
    }

    switch (aesValue.toInt(-1)) {
    case 0:  return EncryptionState::Disabled;
    case 1:  return EncryptionState::Enabled;
    default:
        qCDebug(AntennaControllerLog) << "TX config: unexpected aes_type:" << aesValue.toInt();
        return EncryptionState::Undefined;
    }
}

AntennaController::EncryptionState AntennaController::_parseRxEncryptionState(const QByteArray& response) {
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(response, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qCWarning(AntennaControllerLog) << "RX profiles: failed to parse response:" << parseError.errorString() << "raw:" << response;
        return EncryptionState::Undefined;
    }

    const QJsonObject root = doc.object();
    if (!root.value(QStringLiteral("ok")).toBool(false)) {
        const QJsonObject error = root.value(QStringLiteral("error")).toObject();
        qCWarning(AntennaControllerLog)
            << "RX profiles request failed."
            << "request_id:" << root.value(QStringLiteral("request_id")).toString()
            << "code:"       << error.value(QStringLiteral("code")).toString()
            << "message:"    << error.value(QStringLiteral("message")).toString();
        return EncryptionState::Undefined;
    }

    const QJsonObject data = root.value(QStringLiteral("data")).toObject();

    const QJsonValue activeValue = data.value(QStringLiteral("active_profile"));
    if (!activeValue.isDouble()) {
        qCWarning(AntennaControllerLog) << "RX profiles: 'active_profile' missing or not a number";
        return EncryptionState::Undefined;
    }

    const int activeProfileId = activeValue.toInt(-1);
    if (activeProfileId < 0) {
        qCWarning(AntennaControllerLog) << "RX profiles: invalid active_profile:" << activeValue.toVariant();
        return EncryptionState::Undefined;
    }

    const QJsonArray profiles = data.value(QStringLiteral("profiles")).toArray();
    if (profiles.isEmpty()) {
        qCWarning(AntennaControllerLog) << "RX profiles: 'profiles' array is missing or empty";
        return EncryptionState::Undefined;
    }

    for (const QJsonValue& v : profiles) {
        if (!v.isObject()) continue;
        const QJsonObject profile = v.toObject();
        if (profile.value(QStringLiteral("profile_id")).toInt(-1) != activeProfileId) continue;

        const QJsonValue aesValue = profile.value(QStringLiteral("aes_type"));
        if (!aesValue.isDouble()) {
            qCWarning(AntennaControllerLog) << "RX profiles: 'aes_type' missing on active profile" << activeProfileId;
            return EncryptionState::Undefined;
        }

        switch (aesValue.toInt(-1)) {
        case 0:  return EncryptionState::Disabled;
        case 1:  return EncryptionState::Enabled;
        default:
            qCDebug(AntennaControllerLog) << "RX profiles: unexpected aes_type:" << aesValue.toInt() << "on active profile" << activeProfileId;
            return EncryptionState::Undefined;
        }
    }

    qCWarning(AntennaControllerLog) << "RX profiles: active profile" << activeProfileId << "not found in 'profiles' array";
    return EncryptionState::Undefined;
}

QString AntennaController::_getPIN() {
    if (_encryptionPin.isEmpty()) {
        const qint32 pin = QRandomGenerator::global()->bounded(10000, 100000);
        _encryptionPin = QString::number(pin);
        emit encryptionPinChanged();
    }

    static const QRegularExpression pinRe(QStringLiteral("^[0-9]{5}$"));
    if (!pinRe.match(_encryptionPin).hasMatch()) {
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("PIN must consist of exactly 5 digits, got: '%1'").arg(_encryptionPin));
        return QString();
    }

    return _encryptionPin;
}

void AntennaController::_scheduleEncryptionStatusUpdate() {
    qCDebug(AntennaControllerLog) << "Scheduling encryption status update in" << _encryptionStatusUpdateDelayMs << "ms";
    _encryptionStatusUpdateTimer.stop();
    _isBusy = true;
    emit isBusyChanged();
    _encryptionStatusUpdateTimer.start();
}

void AntennaController::_encryptionStatusUpdateTimeout() {
    qCDebug(AntennaControllerLog) << "Encryption status update timer fired, requesting status";
    _isBusy = false;
    updateEncryptionStatus();
}

void AntennaController::_addPinToHistory(const QString& pin, bool txAttempted, bool txOk, bool rxAttempted, bool rxOk) {
    if (pin.isEmpty()) return;

    _pinHistory.prepend({ pin, QDateTime::currentDateTime(), txAttempted, txOk, rxAttempted, rxOk });
    while (_pinHistory.size() > _pinHistoryMaxSize) {
        _pinHistory.removeLast();
    }
    _saveSettings();
    emit pinHistoryChanged();

    qCDebug(AntennaControllerLog)
        << "PIN history: added" << pin
        << "TX" << (txAttempted ? (txOk ? "ok" : "fail") : "-")
        << "RX" << (rxAttempted ? (rxOk ? "ok" : "fail") : "-");
}

void AntennaController::_savePinHistory(QSettings& settings) {
    settings.beginWriteArray(QStringLiteral("pinHistory"), _pinHistory.size());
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

void AntennaController::_loadPinHistory(QSettings& settings) {
    _pinHistory.clear();

    const int size = settings.beginReadArray(QStringLiteral("pinHistory"));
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
            qCWarning(AntennaControllerLog) << "PIN history: skipping invalid entry at index" << i;
            continue;
        }
        _pinHistory.append(e);
    }
    settings.endArray();

    emit pinHistoryChanged();
    qCDebug(AntennaControllerLog) << "PIN history loaded, entries:" << _pinHistory.size();
}

void AntennaController::_onAntennaSelectionUpdateTimeout() {
    _getDeviceSettings([this](const QByteArray& response) {
        _onSettingRequestGetAntennaID(response);
    });
    _antennaSelectionUpdateTimer.start();
}

void AntennaController::_connectReply(QNetworkReply* reply, std::function<void(const QByteArray& response)> callback, std::function<void(const QString& error)> errorCallback) {
    QObject::connect(reply, &QNetworkReply::finished, [this, reply, callback, errorCallback]() {
        _isBusy = false;

        if (reply->error() == QNetworkReply::NoError) {
            QByteArray response = reply->readAll();
            qCDebug(AntennaControllerLog) << "Request success:" << response;
            if (callback) {
                callback(response);
            }
        } else {
            qCDebug(AntennaControllerLog) << "Request error:" << reply->errorString();
            if (errorCallback) {
                errorCallback(reply->errorString());
            }
        }

        reply->deleteLater();

        if (_isBusy == false) {
            emit isBusyChanged();
        }
    });

    QObject::connect(reply, &QNetworkReply::errorOccurred, [](QNetworkReply::NetworkError code) {
        if (code == QNetworkReply::TimeoutError) {
            qCDebug(AntennaControllerLog) << "Request timeout";
        } else {
            qCDebug(AntennaControllerLog) << "Request network error:" << code;
        }
    });
}

bool AntennaController::_isValidIP(const QString &ipString) {
    QHostAddress address;
    return address.setAddress(ipString);
}

void AntennaController::_onSettingRequestGetAntennaID(const QByteArray& bytes) {
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(bytes, &err);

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
        << voltageValue.toBool()
        << "-> antenna index =" << antennaIndex;

    if (_currentAntenna != antennaIndex) {
        _currentAntenna = antennaIndex;
        emit currentAntennaChanged();
    }
}
