#ifndef ANTENNA_API_H
#define ANTENNA_API_H

#include <QObject>
#include <QNetworkAccessManager>

#include "QGCLoggingCategory.h"

Q_DECLARE_LOGGING_CATEGORY(AntennaAPILog)

class AntennaAPI : public QObject {
    Q_OBJECT

public:
    template <typename T>
    using CallbackT = std::function<void(T)>;
    using Callback = CallbackT<const QByteArray&>;
    using ErrorHandler = CallbackT<const QString&>;

    AntennaAPI(QObject* parent);

    Q_PROPERTY(bool isBusy    READ isBusy    NOTIFY isBusyChanged)

    bool isBusy () const { return _isBusy; }

    void get   (const QString& endpoint, Callback cb = nullptr, ErrorHandler onError = nullptr);
    void post  (const QString& endpoint, const QByteArray& data, Callback cb = nullptr, ErrorHandler onError = nullptr);
    void patch (const QString& endpoint, const QByteArray& data, Callback cb = nullptr, ErrorHandler onError = nullptr);

    void getDeviceSettings(Callback cb, ErrorHandler onError = nullptr);
    void getActiveProfile(CallbackT<quint32> cb, ErrorHandler onError = nullptr);

signals:
    void isBusyChanged();

private:
    static inline const quint32 _requestTimeout = 3000;

    QNetworkAccessManager m_networkManager;

    bool _isBusy = false;

    QNetworkRequest _createRequest(const QString& apiAddress) const;
    void _connectReply(QNetworkReply* reply, Callback cb = nullptr, ErrorHandler onError = nullptr);

    // returns id of active profile. -1 is return in case of an error
    qint32 _parseActiveProfile(const QByteArray& response) const;
};

#endif // ANTENNA_API_H