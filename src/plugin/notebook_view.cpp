#include "notebook_view.h"
#include "notebook_parser.h"

#include <KTextEditor/Document>
#include <KTextEditor/Editor>
#include <KTextEditor/View>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QHBoxLayout>
#include <QLabel>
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
static QWidget* createCodeEditor(const QString& code, QWidget* parent)
{
    KTextEditor::Document* document = KTextEditor::Editor::instance()->createDocument(parent);
    document->setText(code);
    document->setHighlightingMode("Python");
    document->setReadWrite(false);

    KTextEditor::View* view = document->createView(parent);
    view->setStatusBarEnabled(false);
    view->setConfigValue("line-numbers", false);
    view->setConfigValue("icon-bar", false);
    view->setConfigValue("folding-bar", false);
    view->setConfigValue("modification-markers", false);
    view->setConfigValue("scrollbar-minimap", false);

    // Editorin korkeus rivien määrän mukaan
    const int lineHeight = QFontMetrics(view->configValue("font").value<QFont>()).height();
    view->setFixedHeight(document->lines() * lineHeight + 30);

    return view;
}

// Tekee koodisolun: vasemmalle numero, oikealle koodi
static QWidget* createCodeCell(const NotebookCell& cell)
{
    auto* row = new QWidget;
    auto* rowLayout = new QHBoxLayout(row);

    const QString number = cell.executionCount.isDouble() ? QString::number(cell.executionCount.toInt()) : " ";
    auto* numberLabel = createText("[" + number + "]", Qt::PlainText);
    numberLabel->setFixedWidth(50);
    numberLabel->setAlignment(Qt::AlignTop | Qt::AlignRight);
    rowLayout->addWidget(numberLabel);

    rowLayout->addWidget(createCodeEditor(cell.source, row), 1);

    return row;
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

NotebookView::NotebookView(QWidget* parent)
: QScrollArea(parent)
{
    setWidgetResizable(true);
}

void NotebookView::load(const QString& path)
{
    auto* page = new QWidget;
    auto* layout = new QVBoxLayout(page);

    NotebookParser parser;

    if (!parser.load(path)) {
        layout->addWidget(createText("Notebookin lukeminen ei onnistunut.", Qt::PlainText));
    }

    for (const NotebookCell& cell : parser.cells()) {
        if (cell.type == CellType::Code) {
            layout->addWidget(createCodeCell(cell));
        } else {
            layout->addWidget(createText(cell.source, Qt::MarkdownText));
        }

        for (const NotebookOutput& output : cell.outputs) {
            const QString text = outputText(output);

            if (!text.isEmpty()) {
                auto* label = createText(text, Qt::PlainText);
                label->setContentsMargins(70, 0, 0, 0);
                layout->addWidget(label);
            }
        }
    }

    layout->addStretch(1);
    setWidget(page);
}
