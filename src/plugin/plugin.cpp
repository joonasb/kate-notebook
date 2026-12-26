#include "plugin.h"
#include "notebook_parser.h"

#include <KPluginFactory>
#include <KTextEditor/Document>
#include <KTextEditor/MainWindow>
#include <KTextEditor/View>
#include <QIcon>
#include <QPlainTextEdit>

K_PLUGIN_CLASS_WITH_JSON(KateNotebookPlugin, "katenotebookplugin.json")

KateNotebookPlugin::KateNotebookPlugin(QObject* parent)
: KTextEditor::Plugin(parent)
{
}

QObject* KateNotebookPlugin::createView(KTextEditor::MainWindow* mainWindow)
{
    // Luodaan sivupaneeli ja sen sisään tekstilaatikko
    QWidget* panel = mainWindow->createToolView(this, "kate_notebook", KTextEditor::MainWindow::Right, QIcon::fromTheme("text-x-generic"), "Notebook");

    auto* textBox = new QPlainTextEdit(panel);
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
                    text += "[Koodi]\n";
                } else {
                    text += "[Teksti]\n";
                }

                text += cell.source + "\n\n";

                for (const NotebookOutput& output : cell.outputs) {
                    if (!output.text.isEmpty()) {
                        text += "[Tulos]\n" + output.text + "\n";
                    }

                    const QString result = output.data.value("text/plain").toVariant().toStringList().join("");

                    if (!result.isEmpty()) {
                        text += "[Tulos]\n" + result + "\n\n";
                    }

                    if (output.type == OutputType::Error) {
                        text += "[Virhe]\n" + output.ename + ": " + output.evalue + "\n\n";
                    }
                }
            }

            textBox->setPlainText(text);
            mainWindow->showToolView(panel);
        }
    });

    return nullptr;
}

#include "plugin.moc"
