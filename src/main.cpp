#include "notebook_parser.h"

#include <QCoreApplication>
#include <QDebug>

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);

    if (app.arguments().size() < 2) {
        qInfo() << "Usage: kate-notebook <file.ipynb>";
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

    for (int i = 0; i < cells.size(); ++i) {
        const auto &cell = cells.at(i);

        QString type;

        switch (cell.type) {
            case CellType::Code:
                type = "CODE";
                break;
            case CellType::Markdown:
                type = "MARKDOWN";
                break;
            case CellType::Raw:
                type = "RAW";
                break;
        }

        qInfo().noquote()
        << "\nCell" << i + 1
        << "[" + type + "]";

        qInfo().noquote() << cell.source;
    }

    return 0;
}
