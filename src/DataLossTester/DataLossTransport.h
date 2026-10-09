#ifndef DATA_LOSS_TRANSPORT_H
#define DATA_LOSS_TRANSPORT_H

#include <QObject>
#include <QString>
#include <QByteArray>
#include <QTcpSocket>
#include <QUdpSocket>
#include <QHostAddress>

class DataLossTransport : public QObject {
    Q_OBJECT

public:
    explicit DataLossTransport(QObject* parent = nullptr) : QObject(parent) {}
    virtual ~DataLossTransport() = default;

    virtual bool open(const QString& address, quint16 port) = 0;

    virtual void close() = 0;

    virtual qint64 write(const QByteArray& data) = 0;

    virtual QByteArray readAll() = 0;

    virtual bool    isOpen() const      = 0;
    virtual QString errorString() const = 0;
    virtual QString localAddress() const = 0;
    virtual quint16 localPort() const    = 0;

    virtual void setLowLatency(bool enabled) = 0;
    virtual void flush() = 0;

    virtual QString transportName() const = 0;

signals:
    void readyRead();
    void disconnected();
    void errorOccurred(const QString& errorString);
};

class TcpDataLossTransport : public DataLossTransport {
    Q_OBJECT

public:
    explicit TcpDataLossTransport(QObject* parent = nullptr);

    bool     open(const QString& address, quint16 port) override;
    void     close() override;
    qint64   write(const QByteArray& data) override;
    QByteArray readAll() override;
    bool     isOpen() const override;
    QString  errorString() const override;
    QString  localAddress() const override;
    quint16  localPort() const override;
    void     setLowLatency(bool enabled) override;
    void     flush() override;

    QString  transportName() const override { return QStringLiteral("TCP"); }

private:
    QTcpSocket* _socket = nullptr;
};

class UdpDataLossTransport : public DataLossTransport {
    Q_OBJECT

public:
    explicit UdpDataLossTransport(QObject* parent = nullptr);

    bool     open(const QString& address, quint16 port) override;
    void     close() override;
    qint64   write(const QByteArray& data) override;
    QByteArray readAll() override;
    bool     isOpen() const override;
    QString  errorString() const override;
    QString  localAddress() const override;
    quint16  localPort() const override;
    void     setLowLatency(bool enabled) override;
    void     flush() override;

    QString  transportName() const override { return QStringLiteral("UDP"); }

private:
    QUdpSocket*  _socket    = nullptr;
    QHostAddress _destAddr  = {};
    quint16      _destPort  = 0;
    bool         _opened    = false;
};

#endif // DATA_LOSS_TRANSPORT_H
