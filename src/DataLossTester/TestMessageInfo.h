#ifndef TESTMESSAGEINFO_H
#define TESTMESSAGEINFO_H

#include <functional>

#include <QObject>
#include <QLoggingCategory>

#include "QGCMAVLink.h"

Q_DECLARE_LOGGING_CATEGORY(DataLossTesterLog)

class TestMessageInfo : public QObject {
    Q_OBJECT

public:
    TestMessageInfo(QString name, std::function<void(mavlink_message_t&)> packCallback);

    Q_PROPERTY(QString name           READ name                                                              CONSTANT)
    Q_PROPERTY(quint32 sent           READ sent                              NOTIFY sentChanged                      )
    Q_PROPERTY(quint32 received       READ received                          NOTIFY receivedChanged                  )
    Q_PROPERTY(quint32 seqLost        READ seqLost                           NOTIFY seqLostChanged                   )
    Q_PROPERTY(quint32 timeoutLost    READ timeoutLost                       NOTIFY timeoutLostChanged               )
    Q_PROPERTY(double  rttAvgMs       READ rttAvgMs                          NOTIFY rttAvgMsChanged                  )
    Q_PROPERTY(double  rttMinMs       READ rttMinMs                          NOTIFY rttPercentilesChanged            )
    Q_PROPERTY(double  rttP50Ms       READ rttP50Ms                          NOTIFY rttPercentilesChanged            )
    Q_PROPERTY(double  rttP95Ms       READ rttP95Ms                          NOTIFY rttPercentilesChanged            )
    Q_PROPERTY(double  rttP99Ms       READ rttP99Ms                          NOTIFY rttPercentilesChanged            )
    Q_PROPERTY(double  rttMaxMs       READ rttMaxMs                          NOTIFY rttPercentilesChanged            )
    Q_PROPERTY(bool    active         READ active         WRITE setActive    NOTIFY activeChanged                    )

    QString name() const;
    quint32 sent() const;
    quint32 received() const;
    quint32 seqLost() const;
    quint32 timeoutLost() const;
    double  rttAvgMs() const;
    double  rttMinMs() const;
    double  rttP50Ms() const;
    double  rttP95Ms() const;
    double  rttP99Ms() const;
    double  rttMaxMs() const;
    bool    active() const;

    void setActive(bool state);

    void resetStatictics();
    void incrementSent();
    void incrementReceived();
    void incrementSeqLost();
    void incrementTimeoutLost();
    void addRttSample(double ms);

    void packMessage(mavlink_message_t& msg);
    void finalizeRttStatistics();

signals:
    void sentChanged();
    void receivedChanged();
    void seqLostChanged();
    void timeoutLostChanged();
    void rttAvgMsChanged();
    void rttPercentilesChanged();
    void activeChanged();

private:
    QString _name = "UNDEFINED";
    quint32 _sent = 0;
    quint32 _received = 0;
    quint32 _seqLost = 0;
    quint32 _timeoutLost = 0;
    bool    _active = true;

    QVector<double> _rttSamples = {};
    double  _rttSumMs = 0.0;
    quint32 _rttCount = 0;
    bool    _rttPercentilesValid = false;
    double  _rttMinMs = 0.0;
    double  _rttP50Ms = 0.0;
    double  _rttP95Ms = 0.0;
    double  _rttP99Ms = 0.0;
    double  _rttMaxMs = 0.0;

    std::function<void(mavlink_message_t&)> _packCallback = nullptr;
};

Q_DECLARE_METATYPE(TestMessageInfo*)

#endif // TESTMESSAGEINFO_H
