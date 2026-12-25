#include "notebook_parser.h"
#include "notebook_serializer.h"

#include <catch2/catch_test_macros.hpp>

#include <QTemporaryDir>

TEST_CASE("Serializer saves and reloads a notebook")
{
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());

    const QString filePath = tempDir.filePath("roundtrip.ipynb");

    NotebookCell markdownCell;
    markdownCell.type = CellType::Markdown;
    markdownCell.source = "# Test notebook";

    NotebookCell codeCell;
    codeCell.type = CellType::Code;
    codeCell.source = "print('Hello')";
    codeCell.executionCount = 1;

    NotebookOutput output;
    output.type = OutputType::Stream;
    output.name = "stdout";
    output.text = "Hello from Jupyter!";

    codeCell.outputs.append(output);

    QList<NotebookCell> cells = {
        markdownCell,
        codeCell
    };

    QJsonObject metadata;
    metadata.insert("language_info", QJsonObject{
        {"name", "python"}
    });

    NotebookSerializer serializer;

    REQUIRE(serializer.save(filePath, cells, metadata, 5));

    NotebookParser parser;

    REQUIRE(parser.load(filePath));

    const auto loadedCells = parser.cells();

    REQUIRE(loadedCells.size() == 2);

    CHECK(loadedCells.at(0).type == CellType::Markdown);
    CHECK(loadedCells.at(0).source == "# Test notebook");

    CHECK(loadedCells.at(1).type == CellType::Code);
    CHECK(loadedCells.at(1).source == "print('Hello')");
    CHECK(loadedCells.at(1).executionCount == 1);

    CHECK(parser.metadata() == metadata);
    CHECK(parser.nbformatMinor() == 5);

    REQUIRE(loadedCells.at(1).outputs.size() == 1);

    const auto &loadedOutput = loadedCells.at(1).outputs.at(0);

    CHECK(loadedOutput.type == OutputType::Stream);
    CHECK(loadedOutput.name == "stdout");
    CHECK(loadedOutput.text == "Hello from Jupyter!");
}
