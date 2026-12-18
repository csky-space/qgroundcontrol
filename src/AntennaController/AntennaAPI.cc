#include "AntennaAPI.h"

#include <QNetworkReply>

#include "QGCApplication.h"
#include "AntennaController.h"
#include "AntennaSettings.h"

QGC_LOGGING_CATEGORY(AntennaAPILog, "AntennaAPILog")

AntennaAPI::AntennaAPI(QObject* parent) :
    QObject(parent) {}

void AntennaAPI::get(const QString& endpoint, Callback cb, ErrorHandler onError) {
    if (_isBusy) {
        qCDebug(AntennaAPILog) << "Sending command request failed. Waiting for response.";
        return;
    }

    _isBusy = true;
    emit isBusyChanged();

    QNetworkRequest request = _createRequest(endpoint);
    QNetworkReply *reply = m_networkManager.get(request);
    _connectReply(reply, cb, onError);
}

void AntennaAPI::post(const QString& endpoint, const QByteArray& data, Callback cb, ErrorHandler onError) {
    if (_isBusy) {
        qCDebug(AntennaAPILog) << "Sending command request failed. Waiting for response.";
        return;
    }

    _isBusy = true;
    emit isBusyChanged();

    QNetworkRequest request = _createRequest(endpoint);
    QNetworkReply *reply = m_networkManager.post(request, data);
    _connectReply(reply, cb, onError);
}

void AntennaAPI::patch(const QString& endpoint, const QByteArray& data, Callback cb, ErrorHandler onError) {
    if (_isBusy) {
        qCDebug(AntennaAPILog) << "Sending PATCH request failed. Waiting for response.";
        return;
    }

    _isBusy = true;
    emit isBusyChanged();

    QNetworkRequest request = _createRequest(endpoint);
    QNetworkReply *reply = m_networkManager.sendCustomRequest(request, "PATCH", data);
    _connectReply(reply, cb, onError);
}


void AntennaAPI::getDeviceSettings(Callback cb, ErrorHandler onError) {
    if (_isBusy) {
        qCDebug(AntennaAPILog) << "Sending get device settings request failed. Waiting for response.";
        return;
    }

    _isBusy = true;
    emit isBusyChanged();

    QNetworkRequest request = _createRequest("api/v1/device/config");
    request.setTransferTimeout(_requestTimeout);
    QNetworkReply* reply = m_networkManager.get(request);
    _connectReply(reply, cb);
}

void AntennaAPI::getActiveProfile(CallbackT<quint32> cb, ErrorHandler onError) {
    get("api/v1/rx/profiles", [this, cb, onError](const QByteArray& response) {
        qint32 profileId = _parseActiveProfile(response);
        if (profileId >= 0) {
            cb(static_cast<quint32>(profileId));
        } else {
            onError("Failed to parse active profile id.");
        }
    }, onError);
}

QNetworkRequest AntennaAPI::_createRequest(const QString& endpoint) const {
    AntennaSettings* settings = qgcApp()->toolbox()->antennaController()->settings();
    const QUrl url(QString("http://%1:%2/" + endpoint).arg(settings->address()).arg(settings->port()));

    qCDebug(AntennaAPILog) << "Creating request. url:" << url;

    QNetworkRequest request(url);
    request.setTransferTimeout(_requestTimeout);
    request.setHeader(QNetworkRequest::ContentTypeHeader, "application/json");
    request.setRawHeader("Authorization", settings->getAuthHeader());

    return request;
}

void AntennaAPI::_connectReply(QNetworkReply* reply, Callback cb, ErrorHandler onError) {
    QObject::connect(reply, &QNetworkReply::finished, [this, reply, cb, onError]() {
        _isBusy = false;

        if (reply->error() == QNetworkReply::NoError) {
            QByteArray response = reply->readAll();
            qCDebug(AntennaAPILog) << "Request success:" << response;
            if (cb) {
                cb(response);
            }
        } else {
            qCDebug(AntennaAPILog) << "Request error:" << reply->errorString();
            if (onError) {
                onError(reply->errorString());
            }
        }

        reply->deleteLater();

        if (_isBusy == false) {
            emit isBusyChanged();
        }
    });

    QObject::connect(reply, &QNetworkReply::errorOccurred, [](QNetworkReply::NetworkError code) {
        if (code == QNetworkReply::TimeoutError) {
            qCDebug(AntennaAPILog) << "Request timeout";
        } else {
            qCDebug(AntennaAPILog) << "Request network error:" << code;
        }
    });
}

qint32 AntennaAPI::_parseActiveProfile(const QByteArray& response) const {
    QJsonParseError parseError{};
    const QJsonDocument doc = QJsonDocument::fromJson(response, &parseError);
    if (parseError.error != QJsonParseError::NoError || !doc.isObject()) {
        qCWarning(AntennaAPILog) << "RX profiles: failed to parse response:" << parseError.errorString() << "raw:" << response;
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("rx/profiles: Failed to parse response."));
        return -1;
    }

    const QJsonObject root = doc.object();
    if (!root.value(QStringLiteral("ok")).toBool(false)) {
        const QJsonObject error = root.value(QStringLiteral("error")).toObject();
        qCWarning(AntennaAPILog)
            << "RX profiles request failed."
            << "request_id:" << root.value(QStringLiteral("request_id")).toString()
            << "code:"       << error.value(QStringLiteral("code")).toString()
            << "message:"    << error.value(QStringLiteral("message")).toString();
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("rx/profiles: returned not 'ok'."));
        return -1;
    }

    const QJsonObject data = root.value(QStringLiteral("data")).toObject();
    const QJsonValue profileValue = data.value(QStringLiteral("active_profile"));
    if (!profileValue.isDouble()) {
        qCWarning(AntennaAPILog) << "RX profiles: 'active_profile' missing or not a number";
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("rx/profiles: 'active_profile' missing or not a number."));
        return -1;
    }

    const qint32 profileId = profileValue.toInt(-1);

    if (profileId < 0 || profileId > 63) {
        qCWarning(AntennaAPILog) << "RX profiles: invalid active_profile:" << profileValue.toVariant();
        qgcApp()->showAppErrorNotification(tr("Encryption Settings"), tr("rx/profiles: invalid active_profile: %1").arg(profileValue.toVariant().toString()));
        return -1;
    }

    return profileId;
}
