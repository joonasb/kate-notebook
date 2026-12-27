#include "notebook_parser.h"

#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

static QString readSource(const QJsonValue& source)
{
    if (source.isString()) {
        return source.toString();
    }

    QString result;

    if (source.isArray()) {
        for (const QJsonValue& line : source.toArray()) {
            if (line.isString()) {
                result += line.toString();
            }
        }
    }

    return result;
}

bool NotebookParser::load(const QString& filePath)
{
    QFile file(filePath);

    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }

    QJsonParseError error;

    QJsonDocument document = QJsonDocument::fromJson(file.readAll(), &error);

    if (error.error != QJsonParseError::NoError || !document.isObject()) {
        return false;
    }

    QJsonObject root = document.object();

    QJsonObject parsedMetadata = root.value("metadata").toObject();
    int parsedNbformatMinor = root.value("nbformat_minor").toInt(5);

    if (root.value("nbformat").toInt() != 4 || !root.value("cells").isArray()) {
        return false;
    }

    QList<NotebookCell> parsedCells;

    QJsonArray cells = root.value("cells").toArray();

    for (const QJsonValue& value : cells) {
        if (!value.isObject()) {
            return false;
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
            return false;
        }

        cell.source = readSource(object.value("source"));
        cell.metadata = object.value("metadata").toObject();
        cell.id = object.value("id").toString();
        cell.raw = object;
        cell.attachments = object.value("attachments").toObject();

        cell.executionCount = object.value("execution_count");

        // Parse outputs
        QJsonArray outputs = object.value("outputs").toArray();

        for (const QJsonValue& outputValue : outputs) {
            if (!outputValue.isObject()) {
                return false;
            }

            QJsonObject outputObject = outputValue.toObject();

            NotebookOutput output;
            output.raw = outputObject;

            QString outputType = outputObject.value("output_type").toString();

            if (outputType == "stream") {
                output.type = OutputType::Stream;

                output.name = outputObject.value("name").toString();

                output.text = readSource(outputObject.value("text"));

            } else if (outputType == "display_data") {
                output.type = OutputType::DisplayData;

                output.data = outputObject.value("data").toObject();

                output.metadata = outputObject.value("metadata").toObject();

            } else if (outputType == "execute_result") {
                output.type = OutputType::ExecuteResult;

                output.data = outputObject.value("data").toObject();

                output.metadata = outputObject.value("metadata").toObject();

                output.executionCount = outputObject.value("execution_count");

            } else if (outputType == "error") {
                output.type = OutputType::Error;

                output.ename = outputObject.value("ename").toString();

                output.evalue = outputObject.value("evalue").toString();

                QJsonArray traceback = outputObject.value("traceback").toArray();

                for (const QJsonValue& line : traceback) {
                    if (line.isString()) {
                        output.traceback.append(line.toString());
                    }
                }

            } else {
                output.type = OutputType::Unknown;
                output.raw = outputObject;
            }

            cell.outputs.append(output);
        }

        parsedCells.append(cell);
    }

    m_cells = parsedCells;
    m_metadata = parsedMetadata;
    m_nbformatMinor = parsedNbformatMinor;

    return true;
}

QList<NotebookCell> NotebookParser::cells() const
{
    return m_cells;
}

QJsonObject NotebookParser::metadata() const
{
    return m_metadata;
}

int NotebookParser::nbformatMinor() const
{
    return m_nbformatMinor;
}
