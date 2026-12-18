#ifndef ANTENNA_SETTINGS_H
#define ANTENNA_SETTINGS_H

#include <QObject>
#include <QString>
#include <QTimer>
#include <QByteArray>

#include "QGCLoggingCategory.h"

Q_DECLARE_LOGGING_CATEGORY(AntennaSettingsLog)

class AntennaSettings : public QObject {
    Q_OBJECT

public:
    AntennaSettings(QObject* parent);

    Q_PROPERTY(QString address     READ address     WRITE setAddress     NOTIFY addressChanged)
    Q_PROPERTY(quint16 port        READ port        WRITE setPort        NOTIFY portChanged)
    Q_PROPERTY(QString login       READ login       WRITE setLogin       NOTIFY loginChanged)
    Q_PROPERTY(QString password    READ password    WRITE setPassword    NOTIFY passwordChanged)
    Q_PROPERTY(qint32  minAngle    READ minAngle    WRITE setMinAngle    NOTIFY minAngleChanged)
    Q_PROPERTY(qint32  maxAngle    READ maxAngle    WRITE setMaxAngle    NOTIFY maxAngleChanged)

    Q_INVOKABLE void setAddress  (QString address);
    Q_INVOKABLE void setPort     (quint16 port);
    Q_INVOKABLE void setLogin    (QString login);
    Q_INVOKABLE void setPassword (QString password);
    Q_INVOKABLE void setMinAngle (qint32 angle);
    Q_INVOKABLE void setMaxAngle (qint32 angle);

    Q_INVOKABLE void reset();
    Q_INVOKABLE void resetConnectionSettings();
    Q_INVOKABLE void resetControlSettings();

    QString address  () const { return _address; }
    quint16 port     () const { return _port; }
    QString login    () const { return _login; }
    QString password () const { return _password; }
    qint32  minAngle () const { return _minAngle; }
    qint32  maxAngle () const { return _maxAngle; }

    QByteArray getAuthHeader() const;

signals:
    void addressChanged  ();
    void portChanged     ();
    void loginChanged    ();
    void passwordChanged ();
    void minAngleChanged ();
    void maxAngleChanged ();

    // address or port changed
    void locationChanged ();
    // login or password changed
    void authChanged     ();
    // location or auth changed
    void connectionSettingsChanged();

private:
    static inline const QString _defaultAddress  = "192.168.144.2";
    static inline const quint16 _defaultPort     = 8000;
    static inline const QString _defaultLogin    = "Operator";
    static inline const QString _defaultPassword = "167124";
    static inline const qint32  _defaultMinAngle = -165;
    static inline const qint32  _defaultMaxAngle = 165;

    static inline const qint32  _minAngleLimit   = -180;
    static inline const qint32  _maxAngleLimit   = 180;

    QString _address  = _defaultAddress;
    quint16 _port     = _defaultPort;
    QString _login    = _defaultLogin;
    QString _password = _defaultPassword;
    qint32  _minAngle = _defaultMinAngle;
    qint32  _maxAngle = _defaultMaxAngle;

    static inline const qint32  _saveSettingsTimeoutInterval = 500;
    QTimer _saveSettingsTimeout;

    void _enqueuSave ();
    bool _isValidIP  (const QString &ipString);

private slots:
    void _loadSettings();
    void _saveSettings();

private:
    static inline const char* _settingsGroup = "AntennaSettings";
    static inline const char* _addressKey    = "address";
    static inline const char* _portKey       = "port";
    static inline const char* _loginKey      = "login";
    static inline const char* _passwordKey   = "password";
    static inline const char* _minAngleKey   = "minAngle";
    static inline const char* _maxAngleKey   = "maxAngle";
};

#endif // ANTENNA_SETTINGS_H
