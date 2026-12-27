#include "notebook_serializer.h"

#include <QSaveFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QRegularExpression>

// Muotoilee JSONin samalla tavalla kuin Jupyter
static QByteArray toJupyterFormat(const QByteArray& json)
{
    QByteArrayList lines = json.split('\n');

    // Qt sisentää neljällä välilyönnillä, Jupyter yhdellä
    for (QByteArray& line : lines) {
        const qsizetype spaces = line.size() - line.trimmed().size();
        line = QByteArray(spaces / 4, ' ') + line.mid(spaces);
    }

    QString text = QString::fromUtf8(lines.join('\n'));

    // Qt jakaa tyhjän listan ja objektin kahdelle riville, Jupyter ei
    text.replace(QRegularExpression("\\[\\n *\\]"), "[]");
    text.replace(QRegularExpression("\\{\\n *\\}"), "{}");

    return text.toUtf8();
}

static QJsonValue serializeSource(const QString& source)
{
    QJsonArray lines;

    const QStringList parts = source.split('\n');

    for (qsizetype i = 0; i < parts.size(); ++i) {
        QString line = parts.at(i);

        // Preserve newline characters between source lines.
        if (i < parts.size() - 1) {
            line += '\n';
        }

        // Jupyter ei tallenna tyhjää viimeistä riviä
        if (!line.isEmpty()) {
            lines.append(line);
        }
    }

    return lines;
}

static QString cellTypeString(CellType type)
{
    switch (type) {
    case CellType::Code:
        return "code";
    case CellType::Markdown:
        return "markdown";
    case CellType::Raw:
        return "raw";
    }

    return "raw";
}

QJsonObject NotebookSerializer::serializeOutput(const NotebookOutput& output) const
{
    QJsonObject object = output.raw;

    switch (output.type) {
    case OutputType::Stream:
        object["output_type"] = "stream";
        object["name"] = output.name;
        object["text"] = serializeSource(output.text);
        break;

    case OutputType::DisplayData:
        object["output_type"] = "display_data";
        object["data"] = output.data;
        object["metadata"] = output.metadata;
        break;

    case OutputType::ExecuteResult:
        object["output_type"] = "execute_result";
        object["data"] = output.data;
        object["metadata"] = output.metadata;
        object["execution_count"] = output.executionCount;
        break;

    case OutputType::Error: {
        object["output_type"] = "error";
        object["ename"] = output.ename;
        object["evalue"] = output.evalue;

        QJsonArray traceback;

        for (const QString& line : output.traceback) {
            traceback.append(line);
        }

        object["traceback"] = traceback;
        break;
    }

    case OutputType::Unknown:
        object = output.raw;
        break;
    }

    return object;
}

QJsonObject NotebookSerializer::serializeCell(const NotebookCell& cell) const
{
    QJsonObject object = cell.raw;

    object["cell_type"] = cellTypeString(cell.type);
    object["metadata"] = cell.metadata;
    if (!cell.id.isEmpty()) {
        object["id"] = cell.id;
    }
    if (!cell.attachments.isEmpty()) {
        object["attachments"] = cell.attachments;
    }
    object["source"] = serializeSource(cell.source);

    if (cell.type == CellType::Code) {
        object["execution_count"] = cell.executionCount;

        QJsonArray outputs;

        for (const NotebookOutput& output : cell.outputs) {
                outputs.append(serializeOutput(output));
        }

        object["outputs"] = outputs;
    }

    return object;
}

bool NotebookSerializer::save(const QString& filePath, const QList<NotebookCell>& cells, const QJsonObject& metadata, int nbformatMinor)
{
    QJsonObject root;
    QJsonArray cellArray;

    for (const NotebookCell& cell : cells) {
        cellArray.append(serializeCell(cell));
    }

    root["cells"] = cellArray;
    root["metadata"] = metadata;
    root["nbformat"] = 4;
    root["nbformat_minor"] = nbformatMinor;

    QJsonDocument document(root);

    QSaveFile file(filePath);

    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        return false;
    }

    file.write(toJupyterFormat(document.toJson(QJsonDocument::Indented)));

    return file.commit();
}
