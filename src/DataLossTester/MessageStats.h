#ifndef MESSAGESTATS_H
#define MESSAGESTATS_H

#include <QObject>
#include <QString>
#include <QVector>
#include <QLoggingCategory>

Q_DECLARE_LOGGING_CATEGORY(DataLossTesterLog)

class MessageStats : public QObject {
    Q_OBJECT
public:
    explicit MessageStats(quint32 id, QObject* parent = nullptr);

    Q_PROPERTY(quint32 id              READ id                                              CONSTANT)
    Q_PROPERTY(QString name            READ name            NOTIFY nameChanged                      )
    Q_PROPERTY(quint32 sent            READ sent            NOTIFY sentChanged                      )
    Q_PROPERTY(quint32 received        READ received        NOTIFY receivedChanged                  )
    Q_PROPERTY(quint32 seqLost         READ seqLost         NOTIFY seqLostChanged                   )
    Q_PROPERTY(quint32 timeouts        READ timeouts        NOTIFY timeoutsChanged                  )
    Q_PROPERTY(quint32 unexpected      READ unexpected      NOTIFY unexpectedChanged                )
    Q_PROPERTY(quint32 hashMismatch    READ hashMismatch    NOTIFY hashMismatchChanged              )
    Q_PROPERTY(double  rttAvgMs        READ rttAvgMs        NOTIFY rttAvgMsChanged                  )
    Q_PROPERTY(double  rttMinMs        READ rttMinMs        NOTIFY rttMinChanged                    )
    Q_PROPERTY(double  rttP50Ms        READ rttP50Ms        NOTIFY rttPercentilesChanged            )
    Q_PROPERTY(double  rttP95Ms        READ rttP95Ms        NOTIFY rttPercentilesChanged            )
    Q_PROPERTY(double  rttP99Ms        READ rttP99Ms        NOTIFY rttPercentilesChanged            )
    Q_PROPERTY(double  rttMaxMs        READ rttMaxMs        NOTIFY rttMaxChanged                    )

    quint32 id() const;
    QString name() const;
    quint32 sent() const;
    quint32 received() const;
    quint32 seqLost() const;
    quint32 timeouts() const;
    quint32 unexpected() const;
    quint32 hashMismatch() const;
    double  rttAvgMs() const;
    double  rttMinMs() const;
    double  rttP50Ms() const;
    double  rttP95Ms() const;
    double  rttP99Ms() const;
    double  rttMaxMs() const;

    void setName(const QString& name);

    void reset();
    void incrementSent();
    void incrementReceived();
    void incrementSeqLost();
    void incrementTimeouts();
    void incrementUnexpected();
    void incrementHashMismatch();
    void addRttSample(double ms);
    void finalizeRttStatistics();

signals:
    void nameChanged();
    void sentChanged();
    void receivedChanged();
    void seqLostChanged();
    void timeoutsChanged();
    void unexpectedChanged();
    void hashMismatchChanged();
    void rttAvgMsChanged();
    void rttMinChanged();
    void rttMaxChanged();
    void rttPercentilesChanged();

private:
    quint32 _id       = 0;
    QString _name;
    quint32 _sent     = 0;
    quint32 _received = 0;
    quint32 _seqLost  = 0;
    quint32 _timeouts = 0;
    quint32 _unexpected = 0;
    quint32 _hashMismatch = 0;

    QVector<double> _rttSamples = {};
    bool    _rttPercentilesValid = false;
    double  _rttSumMs = 0.0;
    quint32 _rttCount = 0;
    double  _rttP50Ms = 0.0;
    double  _rttP95Ms = 0.0;
    double  _rttP99Ms = 0.0;
    double  _rttMinMs = std::numeric_limits<double>::infinity();
    double  _rttMaxMs = 0.0;
};

Q_DECLARE_METATYPE(MessageStats*)

#endif // MESSAGESTATS_H
