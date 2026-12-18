
/// @file AntennaController.h

#pragma once

#include <QObject>
#include <QTimer>
#include <QQmlEngine>

#include "QGCToolbox.h"
#include "QGCLoggingCategory.h"

Q_DECLARE_LOGGING_CATEGORY(AntennaControllerLog)

class AntennaSettings;
class AntennaAPI;
class AntennaTelemetry;
class AntennaEncryption;

class AntennaController : public QGCTool {
    Q_OBJECT

public:
    AntennaController(QGCApplication* app, QGCToolbox* toolbox);
    virtual ~AntennaController();

    void setToolbox(QGCToolbox *toolbox);

    Q_PROPERTY(AntennaSettings*   settings   READ settings   CONSTANT)
    Q_PROPERTY(AntennaAPI*        api        READ api        CONSTANT)
    Q_PROPERTY(AntennaTelemetry*  telemetry  READ telemetry  CONSTANT)
    Q_PROPERTY(AntennaEncryption* encryption READ encryption CONSTANT)

    Q_PROPERTY(qint32  currentAngle      READ currentAngle      WRITE setCurrentAngle      NOTIFY currentAngleChanged)
    Q_PROPERTY(qint32  currentAntenna    READ currentAntenna    WRITE setCurrentAntenna    NOTIFY currentAntennaChanged)

    Q_INVOKABLE void setCurrentAngle   (qint32 angle);
    Q_INVOKABLE void setCurrentAntenna (qint32 index);

    AntennaSettings*   settings   () { return _settings; }
    AntennaAPI*        api        () { return _api; }
    AntennaTelemetry*  telemetry  () { return _telemetry; }
    AntennaEncryption* encryption () { return _encryption; }

    qint32  currentAngle    () const { return _currentAngle; }
    qint32  currentAntenna  () const { return _currentAntenna; }

signals:
    void currentAngleChanged   ();
    void currentAntennaChanged ();

private:
    AntennaSettings*   _settings;
    AntennaAPI*        _api;
    AntennaTelemetry*  _telemetry;
    AntennaEncryption* _encryption;

    static inline const qint32  _antennasCount   = 2;

    qint32  _currentAntenna  = -1;
    qint32  _currentAngle    = 0;

    static inline const qint32 _antennaSelectionUpdatePeriodMs = 15000;
    QTimer _antennaSelectionUpdateTimer;

    void _handleDeviceConfigResponse(const QByteArray& response);

private slots:
    void _onAntennaSelectionUpdateTimeout();
};
