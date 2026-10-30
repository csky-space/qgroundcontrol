#include "TestRecord.h"

#include <QFile>
#include <QTextStream>
#include <QDateTime>
#include <QStringList>

TestRecord::TestRecord(QObject* parent)
    : QObject(parent) {}

QVariantList TestRecord::messagesStats() const {
    QVariantList list;
    list.reserve(_ordered.size());
    for (auto* s : _ordered) {
        list.append(QVariant::fromValue(s));
    }
    return list;
}

qint32  TestRecord::packetsSent() const {
    return _packetsSent;
}

qint32  TestRecord::packetsReceived() const {
    return _packetsReceived;
}

qint64  TestRecord::bytesSent() const {
    return _bytesSent;
}

qint64  TestRecord::bytesReceived() const {
    return _bytesReceived;
}

qint32  TestRecord::packetsLost() const {
    return _packetsLost;
}

qint32  TestRecord::waitTimeouts() const {
    return _waitTimeouts;
}

qint32  TestRecord::packetsLostBySequence() const {
    return _packetsLostBySequence;
}

double  TestRecord::elapsedSeconds() const {
    return _elapsedSeconds;
}

quint32 TestRecord::unexpectedTotal() const {
    quint32 total = 0;
    for (auto* s : _ordered) {
        total += s->unexpected();
    }
    return total;
}

quint32 TestRecord::hashMismatchTotal() const {
    quint32 total = 0;
    for (auto* s : _ordered) {
        total += s->hashMismatch();
    }
    return total;
}

double TestRecord::packetsSentPerSec() const {
    if (_speedHistory.size() < 2) return 0.0;
    const SpeedSample& a = _speedHistory.first();
    const SpeedSample& b = _speedHistory.last();
    const double dt = (b.timeMs - a.timeMs) / 1000.0;
    return dt > 0.0 ? (b.packetsSent - a.packetsSent) / dt : 0.0;
}

double TestRecord::packetsReceivedPerSec() const {
    if (_speedHistory.size() < 2) return 0.0;
    const SpeedSample& a = _speedHistory.first();
    const SpeedSample& b = _speedHistory.last();
    const double dt = (b.timeMs - a.timeMs) / 1000.0;
    return dt > 0.0 ? (b.packetsReceived - a.packetsReceived) / dt : 0.0;
}

double TestRecord::bytesSentPerSec() const {
    if (_speedHistory.size() < 2) return 0.0;
    const SpeedSample& a = _speedHistory.first();
    const SpeedSample& b = _speedHistory.last();
    const double dt = (b.timeMs - a.timeMs) / 1000.0;
    return dt > 0.0 ? (b.bytesSent - a.bytesSent) / dt : 0.0;
}

double TestRecord::bytesReceivedPerSec() const {
    if (_speedHistory.size() < 2) return 0.0;
    const SpeedSample& a = _speedHistory.first();
    const SpeedSample& b = _speedHistory.last();
    const double dt = (b.timeMs - a.timeMs) / 1000.0;
    return dt > 0.0 ? (b.bytesReceived - a.bytesReceived) / dt : 0.0;
}

int TestRecord::logEntryCount() const {
    return _logEntries.size();
}

MessageStats* TestRecord::getOrCreate(quint32 msgid, const QString& name) {
    auto it = _byId.find(msgid);
    if (it != _byId.end()) {
        if (!name.isEmpty() && it.value()->name().isEmpty()) {
            it.value()->setName(name);
        }
        return it.value();
    }

    auto* stats = new MessageStats(msgid, this);
    if (!name.isEmpty()) {
        stats->setName(name);
    }

    connect(stats, &MessageStats::unexpectedChanged, this,  &TestRecord::unexpectedTotalChanged);
    connect(stats, &MessageStats::hashMismatchChanged, this, &TestRecord::hashMismatchTotalChanged);

    _byId.insert(msgid, stats);
    _ordered.append(stats);

    emit messagesStatsChanged();
    return stats;
}

