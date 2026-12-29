#pragma once
#include <QObject>
#include <QJsonObject>
#include <QVector>
#include <QVariantList>
#include <QStringList>

#include "RCMappingSourceType.h"
#include "RCRangeMapper.h"

class QTimer;

class RCMappingProfile : public QObject {
    Q_OBJECT
public:
    explicit RCMappingProfile(QObject* parent = nullptr);
    ~RCMappingProfile();

    Q_PROPERTY(QString      name              READ name              NOTIFY nameChanged)
    Q_PROPERTY(QString      baseName          READ baseName          NOTIFY baseNameChanged)
    Q_PROPERTY(bool         builtIn           READ isBuiltIn         CONSTANT)
    Q_PROPERTY(QStringList  applicableSystems READ applicableSystems CONSTANT)
    Q_PROPERTY(int          mappingsCount     READ mappingsCount     CONSTANT)

    Q_PROPERTY(QVector<int>    sourceIndexes      READ sourceIndexes      NOTIFY sourceIndexesChanged)
    Q_PROPERTY(QVector<int>    optionIndexes      READ optionIndexes      NOTIFY optionIndexesChanged)
    Q_PROPERTY(QVariantList    mappersModel       READ mappersModel       NOTIFY mappersModelChanged)
    Q_PROPERTY(QVector<bool>   checks             READ checks             NOTIFY checksChanged)
    Q_PROPERTY(QVector<float>  checkMins          READ checkMins          NOTIFY checkMinsChanged)
    Q_PROPERTY(QVector<float>  checkMaxs          READ checkMaxs          NOTIFY checkMaxsChanged)
    Q_PROPERTY(QVector<int>    calibrationSeconds READ calibrationSeconds NOTIFY calibrationSecondsChanged)

    QString      name()              const { return _name; }
    QString      baseName()          const { return _baseName; }
    bool         isBuiltIn()         const { return _builtIn; }
    QStringList  applicableSystems() const { return _applicableSystems; }
    int          mappingsCount()     const { return _sourceIndexes.size(); }
    QVector<int>    sourceIndexes()      const { return _sourceIndexes; }
    QVector<int>    optionIndexes()      const { return _optionIndexes; }
    QVariantList    mappersModel()       const { return _mappersModel; }
    QVector<bool>   checks()             const { return _checks; }
    QVector<float>  checkMins()          const { return _checkMins; }
    QVector<float>  checkMaxs()          const { return _checkMaxs; }
    QVector<int>    calibrationSeconds() const { return _calibrationSeconds; }

    // ---- Config setters ----
    Q_INVOKABLE bool setSourceIndex(int idx, int sourceIndex);
    Q_INVOKABLE bool setOptionIndex(int idx, int optionIndex);
    Q_INVOKABLE bool setInMin      (int idx, float v);
    Q_INVOKABLE bool setInMax      (int idx, float v);
    Q_INVOKABLE bool setOutMin     (int idx, float v);
    Q_INVOKABLE bool setOutMax     (int idx, float v);
    Q_INVOKABLE bool setIsReversed (int idx, bool v);
    Q_INVOKABLE bool setIsClamping (int idx, bool v);
    Q_INVOKABLE bool setCheck      (int idx, bool v);
    Q_INVOKABLE bool setCheckMin   (int idx, float v);
    Q_INVOKABLE bool setCheckMax   (int idx, float v);

    Q_INVOKABLE void resetMapping(int idx);
    Q_INVOKABLE void resetMappingsToDefault();
    Q_INVOKABLE void resetChecksToDefault();

    // ---- Calibration ----
    Q_INVOKABLE void calibrateMapping(int idx);
    Q_INVOKABLE void stopCalibratingMapping(int idx);
    void stopAllCalibration();   // вызывает менеджер при смене активного профиля

    // ---- Runtime ----
    float mappedValue(int idx, float defaultValue, bool allowInvalidated) const;
    void  setRawValue(int idx, float value);
    bool  isMappingValid(int idx) const;
    QString validationErrorString() const;

    RCRangeMapper* mapper(int idx) const;

    // ---- Сериализация ----
    bool        loadFromJson(const QJsonObject& obj);
    QJsonObject toJson() const;

    // ---- Инициализация (менеджер) ----
    void setOptionsCounts(const QVector<int>& counts) { _optionsCounts = counts; }
    void setBuiltIn(bool v)         { _builtIn = v; }
    void setBaseName(const QString& n);
    void generateDefault();

signals:
    void nameChanged();
    void baseNameChanged();
    void sourceIndexesChanged();
    void optionIndexesChanged();
    void mappersModelChanged();
    void checksChanged();
    void checkMinsChanged();
    void checkMaxsChanged();
    void calibrationSecondsChanged();
    void modified();

private slots:
    void _onCalibrationTick(int idx);

private:
    void _initMappers();
    void _initCalibrationTimers();
    void _notifyModified();
    void _updateMappingRanges(int idx);

    QString      _name;
    QString      _baseName;
    bool         _builtIn = false;
    QStringList  _applicableSystems;

    QVector<int>    _sourceIndexes;
    QVector<int>    _optionIndexes;
    QVector<int>    _optionsCounts;
    QVariantList    _mappersModel;
    QVector<bool>   _checks;
    QVector<float>  _checkMins;
    QVector<float>  _checkMaxs;

    QVector<int>     _calibrationSeconds;
    QVector<QTimer*> _calibrationTimers;
    bool             _loading = false;
};