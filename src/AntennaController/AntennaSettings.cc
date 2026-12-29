#include "AntennaSettings.h"

#include <QHostAddress>
#include <QSettings>

QGC_LOGGING_CATEGORY(AntennaSettingsLog, "AntennaSettingsLog")

AntennaSettings::AntennaSettings(QObject* parent) :
    QObject(parent)
{
    connect(this, &AntennaSettings::addressChanged, this, &AntennaSettings::locationChanged);
    connect(this, &AntennaSettings::portChanged, this, &AntennaSettings::locationChanged);
    connect(this, &AntennaSettings::loginChanged, this, &AntennaSettings::authChanged);
    connect(this, &AntennaSettings::passwordChanged, this, &AntennaSettings::authChanged);
    connect(this, &AntennaSettings::locationChanged, this, &AntennaSettings::connectionSettingsChanged);
    connect(this, &AntennaSettings::authChanged, this, &AntennaSettings::connectionSettingsChanged);

    _saveSettingsTimeout.setInterval(_saveSettingsTimeoutInterval);
    _saveSettingsTimeout.setSingleShot(true);
    connect(&_saveSettingsTimeout, &QTimer::timeout, this, &AntennaSettings::_saveSettings);

    _loadSettings();
}

void AntennaSettings::setAddress(QString address) {
    if (!_isValidIP(address)) {
        qCDebug(AntennaSettingsLog) << "Address is not a valid IP:" << address;
        return;
    }
    if (_address == address) {
        emit addressChanged();
        return;
    }
    qCDebug(AntennaSettingsLog) << "Address changed:" << _address << "=>" << address;
    _address = address;
    emit addressChanged();
    _enqueuSave();
}

void AntennaSettings::setPort(quint16 port) {
    if (_port == port) {
        emit portChanged();
        return;
    }
    qCDebug(AntennaSettingsLog) << "Port changed:" << _port << "=>" << port;
    _port = port;
    emit portChanged();
    _enqueuSave();
}

void AntennaSettings::setLogin(QString login) {
    if (_login == login) {
        emit loginChanged();
        return;
    }
    qCDebug(AntennaSettingsLog) << "Login changed:" << _login << "=>" << login;
    _login = login;
    emit loginChanged();
    _enqueuSave();
}

void AntennaSettings::setPassword(QString password) {
    if (_password == password) {
        emit passwordChanged();
        return;
    }
    qCDebug(AntennaSettingsLog) << "Password changed.";
    _password = password;
    emit passwordChanged();
    _enqueuSave();
}

void AntennaSettings::setMinAngle(qint32 angle) {
    if (angle > _maxAngle) {
        angle = _maxAngle;
        qCDebug(AntennaSettingsLog) << "New min angle is clamped to max angle:" << _maxAngle;
    }
    if (angle < _minAngleLimit || angle > _maxAngleLimit) {
        qCDebug(AntennaSettingsLog) << "New min angle is out of range:" << angle;
        angle = std::clamp(angle, _minAngleLimit, _maxAngleLimit);
        qCDebug(AntennaSettingsLog) << "New min angle is clamped to value:" << angle;
    }
    if (_minAngle == angle) {
        emit minAngleChanged();
        return;
    }
    qCDebug(AntennaSettingsLog) << "Min angle changed:" << _minAngle << "=>" << angle;
    _minAngle = angle;
    emit minAngleChanged();
    _enqueuSave();
}

void AntennaSettings::setMaxAngle(qint32 angle) {
    if (angle < _minAngle) {
        angle = _minAngle;
        qCDebug(AntennaSettingsLog) << "New max angle is clamped to min angle:" << _minAngle;
    }
    if (angle < _minAngleLimit || angle > _maxAngleLimit) {
        qCDebug(AntennaSettingsLog) << "New max angle is out of range:" << angle;
        angle = std::clamp(angle, _minAngleLimit, _maxAngleLimit);
        qCDebug(AntennaSettingsLog) << "New max angle clamped to value:" << angle;
    }
    if (_maxAngle == angle) {
        emit maxAngleChanged();
        return;
    }
    qCDebug(AntennaSettingsLog) << "Max angle changed:" << _maxAngle << "=>" << angle;
    _maxAngle = angle;
    emit maxAngleChanged();
    _enqueuSave();
}

void AntennaSettings::reset() {
    resetConnectionSettings();
    resetControlSettings();
}

void AntennaSettings::resetConnectionSettings() {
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

    qCDebug(AntennaSettingsLog) << "Connection settings are set to default";

    _enqueuSave();
}

void AntennaSettings::resetControlSettings() {
    if (_minAngle != _defaultMinAngle) {
        _minAngle = _defaultMinAngle;
        emit minAngleChanged();
    }

    if (_maxAngle != _defaultMaxAngle) {
        _maxAngle = _defaultMaxAngle;
        emit maxAngleChanged();
    }

    qCDebug(AntennaSettingsLog) << "Control settings are set to default";

    _enqueuSave();
}

QByteArray AntennaSettings::getAuthHeader() const {
    const QString concatenated = _login + ":" + _password;
    return "Basic " + concatenated.toUtf8().toBase64();
}

void AntennaSettings::_enqueuSave() {
    _saveSettingsTimeout.start();
}

bool AntennaSettings::_isValidIP(const QString &ipString) {
    QHostAddress address;
    return address.setAddress(ipString);
}

void AntennaSettings::_saveSettings() {
    QSettings settings;
    settings.beginGroup(_settingsGroup);

    settings.setValue(QString(_addressKey), _address);
    settings.setValue(QString(_portKey), _port);
    settings.setValue(QString(_loginKey), _login);
    settings.setValue(QString(_passwordKey), _password);
    settings.setValue(QString(_minAngleKey), _minAngle);
    settings.setValue(QString(_maxAngleKey), _maxAngle);

    qCDebug(AntennaSettingsLog) << "settings saved";
}

void AntennaSettings::_loadSettings() {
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

    qCDebug(AntennaSettingsLog) << "settings loaded";
}
