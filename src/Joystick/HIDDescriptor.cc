#include "HIDDescriptor.h"

#include <QString>
#include <QtGlobal>

namespace {

struct GlobalState {
    uint32_t usagePage  = 0;
    int      logicalMin = 0;
    int      logicalMax = 0;
    int      reportSize = 0;
    int      reportCount = 0;
    int      reportId   = 0;
};

struct LocalState {
    QVector<uint32_t> usages;    // full 32-bit usage (page << 16 | usage)
    uint32_t usageMin   = 0;
    uint32_t usageMax   = 0;
    bool     hasRange   = false;

    void clear() {
        usages.clear();
        usageMin = usageMax = 0;
        hasRange = false;
    }
};

uint32_t readLE(const uint8_t* d, int pos, int n)
{
    uint32_t v = 0;
    for (int i = 0; i < n; ++i) {
        v |= uint32_t(d[pos + i]) << (8 * i);
    }
    return v;
}

int64_t readLESigned(const uint8_t* d, int pos, int n) {
    uint32_t v = readLE(d, pos, n);
    switch (n) {
    case 1: return int8_t(v);
    case 2: return int16_t(v);
    case 4: return int32_t(v);
    default: return int64_t(v);
    }
}

uint32_t makeUsage(uint32_t page, uint32_t usage) {
    return (page << 16) | (usage & 0xFFFF);
}

} // namespace

