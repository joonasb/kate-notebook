#include "notebook_parser.h"

#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>

bool NotebookParser::load(const QString &filePath)
{
    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QJsonParseError error;

    QJsonDocument document =
    QJsonDocument::fromJson(file.readAll(), &error);

    if (error.error != QJsonParseError::NoError ||
        !document.isObject()) {
        return false;
        }

        QJsonObject root = document.object();

    if (root.value("nbformat").toInt() != 4 ||
        !root.value("cells").isArray()) {
        return false;
        }

        m_cells.clear();

    QJsonArray cells = root.value("cells").toArray();

    for (const QJsonValue &value : cells) {
        if (!value.isObject()) {
            continue;
        }

        QJsonObject object = value.toObject();

        NotebookCell cell;

        QString type = object.value("cell_type").toString();

        if (type == "code") {
            cell.type = CellType::Code;
        } else if (type == "markdown") {
            cell.type = CellType::Markdown;
        } else if (type == "raw") {
            cell.type = CellType::Raw;
        } else {
            continue;
        }

        QJsonValue source = object.value("source");

        if (source.isString()) {
            cell.source = source.toString();
        } else if (source.isArray()) {
            for (const QJsonValue &line : source.toArray()) {
                if (line.isString()) {
                    cell.source += line.toString();
                }
            }
        }

        m_cells.append(cell);
    }

    return true;
}

QList<NotebookCell> NotebookParser::cells() const
{
    return m_cells;
}
