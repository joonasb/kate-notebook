#include "notebook_view.h"
#include "notebook_parser.h"
#include "notebook_serializer.h"

#include <KTextEditor/Document>
#include <KTextEditor/Editor>
#include <KTextEditor/View>
#include <QAction>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QProcess>
#include <QPushButton>
#include <QUuid>
#include <QVBoxLayout>

// Tekee tekstin, jonka voi maalata hiirellä
static QLabel* createText(const QString& text, Qt::TextFormat format)
{
    auto* label = new QLabel;
    label->setTextFormat(format);
    label->setText(text);
    label->setWordWrap(true);
    label->setTextInteractionFlags(Qt::TextSelectableByMouse);

    if (format == Qt::PlainText) {
        label->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    }

    return label;
}

// Tekee Katen oman editorin, jossa koodi näkyy väreissä
QWidget* NotebookView::createCodeEditor(const QString& code, QWidget* parent)
{
    KTextEditor::Document* document = KTextEditor::Editor::instance()->createDocument(parent);
    document->setText(code);
    document->setHighlightingMode("Python");
    document->setModified(false);
    m_editors.append(document);

    KTextEditor::View* view = document->createView(parent);
    view->setStatusBarEnabled(false);
    view->setConfigValue("line-numbers", false);
    view->setConfigValue("icon-bar", false);
    view->setConfigValue("folding-bar", false);
    view->setConfigValue("modification-markers", false);
    view->setConfigValue("scrollbar-minimap", false);

    // Editorin korkeus rivien määrän mukaan
    const auto updateHeight = [document, view] {
        const int lineHeight = QFontMetrics(view->configValue("font").value<QFont>()).height();
        view->setFixedHeight(document->lines() * lineHeight + 30);
    };
    updateHeight();
    connect(document, &KTextEditor::Document::textChanged, view, updateHeight);

    // Ctrl+S tallentaa koko notebookin eikä pelkkää solua
    if (QAction* saveAction = view->action("file_save")) {
        disconnect(saveAction, &QAction::triggered, nullptr, nullptr);
        connect(saveAction, &QAction::triggered, this, &NotebookView::save);
    }

    return view;
}

static QString outputText(const NotebookOutput& output);

// Tekee koodisolun: vasemmalle numero, oikealle koodi
QWidget* NotebookView::createCodeCell(const NotebookCell& cell)
{
    auto* box = new QWidget;
    auto* boxLayout = new QVBoxLayout(box);
    boxLayout->setContentsMargins(0, 0, 0, 0);

    auto* row = new QWidget;
    auto* rowLayout = new QHBoxLayout(row);

    const QString number = cell.executionCount.isDouble() ? QString::number(cell.executionCount.toInt()) : " ";
    auto* numberLabel = createText("[" + number + "]", Qt::PlainText);
    numberLabel->setFixedWidth(50);
    numberLabel->setAlignment(Qt::AlignTop | Qt::AlignRight);
    rowLayout->addWidget(numberLabel);

    rowLayout->addWidget(createCodeEditor(cell.source, row), 1);
    auto* deleteButton = new QPushButton("✕");
    deleteButton->setFixedWidth(30);
    rowLayout->addWidget(deleteButton, 0, Qt::AlignTop);

    KTextEditor::Document* editor = m_editors.last();

    connect(deleteButton, &QPushButton::clicked, this, [this, box, editor] {
        deleteCell(editor);
        box->hide();
    });

    boxLayout->addWidget(row);

    for (const NotebookOutput& output : cell.outputs) {
        const QString text = outputText(output);

        if (!text.isEmpty()) {
            auto* label = createText(text, Qt::PlainText);
            label->setContentsMargins(70, 0, 0, 0);
            boxLayout->addWidget(label);
        }
    }

    return box;
}

// Palauttaa tulosteen tekstinä
static QString outputText(const NotebookOutput& output)
{
    if (output.type == OutputType::Stream) {
        return output.text.trimmed();
    }

    if (output.type == OutputType::Error) {
        return output.ename + ": " + output.evalue;
    }

    return output.data.value("text/plain").toVariant().toStringList().join("");
}

NotebookView::NotebookView(KTextEditor::Document* jsonDocument)
    : m_jsonDocument(jsonDocument)
{
    setWidgetResizable(true);
    load();
}

