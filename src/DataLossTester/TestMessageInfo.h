#ifndef TESTMESSAGEINFO_H
#define TESTMESSAGEINFO_H

#include <functional>
#include <QObject>

#include "QGCMAVLink.h"

class TestMessageInfo : public QObject {
    Q_OBJECT
public:
    TestMessageInfo(QString name,
                    quint32 msgid,
                    std::function<void(mavlink_message_t&)> packCallback,
                    quint32 commandId = 0);

    Q_PROPERTY(QString name      READ name                                 CONSTANT)
    Q_PROPERTY(quint32 msgid     READ msgid                                CONSTANT)
    Q_PROPERTY(quint32 commandId READ commandId                            CONSTANT)
    Q_PROPERTY(bool    active    READ active   WRITE setActive  NOTIFY activeChanged)

    QString name() const;
    quint32 msgid() const;
    quint32 commandId() const;
    bool    active() const;

    void setActive(bool state);
    void packMessage(mavlink_message_t& msg);

signals:
    void activeChanged();

private:
    QString _name;
    quint32 _msgid     = 0;
    quint32 _commandId = 0;
    bool    _active    = true;
    std::function<void(mavlink_message_t&)> _packCallback;
};

Q_DECLARE_METATYPE(TestMessageInfo*)

#endif // TESTMESSAGEINFO_H