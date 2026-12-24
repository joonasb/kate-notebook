#include "notebook_parser.h"

#include <QCoreApplication>
#include <QDebug>
#include <QJsonObject>

static QString cellTypeName(CellType type)
{
    switch (type) {
        case CellType::Code:
            return "CODE";
        case CellType::Markdown:
            return "MARKDOWN";
        case CellType::Raw:
            return "RAW";
    }

    return "UNKNOWN";
}

static QString outputTypeName(OutputType type)
{
    switch (type) {
        case OutputType::Stream:
            return "STREAM";
        case OutputType::DisplayData:
            return "DISPLAY DATA";
        case OutputType::ExecuteResult:
            return "EXECUTE RESULT";
        case OutputType::Error:
            return "ERROR";
        case OutputType::Unknown:
            return "UNKNOWN";
    }

    return "UNKNOWN";
}

static QString executionCountText(const QJsonValue &value)
{
    if (value.isNull() || value.isUndefined())
        return "None";

    if (value.isDouble())
        return QString::number(value.toInt());

    return value.toString();
}

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    if (app.arguments().size() < 2) {
        qCritical() << "Usage: kate-notebook <file.ipynb>";
        return 1;
    }

    NotebookParser parser;

    if (!parser.load(app.arguments().at(1))) {
        qCritical() << "Failed to load notebook!";
        return 1;
    }

    const auto cells = parser.cells();

    qInfo() << "Notebook loaded successfully!";
    qInfo() << "Total cells:" << cells.size();

    int cellNumber = 1;

    for (const NotebookCell &cell : cells) {
        qInfo().noquote()
        << QString("\nCell %1 [%2]")
        .arg(cellNumber++)
        .arg(cellTypeName(cell.type));

        qInfo().noquote() << cell.source;

        if (cell.type == CellType::Code) {
            qInfo() << "Execution count:"
            << executionCountText(cell.executionCount);

            qInfo() << "Outputs:" << cell.outputs.size();

            for (const NotebookOutput &output : cell.outputs) {
                qInfo().noquote()
                << QString("\n  [%1]")
                .arg(outputTypeName(output.type));

                switch (output.type) {
                    case OutputType::Stream:
                        qInfo().noquote()
                        << "  Name:" << output.name;
                        qInfo().noquote()
                        << "  Text:" << output.text;
                        break;

                    case OutputType::DisplayData:
                        qInfo() << "  MIME types:"
                        << output.data.keys();
                        break;

                    case OutputType::ExecuteResult:
                        qInfo() << "  Execution count:"
                        << executionCountText(output.executionCount);
                        qInfo() << "  MIME types:"
                        << output.data.keys();
                        break;

                    case OutputType::Error:
                        qInfo().noquote()
                        << "  Error:" << output.ename;
                        qInfo().noquote()
                        << "  Message:" << output.evalue;
                        qInfo() << "  Traceback lines:"
                        << output.traceback.size();
                        break;

                    case OutputType::Unknown:
                        qInfo() << "  Unknown output type";
                        break;
                }
            }
        }
    }

    return 0;
}