MessageStats* TestRecord::find(quint32 msgid) const {
    auto it = _byId.find(msgid);
    return it != _byId.end() ? it.value() : nullptr;
}

const QVector<MessageStats*>& TestRecord::all() const {
    return _ordered;
}

void TestRecord::incrementPacketsSent() {
    _packetsSent++;
    emit packetsSentChanged();
}

void TestRecord::incrementPacketsReceived(qint32 count) {
    if (count == 0) {
        return;
    }
    _packetsReceived += count;
    emit packetsReceivedChanged();
}

void TestRecord::addBytesSent(qint64 bytes) {
    if (bytes == 0) {
        return;
    }
    _bytesSent += bytes;
    emit bytesSentChanged();
}

void TestRecord::addBytesReceived(qint64 bytes) {
    if (bytes == 0) {
        return;
    }
    _bytesReceived += bytes;
    emit bytesReceivedChanged();
}

void TestRecord::incrementPacketsLost() {
    _packetsLost++;
    emit packetsLostChanged();
}

void TestRecord::incrementWaitTimeouts() {
    _waitTimeouts++;
    emit waitTimeoutsChanged();
}

void TestRecord::incrementPacketsLostBySequence(qint32 count) {
    if (count == 0) {
        return;
    }
    _packetsLostBySequence += count;
    emit packetsLostBySequenceChanged();
}

void TestRecord::setElapsedSeconds(double s) {
    if (qFuzzyCompare(_elapsedSeconds + 1.0, s + 1.0)){
        return;
    }
    _elapsedSeconds = s;
    emit elapsedSecondsChanged();
}

void TestRecord::recordSpeedSample(qint64 timeMs) {
    _speedHistory.append({ timeMs, _packetsSent, _packetsReceived, _bytesSent, _bytesReceived });
    while (_speedHistory.size() > 1 && (timeMs - _speedHistory.first().timeMs) > _speedWindowMs) {
        _speedHistory.removeFirst();
    }
    emit speedStatsChanged();
}

void TestRecord::reset() {
    _packetsSent = 0;
    _packetsReceived = 0;
    _bytesSent = 0;
    _bytesReceived = 0;
    _packetsLost = 0;
    _waitTimeouts = 0;
    _packetsLostBySequence = 0;
    _elapsedSeconds = 0.0;
    _speedHistory.clear();

    for (auto* s : _ordered) {
        s->reset();
    }

    emit packetsSentChanged();
    emit packetsReceivedChanged();
    emit bytesSentChanged();
    emit bytesReceivedChanged();
    emit packetsLostChanged();
    emit waitTimeoutsChanged();
    emit packetsLostBySequenceChanged();
    emit elapsedSecondsChanged();
    emit unexpectedTotalChanged();
    emit hashMismatchTotalChanged();
    emit speedStatsChanged();
}

void TestRecord::finalizeAll() {
    for (auto* s : _ordered) s->finalizeRttStatistics();
}

void TestRecord::appendLogEntry(LogEntry entry) {
    const bool wasEmpty = _logEntries.isEmpty();
    _logEntries.append(std::move(entry));
    if (wasEmpty) {
        emit logEntryCountChanged();
    }
}

void TestRecord::clearLog() {
    if (_logEntries.isEmpty()) return;
    _logEntries.clear();
    emit logEntryCountChanged();
}

void TestRecord::setConfigSnapshot(const QString& transportName,
                                   const QString& address,
                                   quint16 port,
                                   quint32 packetsPerTest,
                                   quint32 sendInterval,
                                   quint32 waitInterval) {
    _transportName  = transportName;
    _address        = address;
    _port           = port;
    _packetsPerTest = packetsPerTest;
    _sendInterval   = sendInterval;
    _waitInterval   = waitInterval;
    _startedAt      = QDateTime::currentDateTime();
}

// bool TestRecord::saveLogToFile(const QString& filePath) const {
//     if (filePath.isEmpty()) {
//         return false;
//     }

//     QFile file(filePath);
//     if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
//         qCWarning(DataLossTesterLog) << "Cannot open log file:" << filePath << "-" << file.errorString();
//         return false;
//     }

