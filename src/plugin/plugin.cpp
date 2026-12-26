#include "plugin.h"
#include "notebook_parser.h"

#include <KPluginFactory>
#include <KTextEditor/Document>
#include <KTextEditor/MainWindow>
#include <KTextEditor/Message>
#include <KTextEditor/View>

K_PLUGIN_CLASS_WITH_JSON(KateNotebookPlugin, "katenotebookplugin.json")

KateNotebookPlugin::KateNotebookPlugin(QObject* parent)
: KTextEditor::Plugin(parent)
{
}

QObject* KateNotebookPlugin::createView(KTextEditor::MainWindow* mainWindow)
{
    connect(mainWindow, &KTextEditor::MainWindow::viewChanged, this, [](KTextEditor::View* view) {
        if (!view) {
            return;
        }

        const QString name = view->document()->url().fileName();

        if (name.endsWith(".ipynb")) {

            NotebookParser parser;

            if (!parser.load(view->document()->url().toLocalFile())) {
                return;
            }

            const QString text = QString("Notebook avattu, %1 solua").arg(parser.cells().size());
            auto* message = new KTextEditor::Message(text);

            message->setAutoHide(3000);
            view->document()->postMessage(message);
        }
    });

    return nullptr;
}

#include "plugin.moc"
