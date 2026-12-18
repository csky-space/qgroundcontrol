#ifndef TELEMETRYVALUE_H
#define TELEMETRYVALUE_H

#include <QString>
#include <QTimer>

class TelemetryValue : public QObject {
    Q_OBJECT

public:
    TelemetryValue(QString name, QString units = "", quint32 precision = 1, QObject* parent = nullptr);

    Q_PROPERTY(QString    name          READ name          CONSTANT)
    Q_PROPERTY(QString    units         READ units         NOTIFY unitsChanged)
    Q_PROPERTY(quint32    precision     READ precision     NOTIFY precisionChanged)
    Q_PROPERTY(qreal      value         READ value         NOTIFY valueChanged)
    Q_PROPERTY(bool       hasValue      READ hasValue      NOTIFY hasValueChanged)
    Q_PROPERTY(bool       isStale       READ isStale       NOTIFY isStaleChanged)
    Q_PROPERTY(bool       isErroneous   READ isErroneous   NOTIFY isErroneousChanged)

    QString name        () const { return _name; }
    QString units       () const { return _units; }
    quint32 precision   () const { return _precision; }
    qreal   value       () const { return _value; }
    bool    hasValue    () const { return _hasValue; }
    bool    isStale     () const { return _isStale; }
    bool    isErroneous () const { return _isErroneous; }

    void reset();
    void setUnits(const QString& units);
    void setPrecision(quint32 precision);
    void setValue(qreal value);
    void setStale(bool state);
    void setErroneous(bool state);

    void setStaleTimeout(quint32 ms);

signals:
    void unitsChanged();
    void precisionChanged();
    void valueChanged();
    void hasValueChanged();
    void isStaleChanged();
    void isErroneousChanged();

private:
    QString _name;
    QString _units;
    quint32 _precision;
    qreal _value = 0.0;
    bool _hasValue = false;
    bool _isStale = false;
    bool _isErroneous = false;

    QTimer _staleWatchdog;
    static inline const quint32 _defaultStaleWatchdogInterval = 3000;

private slots:
    void _onStaleWatchdogTimeout();
};


#endif // TELEMETRYVALUE_H
