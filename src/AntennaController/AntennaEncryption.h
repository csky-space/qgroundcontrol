#ifndef ANTENNA_ENCRYPTION_H
#define ANTENNA_ENCRYPTION_H

#include <QObject>
#include <QTimer>
#include <QVariant>
#include <QSettings>
#include <QDateTime>

#include "QGCLoggingCategory.h"

Q_DECLARE_LOGGING_CATEGORY(AntennaEncryptionLog)

class AntennaEncryption : public QObject {
    Q_OBJECT

public:
    enum class EncryptionState : quint32 {
        Disabled = 0,
        Enabled,
        Undefined
    };
    Q_ENUM(EncryptionState)

    AntennaEncryption(QObject* parent);

    Q_PROPERTY(QString         pin           READ pin           WRITE setPin    NOTIFY pinChanged)
    Q_PROPERTY(EncryptionState rxState       READ rxState                       NOTIFY rxStateChanged)
    Q_PROPERTY(EncryptionState txState       READ txState                       NOTIFY txStateChanged)
    Q_PROPERTY(bool            isLocked      READ isLocked                      NOTIFY isLockedChanged)
    Q_PROPERTY(QVariantList    pinHistory    READ pinHistory                    NOTIFY pinHistoryChanged)

    Q_INVOKABLE void disableEncryption   ();
    Q_INVOKABLE void enableEncryption    ();
    Q_INVOKABLE void disableRxEncryption ();
    Q_INVOKABLE void enableRxEncryption  ();
    Q_INVOKABLE void disableTxEncryption ();
    Q_INVOKABLE void enableTxEncryption  ();
    Q_INVOKABLE void updateStatus        ();

    void setPin(QString pin);

    QString         pin        () const { return _pin; }
    EncryptionState rxState    () const { return _rxState; }
    EncryptionState txState    () const { return _txState; }
    bool            isLocked   () const { return _isLocked; }
    QVariantList    pinHistory () const;

signals:
    void pinChanged();
    void rxStateChanged();
    void txStateChanged();
    void isLockedChanged();
    void pinHistoryChanged();

private:
    struct PinHistoryEntry {
        QString   pin;
        QDateTime timestamp;
        bool      txAttempted = false;
        bool      txOk        = false;
        bool      rxAttempted = false;
        bool      rxOk        = false;
    };

    QString         _pin      = "";
    EncryptionState _rxState  = EncryptionState::Undefined;
    EncryptionState _txState  = EncryptionState::Undefined;
    bool            _isLocked = false;

    static const int       _pinHistoryMaxSize = 20;
    QList<PinHistoryEntry> _pinHistory;

    QTimer _statusUpdateTimer;
    static inline const qint32 _statusUpdateDelayMs = 30000;

    QString _getValidatedPIN();
    void _addPinToHistory(const QString& pin, bool txAttempted, bool txOk, bool rxAttempted, bool rxOk);
    void _loadPinHistory();
    void _savePinHistory();

    bool _isTxEncryptionResponseOk(const QByteArray& response);
    bool _isRxEncryptionResponseOk(const QByteArray& response);
    EncryptionState _parseTxState(const QByteArray& response);
    EncryptionState _parseRxState(const QByteArray& response);

    void _scheduleStatusUpdate();

private slots:
    void _onStatusUpdateTimeout();

private:
    static inline const char* _settingsGroup = "AntennaEncryption";
    static inline const char* _pinHistoryKey = "pinHistory";
};

#endif // ANTENNA_ENCRYPTION_H
