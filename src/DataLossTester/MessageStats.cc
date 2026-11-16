#include "MessageStats.h"

#include <cmath>

static double percentile(const QVector<double>& sorted, double p) {
    if (sorted.isEmpty()) return 0.0;
    if (p <= 0.0) return sorted.first();
    if (p >= 1.0) return sorted.last();

    const double idx  = p * (sorted.size() - 1);
    const int    lo   = int(std::floor(idx));
    const int    hi   = int(std::ceil(idx));
    const double frac = idx - lo;

    if (lo == hi) return sorted[lo];
    return sorted[lo] * (1.0 - frac) + sorted[hi] * frac;
}

MessageStats::MessageStats(quint32 id, QObject* parent)
    : QObject(parent), _id(id) {}

quint32 MessageStats::id() const {
    return _id;
}

QString MessageStats::name() const {
    return _name;
}

quint32 MessageStats::sent() const {
    return _sent;
}

quint32 MessageStats::received() const {
    return _received;
}

quint32 MessageStats::seqLost() const {
    return _seqLost;
}

quint32 MessageStats::timeouts() const {
    return _timeouts;
}

quint32 MessageStats::unexpected() const {
    return _unexpected;
}

quint32 MessageStats::hashMismatch() const {
    return _hashMismatch;
}

double MessageStats::rttAvgMs() const {
    return _rttCount ? (_rttSumMs / _rttCount) : 0.0;
}

double MessageStats::rttP50Ms() const {
    return _rttP50Ms;
}

double MessageStats::rttP95Ms() const {
    return _rttP95Ms;
}

double MessageStats::rttP99Ms() const {
    return _rttP99Ms;
}

double MessageStats::rttMinMs() const {
    return _rttCount ? _rttMinMs : 0.0;
}

double MessageStats::rttMaxMs() const {
    return _rttMaxMs;
}

void MessageStats::setName(const QString& name) {
    if (_name == name) {
        return;
    }
    _name = name;
    emit nameChanged();
}

void MessageStats::reset() {
    _sent        = 0;
    _received    = 0;
    _seqLost     = 0;
    _timeouts    = 0;
    _unexpected  = 0;
    _hashMismatch = 0;
    _rttSumMs    = 0.0;
    _rttCount    = 0;

    _rttSamples.clear();
    _rttPercentilesValid = false;
    _rttP50Ms = _rttP95Ms = _rttP99Ms = _rttMaxMs = 0.0;
    _rttMinMs = std::numeric_limits<double>::infinity();

    emit sentChanged();
    emit receivedChanged();
    emit seqLostChanged();
    emit timeoutsChanged();
    emit unexpectedChanged();
    emit hashMismatchChanged();
    emit rttAvgMsChanged();
    emit rttPercentilesChanged();
    emit rttMinChanged();
    emit rttMaxChanged();
}

void MessageStats::incrementSent() {
    _sent++;
    emit sentChanged();
}

void MessageStats::incrementReceived() {
    _received++;
    emit receivedChanged();
}

void MessageStats::incrementSeqLost() {
    _seqLost++;
    emit seqLostChanged();
}

void MessageStats::incrementTimeouts() {
    _timeouts++;
    emit timeoutsChanged();
}

void MessageStats::incrementUnexpected() {
    _unexpected++;
    emit unexpectedChanged();
}

void MessageStats::incrementHashMismatch() {
    _hashMismatch++;
    emit hashMismatchChanged();
}

void MessageStats::addRttSample(double ms) {
    _rttSamples.append(ms);
    _rttSumMs += ms;
    _rttCount++;
    _rttPercentilesValid = false;
    emit rttAvgMsChanged();

    if (ms < _rttMinMs) {
        _rttMinMs = ms;
        emit rttMinChanged();
    }

    if (ms > _rttMaxMs) {
        _rttMaxMs = ms;
        emit rttMaxChanged();
    }
}

void MessageStats::finalizeRttStatistics() {
    if (_rttPercentilesValid) {
        return;
    }

    if (_rttSamples.isEmpty()) {
        _rttP50Ms = _rttP95Ms = _rttP99Ms = _rttMinMs = _rttMaxMs = 0.0;
        _rttPercentilesValid = true;
        emit rttPercentilesChanged();
        return;
    }

    QVector<double> sorted = _rttSamples;
    std::sort(sorted.begin(), sorted.end());

    _rttP50Ms = percentile(sorted, 0.50);
    _rttP95Ms = percentile(sorted, 0.95);
    _rttP99Ms = percentile(sorted, 0.99);

    _rttPercentilesValid = true;
    emit rttPercentilesChanged();

    qCDebug(DataLossTesterLog)
        << "RTT stats for" << _id
        << "samples=" << sorted.size()
        << "min=" << _rttMinMs
        << "p50=" << _rttP50Ms
        << "p95=" << _rttP95Ms
        << "p99=" << _rttP99Ms
        << "max=" << _rttMaxMs;
}
