#pragma once

#include <QScrollArea>

// Välilehti, jossa notebookin solut näkyvät allekkain
class NotebookView : public QScrollArea {
    Q_OBJECT

public:
    explicit NotebookView(QWidget* parent = nullptr);

    void load(const QString& path);
};
