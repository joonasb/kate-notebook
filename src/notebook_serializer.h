#pragma once

#include "notebook_cell.h"

#include <QString>
#include <QList>
#include <QJsonObject>

class NotebookSerializer
{
public:
    bool save(const QString &filePath,const QList<NotebookCell> &cells,const QJsonObject &metadata,int nbformatMinor);

private:
    QJsonObject serializeCell(const NotebookCell &cell) const;
    QJsonObject serializeOutput(const NotebookOutput &output) const;
};
