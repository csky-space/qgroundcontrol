#ifndef HID_DESCRIPTOR_H
#define HID_DESCRIPTOR_H

#include <QByteArray>
#include <QVector>
#include <QMap>
#include <cstdint>

struct HIDField {
    uint32_t usagePage  = 0;
    uint32_t usage      = 0;
    int      bitOffset  = 0;
    int      bitSize    = 0;
    int      logicalMin = 0;
    int      logicalMax = 0;
    bool     constant   = false;
    bool     variable   = true;

    bool isSigned() const { return logicalMin < 0; }
};

struct HIDReportInfo {
    uint8_t           reportId = 0;
    int               bitLength = 0;
    QVector<HIDField> axisFields;
    QVector<HIDField> buttonFields;
    QVector<HIDField> hatFields;
};

class HIDDescriptor {
public:
    /// Parse a raw HID report descriptor (as read from sysfs).
    /// Returns true on success. On failure the object is left in an empty state.
    bool parse(const QByteArray& data);

    /// True if this descriptor looks like a joystick / gamepad.
    /// Checks the top-level Application collection first, then falls back to
    /// "has at least 2 axis fields".
    bool looksLikeJoystick() const { return _isJoystick; }

    int axisCount()   const { return _axisCount; }
    int buttonCount() const { return _buttonCount; }
    int hatCount()    const { return _hatCount; }

    /// True if every report carries an explicit report ID byte at position 0.
    bool hasReportIds() const { return _hasReportIds; }

    /// Find a report by its ID. Returns nullptr if not found.
    /// When hasReportIds() is false, pass 0 for the "no ID" report.
    const HIDReportInfo* findReport(uint8_t id) const;

    /// All reports (in parse order).
    const QVector<HIDReportInfo>& reports() const { return _reports; }

    /// Number of payload bytes needed for a given report (excluding ID byte).
    static int payloadBytes(const HIDReportInfo& r) { return (r.bitLength + 7) / 8; }

    QString toString() const;

private:
    QVector<HIDReportInfo> _reports;
    bool _hasReportIds = false;
    int  _axisCount    = 0;
    int  _buttonCount  = 0;
    int  _hatCount     = 0;
    bool _isJoystick   = false;
    uint32_t _appUsagePage = 0;
    uint32_t _appUsage     = 0;
};

#endif // HID_DESCRIPTOR_H
