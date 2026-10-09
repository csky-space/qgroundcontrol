#include "DataLossTransport.h"

#include <QLoggingCategory>

TcpDataLossTransport::TcpDataLossTransport(QObject* parent)
    : DataLossTransport(parent) {}

bool TcpDataLossTransport::open(const QString& address, quint16 port) {
    if (!_socket) {
        _socket = new QTcpSocket(this);

        connect(_socket, &QTcpSocket::readyRead, this, &DataLossTransport::readyRead);
        connect(_socket, &QTcpSocket::disconnected, this, &DataLossTransport::disconnected);
        connect(_socket, &QTcpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
            emit errorOccurred(_socket->errorString());
        });
    }

    _socket->connectToHost(address, port);
    if (!_socket->waitForConnected(5000)) {
        return false;
    }
    return true;
}

void TcpDataLossTransport::close() {
    if (!_socket) return;

    if (_socket->state() != QAbstractSocket::UnconnectedState) {
        _socket->flush();
        _socket->disconnectFromHost();
        if (_socket->state() != QAbstractSocket::UnconnectedState) {
            _socket->waitForDisconnected(2000);
        }
    }
}

qint64 TcpDataLossTransport::write(const QByteArray& data) {
    if (!_socket) return -1;
    return _socket->write(data);
}

QByteArray TcpDataLossTransport::readAll() {
    if (!_socket) return {};
    return _socket->readAll();
}

bool TcpDataLossTransport::isOpen() const {
    return _socket && _socket->state() == QAbstractSocket::ConnectedState;
}

QString TcpDataLossTransport::errorString() const {
    return _socket ? _socket->errorString() : QStringLiteral("no socket");
}

QString TcpDataLossTransport::localAddress() const {
    return _socket ? _socket->localAddress().toString() : QString();
}

quint16 TcpDataLossTransport::localPort() const {
    return _socket ? _socket->localPort() : 0;
}

void TcpDataLossTransport::setLowLatency(bool enabled) {
    if (_socket) {
        _socket->setSocketOption(QAbstractSocket::LowDelayOption, enabled);
    }
}

void TcpDataLossTransport::flush() {
    if (_socket) _socket->flush();
}



UdpDataLossTransport::UdpDataLossTransport(QObject* parent)
    : DataLossTransport(parent) {}

bool UdpDataLossTransport::open(const QString& address, quint16 port) {
    _destAddr = QHostAddress(address);
    if (_destAddr.isNull()) {
        return false;
    }
    _destPort = port;

    if (!_socket) {
        _socket = new QUdpSocket(this);

        connect(_socket, &QUdpSocket::readyRead, this, &DataLossTransport::readyRead);
        connect(_socket, &QUdpSocket::errorOccurred, this, [this](QAbstractSocket::SocketError) {
            emit errorOccurred(_socket->errorString());
        });
    }

    if (_socket->state() != QAbstractSocket::BoundState) {
        if (!_socket->bind(QHostAddress::AnyIPv4, 0, QUdpSocket::ShareAddress)) {
            return false;
        }
    }

    _opened = true;
    return true;
}

void UdpDataLossTransport::close() {
    if (_socket) {
        _socket->close();
    }
    if (_opened) {
        _opened = false;
        emit disconnected();
    }
}

qint64 UdpDataLossTransport::write(const QByteArray& data) {
    if (!_socket || _destAddr.isNull()) return -1;
    return _socket->writeDatagram(data, _destAddr, _destPort);
}

QByteArray UdpDataLossTransport::readAll() {
    QByteArray result;
    if (!_socket) return result;

    while (_socket->hasPendingDatagrams()) {
        QByteArray datagram;
        datagram.resize(int(_socket->pendingDatagramSize()));
        _socket->readDatagram(datagram.data(), datagram.size());
        result.append(datagram);
    }
    return result;
}

bool UdpDataLossTransport::isOpen() const {
    return _opened && _socket;
}

QString UdpDataLossTransport::errorString() const {
    return _socket ? _socket->errorString() : QStringLiteral("no socket");
}

QString UdpDataLossTransport::localAddress() const {
    return _socket ? _socket->localAddress().toString() : QString();
}

quint16 UdpDataLossTransport::localPort() const {
    return _socket ? _socket->localPort() : 0;
}

void UdpDataLossTransport::setLowLatency(bool enabled) {
    if (_socket) {
        _socket->setSocketOption(QAbstractSocket::LowDelayOption, enabled);
    }
}

void UdpDataLossTransport::flush() {

}
