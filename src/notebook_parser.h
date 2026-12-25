#pragma once

#include "notebook_cell.h"

#include <QJsonObject>
#include <QList>
#include <QString>

class NotebookParser {
public:
    bool load(const QString& filePath);
    QList<NotebookCell> cells() const;

    QJsonObject metadata() const;
    int nbformatMinor() const;

private:
    QList<NotebookCell> m_cells;
    QJsonObject m_metadata;
    int m_nbformatMinor = 5;
};