bool HIDDescriptor::parse(const QByteArray& data) {
    _reports.clear();
    _hasReportIds = false;
    _axisCount = _buttonCount = _hatCount = 0;
    _isJoystick = false;

    const uint8_t* d = reinterpret_cast<const uint8_t*>(data.constData());
    const int len = data.size();
    int pos = 0;

    GlobalState g;
    LocalState  l;

    QMap<uint8_t, HIDReportInfo> reports;
    QMap<uint8_t, int>           bitOffsets;

    int      collectionDepth = 0;
    uint32_t appUsagePage    = 0;
    uint32_t appUsage        = 0;
    bool     appUsageSet     = false;

    while (pos < len) {
        const uint8_t prefix = d[pos++];
        const int bSize = (prefix & 0x03) == 3 ? 4 : (prefix & 0x03);
        const int bType = (prefix >> 2) & 0x03;
        const int bTag  = (prefix >> 4) & 0x0F;

        if (pos + bSize > len) break;

        const uint32_t uval = bSize ? readLE(d, pos, bSize) : 0;
        const int64_t  sval = bSize ? readLESigned(d, pos, bSize) : 0;
        pos += bSize;

        if (bType == 1) {                          // Global
            switch (bTag) {
            case 0x0: g.usagePage   = uval; break;
            case 0x1: g.logicalMin  = int(sval); break;
            case 0x2: g.logicalMax  = int(sval); break;
            case 0x7: g.reportSize  = int(uval); break;
            case 0x8: g.reportId    = int(uval) & 0xFF; _hasReportIds = true; break;
            case 0x9: g.reportCount = int(uval); break;
            default: break;
            }
        } else if (bType == 2) {                   // Local
            switch (bTag) {
            case 0x0: {                            // Usage
                const uint32_t u = (bSize == 4) ? uval : makeUsage(g.usagePage, uval);
                l.usages.append(u);
                break;
            }
            case 0x1: l.usageMin = (bSize == 4) ? uval : makeUsage(g.usagePage, uval); l.hasRange = true; break;
            case 0x2: l.usageMax = (bSize == 4) ? uval : makeUsage(g.usagePage, uval); l.hasRange = true; break;
            default: break;
            }
        } else if (bType == 0) {                   // Main
            switch (bTag) {
            case 0x8: {                            // Input
                if (l.hasRange && l.usageMax >= l.usageMin) {
                    for (uint32_t u = l.usageMin; u <= l.usageMax; ++u) {
                        l.usages.append(u);
                        if (l.usages.size() > g.reportCount * 2) break;
                    }
                }

                const uint8_t rid = uint8_t(g.reportId);
                if (!reports.contains(rid)) {
                    HIDReportInfo ri;
                    ri.reportId = rid;
                    reports[rid] = ri;
                    bitOffsets[rid] = 0;
                }
                HIDReportInfo& ri = reports[rid];
                int& bitOff = bitOffsets[rid];

                const bool isConst = (uval & 0x01) != 0;
                const bool isVar   = (uval & 0x02) != 0;

                const int count = g.reportCount;
                const int size  = g.reportSize;
                if (count <= 0 || size <= 0) {
                    l.clear();
                    break;
                }

                for (int i = 0; i < count; ++i) {
                    const uint32_t usage = l.usages.isEmpty() ? 0 : (i < l.usages.size() ? l.usages[i] : l.usages.last());
                    const uint32_t up = usage >> 16;
                    const uint32_t u  = usage & 0xFFFF;

                    if (!isConst) {
                        HIDField f;
                        f.usagePage  = up;
                        f.usage      = u;
                        f.bitOffset  = bitOff;
                        f.bitSize    = size;
                        f.logicalMin = g.logicalMin;
                        f.logicalMax = g.logicalMax;
                        f.constant   = isConst;
                        f.variable   = isVar;

                        if (up == 0x09 && isVar) {
                            ri.buttonFields.append(f);
                        } else if (up == 0x01) {
                            if (u == 0x39)      ri.hatFields.append(f);       // Hat switch
                            else if (u >= 0x30 && u <= 0x38) ri.axisFields.append(f); // X..Wheel
                        }
                    }
                    bitOff += size;
                }
                ri.bitLength = bitOff;
                l.clear();
                break;
            }
            case 0x9:                              // Output — ignore
            case 0xB:                              // Feature — ignore
                l.clear();
                break;
            case 0xA: {                            // Collection
                const int collType = uval & 0xFF;
                if (collType == 0x01 && collectionDepth == 0 && !appUsageSet) {
                    if (!l.usages.isEmpty()) {
                        appUsagePage = l.usages.first() >> 16;
                        appUsage     = l.usages.first() & 0xFFFF;
                        appUsageSet  = true;
                    }
                }
                collectionDepth++;
                l.clear();
                break;
            }
            case 0xC:                              // End Collection
                if (collectionDepth > 0) collectionDepth--;
                l.clear();
                break;
            default:
                l.clear();
                break;
            }
        }
    }

    QList<uint8_t> ids = reports.keys();
    std::sort(ids.begin(), ids.end());
    for (uint8_t id : ids) {
        _reports.append(reports[id]);
    }

    for (const auto& r : _reports) {
        _axisCount   = qMax(_axisCount,   r.axisFields.size());
        _buttonCount = qMax(_buttonCount, r.buttonFields.size());
        _hatCount    = qMax(_hatCount,    r.hatFields.size());
    }

    _appUsagePage = appUsagePage;
    _appUsage     = appUsage;

    // Joystick detection
    if (appUsageSet) {
        if (appUsagePage == 0x01 &&
            (appUsage == 0x04 || appUsage == 0x05 || appUsage == 0x08)) {
            _isJoystick = true;
        }
    } else {
        if (_hatCount > 0 || _axisCount > 4) {
            _isJoystick = true;
        }
    }

    return !_reports.isEmpty();
}

const HIDReportInfo* HIDDescriptor::findReport(uint8_t id) const {
    for (const auto& r : _reports) {
        if (r.reportId == id) return &r;
    }
    return nullptr;
}

QString HIDDescriptor::toString() const
{
    QString out;
    out += QStringLiteral("HidDescriptor: appUsage=0x%1:0x%2, %3 report(s), hasReportIds=%4, axisCount=%5, buttonCount=%6, hatCount=%7, isJoystick=%8\n")
        .arg(_appUsagePage, 4, 16, QChar('0'))
        .arg(_appUsage,     4, 16, QChar('0'))
        .arg(_reports.size()).arg(_hasReportIds)
        .arg(_axisCount).arg(_buttonCount).arg(_hatCount).arg(_isJoystick);
    for (const auto& r : _reports) {
        out += QStringLiteral("  Report 0x%1 (%2 bits / %3 bytes): %4 axis, %5 button, %6 hat\n")
            .arg(r.reportId, 2, 16, QChar('0'))
            .arg(r.bitLength)
            .arg((r.bitLength + 7) / 8)
            .arg(r.axisFields.size()).arg(r.buttonFields.size()).arg(r.hatFields.size());
    }
    return out;
}
