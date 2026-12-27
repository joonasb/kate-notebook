#pragma once

#include <QJsonObject>
#include <QJsonValue>
#include <QList>
#include <QString>
#include <QStringList>

enum class CellType {
    Code,
    Markdown,
    Raw
};

enum class OutputType {
    Stream,
    DisplayData,
    ExecuteResult,
    Error,
    Unknown
};

struct NotebookOutput {
    OutputType type = OutputType::Unknown;

    // Stream output
    QString name;
    QString text;

    // MIME data: text/plain, text/html, image/png, etc.
    QJsonObject data;
    QJsonObject metadata;
    QJsonObject raw;

    // Error output
    QString ename;
    QString evalue;
    QStringList traceback;

    // Execution result
    QJsonValue executionCount;
};

struct NotebookCell {
    CellType type = CellType::Raw;

    QString id;
    QJsonObject raw;
    QJsonObject attachments;
    QString source;

    QList<NotebookOutput> outputs;

    QJsonValue executionCount;

    QJsonObject metadata;
};
