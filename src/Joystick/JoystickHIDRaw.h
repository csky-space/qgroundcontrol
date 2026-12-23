#ifndef JOYSTICK_HIDRAW_H
#define JOYSTICK_HIDRAW_H

#include "Joystick.h"
#include "HIDDescriptor.h"

class JoystickHIDRaw : public Joystick {
    Q_OBJECT

public:
    JoystickHIDRaw(const QString& name,
                   const QString& devicePath,
                   const HIDDescriptor& descriptor,
                   MultiVehicleManager* multiVehicleManager);
    ~JoystickHIDRaw() override;

    static QMap<QString, Joystick*> discover(MultiVehicleManager* multiVehicleManager);

    const QString& devicePath() const { return _devicePath; }

private:
    bool _open      () final;
    void _close     () final;
    bool _update    () final;
    bool _getButton (int i) final;
    int  _getAxis   (int i) final;
    bool _getHat    (int hat, int i) final;
    bool _isUnexpectedlyRemoved () final;

    struct AxisBinding {
        uint8_t reportId;
        int     bitOffset;
        int     bitSize;
        int     logicalMin;
        int     logicalMax;
        int     slot;
    };
    struct ButtonBinding {
        uint8_t reportId;
        int     bitOffset;
        int     bitSize;
        int     slot;
    };
    struct HatBinding {
        uint8_t reportId;
        int     bitOffset;
        int     bitSize;
        int     slot;
    };

    static constexpr int kMaxReportLen = 64;
    static constexpr int kAxisSlotMax  = 32767;
    static constexpr int kAxisSlotMin  = -32768;

    QString       _devicePath;
    HIDDescriptor _descriptor;
    int           _fd      = -1;
    bool          _removed = false;

    QVector<AxisBinding>   _axisBindings;
    QVector<ButtonBinding> _buttonBindings;
    QVector<HatBinding>    _hatBindings;

    QVector<int>     _axisValues;
    uint64_t         _buttonBits = 0;
    QVector<uint8_t> _hatValues;

    void _buildBindings();
    void _parseReport(uint8_t reportId, const uint8_t* payload, int payloadLen);
    static int _scaleAxis(int raw, int logMin, int logMax);
    static int _extractBits(const uint8_t* buf, int bitOffset, int bitSize, bool isSigned);
};

#endif // JOYSTICK_HIDRAW_H