//     QTextStream out(&file);
//     out.setCodec("UTF-8");

//     out << "# DataLossTester log\n";
//     out << "# Started at: "       << _startedAt.toString(Qt::ISODateWithMs) << "\n";
//     out << "# Transport: "        << _transportName << ", Address: "
//         << _address << ":" << _port << "\n";
//     out << "# Packets per test: " << _packetsPerTest << "\n";
//     out << "# Send interval: "    << _sendInterval << " ms\n";
//     out << "# Wait interval: "    << _waitInterval << " ms\n";
//     out << "# Entries: "          << _logEntries.size() << "\n";
//     out << "#\n";
//     out << "# Columns: elapsed_ms\twall_time\tdir\tname\tmsgid\tcmd\tseq\tsize\thash\trtt_ms\tflags\n";

//     for (const LogEntry& e : _logEntries) {
//         out << e.elapsedMs << '\t';
//         out << QDateTime::fromMSecsSinceEpoch(e.wallClockMs).toString(Qt::ISODateWithMs) << '\t';
//         out << (e.isTx ? "TX" : "RX") << '\t';
//         out << e.name << '\t';
//         out << e.msgid << '\t';
//         out << e.commandId << '\t';
//         out << static_cast<int>(e.seq) << '\t';
//         out << e.payloadSize << '\t';
//         out << QStringLiteral("0x%1").arg(e.hash, 16, 16, QChar('0')) << '\t';
//         out << (e.rttMs >= 0.0 ? QString::number(e.rttMs, 'f', 3) : QString()) << '\t';

//         QStringList flags;
//         if (e.hashMismatch) flags << QStringLiteral("HASH_MISMATCH");
//         if (e.unexpected)   flags << QStringLiteral("UNEXPECTED");
//         out << flags.join(QLatin1Char(','));
//         out << '\n';
//     }

//     out.flush();
//     file.close();

//     return true;
// }

static QString csvEscape(const QString& field)
{
    if (field.contains(QLatin1Char(','))
        || field.contains(QLatin1Char('"'))
        || field.contains(QLatin1Char('\n'))
        || field.contains(QLatin1Char('\r'))) {
        QString escaped = field;
        escaped.replace(QLatin1Char('"'), QStringLiteral("\"\""));
        return QLatin1Char('"') + escaped + QLatin1Char('"');
    }
    return field;
}

bool TestRecord::saveLogToFile(const QString& filePath) const
{
    if (filePath.isEmpty()) {
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
        qCWarning(DataLossTesterLog) << "Cannot open log file:" << filePath << "-" << file.errorString();
        return false;
    }

    QTextStream out(&file);
    out.setCodec("UTF-8");

    // BOM нужен Excel для корректного определения UTF-8
    out.setGenerateByteOrderMark(true);

    // ── Шапка ─────────────────────────────────────────────────────
    out << "wall_time,elapsed_ms,dir,name,msgid,command_id,seq,size,hash,rtt_ms,hash_mismatch,unexpected\n";

    // ── Строки ────────────────────────────────────────────────────
    for (const LogEntry& e : _logEntries) {
        out << QDateTime::fromMSecsSinceEpoch(e.wallClockMs).toString(Qt::ISODateWithMs);
        out << ',' << e.elapsedMs;
        out << ',' << (e.isTx ? QLatin1String("TX") : QLatin1String("RX"));
        out << ',' << csvEscape(e.name);
        out << ',' << e.msgid;
        out << ',' << e.commandId;
        out << ',' << static_cast<int>(e.seq);
        out << ',' << e.payloadSize;
        out << ',' << QString::number(e.hash, 16).rightJustified(16, QLatin1Char('0'));
        if (e.rttMs >= 0.0) out << ',' << QString::number(e.rttMs, 'f', 3);
        else                out << ',';
        out << ',' << (e.hashMismatch ? 1 : 0);
        out << ',' << (e.unexpected   ? 1 : 0);
        out << '\n';
    }

    out.flush();
    file.close();

    return true;
}
