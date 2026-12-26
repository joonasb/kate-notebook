#include "plugin.h"

#include <KPluginFactory>

K_PLUGIN_CLASS_WITH_JSON(KateNotebookPlugin, "katenotebookplugin.json")

KateNotebookPlugin::KateNotebookPlugin(QObject* parent)
: KTextEditor::Plugin(parent)
{
}

QObject* KateNotebookPlugin::createView(KTextEditor::MainWindow* mainWindow)
{
    Q_UNUSED(mainWindow)
    return nullptr;
}

#include "plugin.moc"
