#pragma once

#include <KTextEditor/Plugin>

class KateNotebookPlugin : public KTextEditor::Plugin {
    Q_OBJECT

public:
    explicit KateNotebookPlugin(QObject* parent);

    QObject* createView(KTextEditor::MainWindow* mainWindow) override;
};
