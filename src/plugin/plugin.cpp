#include "plugin.h"
#include "notebook_parser.h"

#include <KPluginFactory>
#include <KTextEditor/Document>
#include <KTextEditor/MainWindow>
#include <KTextEditor/View>
#include <QIcon>
#include <QTextEdit>

// Lukee notebookin ja palauttaa sen sisällön Markdown-tekstinä
static QString notebookToMarkdown(const QString& path)
{
    NotebookParser parser;

    if (!parser.load(path)) {
        return "Notebookin lukeminen ei onnistunut.";
    }

    QString text;

    for (const NotebookCell& cell : parser.cells()) {
        if (cell.type == CellType::Code) {
            text += "```\n" + cell.source + "\n```\n\n";
        } else {
            text += cell.source + "\n\n";
        }

        for (const NotebookOutput& output : cell.outputs) {
            if (!output.text.isEmpty()) {
                text += "**Tulos:**\n\n```\n" + output.text + "\n```\n\n";
            }

            const QString result = output.data.value("text/plain").toVariant().toStringList().join("");

            if (!result.isEmpty()) {
                text += "**Tulos:**\n\n```\n" + result + "\n```\n\n";
            }

            if (output.type == OutputType::Error) {
                text += "**Virhe:**\n\n```\n" + output.ename + ": " + output.evalue + "\n```\n\n";
            }
        }

        text += "---\n\n";
    }

    return text;
}

K_PLUGIN_CLASS_WITH_JSON(KateNotebookPlugin, "katenotebookplugin.json")

KateNotebookPlugin::KateNotebookPlugin(QObject* parent)
: KTextEditor::Plugin(parent)
{
}

QObject* KateNotebookPlugin::createView(KTextEditor::MainWindow* mainWindow)
{
    // Luodaan sivupaneeli ja sen sisään tekstilaatikko
    QWidget* panel = mainWindow->createToolView(this, "kate_notebook", KTextEditor::MainWindow::Right, QIcon::fromTheme("text-x-generic"), "Notebook");

    auto* textBox = new QTextEdit(panel);
    textBox->setReadOnly(true);

    // Ajetaan aina, kun käyttäjä avaa tiedoston tai vaihtaa välilehteä
    connect(mainWindow, &KTextEditor::MainWindow::viewChanged, textBox, [mainWindow, panel, textBox](KTextEditor::View* view) {
        if (!view) {
            return;
        }

        KTextEditor::Document* document = view->document();

        if (document->url().fileName().endsWith(".ipynb")) {
            textBox->setMarkdown(notebookToMarkdown(document->url().toLocalFile()));
            mainWindow->showToolView(panel);

            // Päivitetään paneeli, kun notebook tallennetaan
            disconnect(document, nullptr, textBox, nullptr);
            connect(document, &KTextEditor::Document::documentSavedOrUploaded, textBox, [document, textBox] {
                textBox->setMarkdown(notebookToMarkdown(document->url().toLocalFile()));
            });
        } else {
            mainWindow->hideToolView(panel);
        }
    });

    return nullptr;
}

#include "plugin.moc"
