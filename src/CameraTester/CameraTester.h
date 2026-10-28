#ifndef CAMERATESTER_H
#define CAMERATESTER_H

#include <QLoggingCategory>
#include <QObject>
#include <QVariant>
#include <QQmlEngine>
#include <QTimer>
#include <QVector>
#include <QElapsedTimer>

#include "QGCToolbox.h"

Q_DECLARE_LOGGING_CATEGORY(CameraTesterLog)

class CameraTester : public QGCTool {
    Q_OBJECT

public:
    CameraTester(QGCApplication* app, QGCToolbox* toolbox);
    virtual ~CameraTester();

    virtual void setToolbox(QGCToolbox* toolbox);

public slots:

private:

private slots:

signals:

};

#endif // CAMERATESTER_H