void NotebookView::load()
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);

    auto* runButton = new QPushButton("▶ Aja kaikki");
    connect(runButton, &QPushButton::clicked, this, &NotebookView::runAll);
    layout->addWidget(runButton, 0, Qt::AlignLeft);

    auto* addButton = new QPushButton("+ Koodi");
    layout->addWidget(addButton, 0, Qt::AlignLeft);

    connect(addButton, &QPushButton::clicked, this, [this, layout] {
        NotebookCell cell;
        cell.type = CellType::Code;
        if (m_nbformatMinor >= 5) {
            cell.id = QUuid::createUuid().toString(QUuid::WithoutBraces);
        }
        m_cells.append(cell);
        layout->insertWidget(layout->count() - 1, createCodeCell(cell));
    });

    m_cells.clear();
    m_editors.clear();

    NotebookParser parser;

    if (parser.load(m_jsonDocument->url().toLocalFile())) {
        m_cells = parser.cells();
        m_metadata = parser.metadata();
        m_nbformatMinor = parser.nbformatMinor();
    } else {
        layout->addWidget(createText("Notebookin lukeminen ei onnistunut.", Qt::PlainText));
    }

    for (const NotebookCell& cell : m_cells) {
        if (cell.type == CellType::Code) {
            layout->addWidget(createCodeCell(cell));
        } else {
            layout->addWidget(createText(cell.source, Qt::MarkdownText));
        }

    }

    layout->addStretch(1);
    setWidget(page);
}

// Poistaa koodisolun listoista
void NotebookView::deleteCell(KTextEditor::Document* editor)
{
    int editorNumber = m_editors.indexOf(editor);
    m_editors.removeAt(editorNumber);

    for (int i = 0; i < m_cells.size(); ++i) {
        if (m_cells.at(i).type != CellType::Code) {
            continue;
        }

        if (editorNumber == 0) {
            m_cells.removeAt(i);
            return;
        }

        editorNumber--;
    }
}

bool NotebookView::isModified() const
{
    for (const KTextEditor::Document* editor : m_editors) {
        if (editor->isModified()) {
            return true;
        }
    }

    return false;
}

bool NotebookView::save()
{
    // Jos editoreita ei ole, notebookissa ei ole mitään tallennettavaa
    if (m_editors.isEmpty()) {
        return true;
    }

    // Ei jyrätä JSON-välilehdessä tehtyjä muutoksia
    if (m_jsonDocument->isModified()) {
        QMessageBox::warning(this, "Kate Notebook", "Tallenna tai peru ensin JSON-välilehden muutokset.");
        return false;
    }

    // Haetaan jokaisen koodisolun teksti editorista
    int editorNumber = 0;

    for (NotebookCell& cell : m_cells) {
        if (cell.type == CellType::Code) {
            cell.source = m_editors.at(editorNumber)->text();
            editorNumber++;
        }
    }

    NotebookSerializer serializer;

    if (!serializer.save(m_jsonDocument->url().toLocalFile(), m_cells, m_metadata, m_nbformatMinor)) {
        QMessageBox::warning(this, "Kate Notebook", "Tallennus ei onnistunut.");
        return false;
    }

    for (KTextEditor::Document* editor : m_editors) {
        editor->setModified(false);
    }

    // Näytetään uusi sisältö myös JSON-välilehdessä
    m_jsonDocument->documentReload();
    return true;
}

void NotebookView::runAll()
{
    // Tallennetaan ensin, koska Jupyter lukee koodin tiedostosta
    if (m_running || !save()) {
        return;
    }

    m_running = true;
    widget()->setEnabled(false); // soluja ei voi muokata ajon aikana

    auto* process = new QProcess(this);

    // Ajetaan, kun Jupyter on valmis
    connect(process, &QProcess::finished, this, [this, process](int exitCode) {
        m_running = false;
        process->deleteLater();

        if (exitCode != 0) {
            widget()->setEnabled(true);
            QMessageBox::warning(this, "Kate Notebook", "Ajaminen ei onnistunut:\n" + QString::fromUtf8(process->readAllStandardError()).right(500));
            return;
        }

        m_jsonDocument->documentReload();
        load();
    });

    // Ajetaan, jos Jupyteria ei löydy koneelta
    connect(process, &QProcess::errorOccurred, this, [this, process](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            m_running = false;
            process->deleteLater();
            widget()->setEnabled(true);
            QMessageBox::warning(this, "Kate Notebook", "Jupyteria ei löytynyt.");
        }
    });

    process->start("jupyter", { "nbconvert", "--to", "notebook", "--execute", "--allow-errors", "--inplace", m_jsonDocument->url().toLocalFile() });
}

bool NotebookView::shouldClose()
{
    if (!isModified()) {
        return true;
    }

    const auto answer = QMessageBox::question(this, "Kate Notebook", "Notebookissa on tallentamattomia muutoksia. Suljetaanko silti?");
    return answer == QMessageBox::Yes;
}
