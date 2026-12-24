#pragma once

#include "notebook_cell.h"

#include <QString>
#include <QList>

class NotebookParser
{
public:
    bool load(const QString &filePath);

    QList<NotebookCell> cells() const;

private:
    QList<NotebookCell> m_cells;
};
