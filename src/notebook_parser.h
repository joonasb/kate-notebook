#pragma once

#include "notebook_cell.h"

#include <QString>
#include <QList>
#include <QJsonObject>

class NotebookParser
{
public:
    bool load(const QString &filePath);
    QList<NotebookCell> cells() const;

    QJsonObject metadata() const;
    int nbformatMinor() const;

private:
    QList<NotebookCell> m_cells;
    QJsonObject m_metadata;
    int m_nbformatMinor = 5;
};
