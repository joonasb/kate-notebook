#pragma once

#include "notebook_cell.h"

#include <QList>
#include <QScrollArea>

namespace KTextEditor {
class Document;
}

// Välilehti, jossa notebookin solut näkyvät allekkain
class NotebookView : public QScrollArea {
    Q_OBJECT

public:
    // jsonDocument on sama notebook raakana JSONina Katen välilehdessä
    explicit NotebookView(KTextEditor::Document* jsonDocument);

    void load();
    bool save();
    void runAll();
    bool isModified() const;

    // Kate kysyy tätä, kun välilehti suljetaan
    Q_INVOKABLE bool shouldClose();

private:
    QWidget* createCodeEditor(const QString& code, QWidget* parent);
    QWidget* createCodeCell(const NotebookCell& cell);
    void deleteCell(KTextEditor::Document* editor);

    KTextEditor::Document* m_jsonDocument;
    QList<NotebookCell> m_cells;
    QList<KTextEditor::Document*> m_editors; // yksi jokaista koodisolua kohti
    QJsonObject m_metadata;
    int m_nbformatMinor = 5;
    bool m_running = false;
};
