#include "plugin.h"
#include "notebook_view.h"

#include <KPluginFactory>
#include <KTextEditor/Document>
#include <KTextEditor/MainWindow>
#include <KTextEditor/View>
#include <QTimer>

K_PLUGIN_CLASS_WITH_JSON(KateNotebookPlugin, "katenotebookplugin.json")

KateNotebookPlugin::KateNotebookPlugin(QObject* parent)
: KTextEditor::Plugin(parent)
{
}

// Avaa notebookin omaan välilehteensä
static void openNotebook(KTextEditor::MainWindow* mainWindow, KTextEditor::Document* document)
{
    auto* notebookView = new NotebookView(document);
    notebookView->setWindowTitle("Notebook: " + document->url().fileName());
    mainWindow->addWidget(notebookView);

    // Päivitetään välilehti, kun tiedosto tallennetaan
    QObject::connect(document, &KTextEditor::Document::documentSavedOrUploaded, notebookView, [notebookView] {
        // Ei hukata soluihin kirjoitettuja muutoksia
        if (!notebookView->isModified()) {
            notebookView->load();
        }
    });
}

QObject* KateNotebookPlugin::createView(KTextEditor::MainWindow* mainWindow)
{
    // Ajetaan aina, kun käyttäjä avaa tiedoston tai vaihtaa välilehteä
    connect(mainWindow, &KTextEditor::MainWindow::viewChanged, this, [mainWindow](KTextEditor::View* view) {
        if (!view) {
            return;
        }

        KTextEditor::Document* document = view->document();

        // Avataan jokainen notebook vain kerran
        if (!document->url().fileName().endsWith(".ipynb") || document->property("notebookOpened").toBool()) {
            return;
        }

        document->setProperty("notebookOpened", true);

        // Odotetaan, että Kate on saanut tiedoston avattua
        QTimer::singleShot(0, document, [mainWindow, document] {
            openNotebook(mainWindow, document);
        });
    });

    return nullptr;
}

#include "plugin.moc"
