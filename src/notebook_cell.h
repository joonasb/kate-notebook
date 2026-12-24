#pragma once

#include <QString>
#include <QStringList>

enum class CellType {
    Code,
    Markdown,
    Raw
};

struct NotebookCell {
    CellType type;
    QString source;
    QStringList outputs;
};
