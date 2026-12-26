#include "plugin.h"
#include "notebook_parser.h"

#include <KPluginFactory>
#include <KTextEditor/Document>
#include <KTextEditor/MainWindow>
#include <KTextEditor/View>
#include <QIcon>
#include <QTextEdit>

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

        const QString name = view->document()->url().fileName();

        if (name.endsWith(".ipynb")) {
            NotebookParser parser;

            if (!parser.load(view->document()->url().toLocalFile())) {
                return;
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

            textBox->setMarkdown(text);
            mainWindow->showToolView(panel);
        } else {
            mainWindow->hideToolView(panel);
        }
    });

    return nullptr;
}

#include "plugin.moc"
