#include "notebook_parser.h"
#include "notebook_serializer.h"

#include <catch2/catch_test_macros.hpp>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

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
    metadata.insert("language_info", QJsonObject { { "name", "python" } });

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

    const auto& loadedOutput = loadedCells.at(1).outputs.at(0);

    CHECK(loadedOutput.type == OutputType::Stream);
    CHECK(loadedOutput.name == "stdout");
    CHECK(loadedOutput.text == "Hello from Jupyter!");
}

TEST_CASE("Serializer preserves cell id")
{
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());

    const QString inputPath = tempDir.filePath("input.ipynb");
    const QString outputPath = tempDir.filePath("output.ipynb");

    // Luodaan pieni notebook, jonka solulla on id
    QFile input(inputPath);
    REQUIRE(input.open(QIODevice::WriteOnly));
    input.write(R"({
        "cells": [
            { "cell_type": "markdown", "id": "abc123", "attachments": {"kuva.png": {"image/png": "testi123"}}, "metadata": {}, "source": "Moi" }
        ],
        "metadata": {},
        "nbformat": 4,
        "nbformat_minor": 5
    })");
    input.close();

    // TODO 1: luo NotebookParser ja lataa inputPath
    NotebookParser parser;
    REQUIRE(parser.load(inputPath));

    // TODO 2: luo NotebookSerializer ja tallenna outputPathiin
    NotebookSerializer serializer;
    REQUIRE(serializer.save(outputPath, parser.cells(), parser.metadata(), parser.nbformatMinor()));

    // Luetaan tallennettu tiedosto suoraan JSONina
    QFile output(outputPath);
    REQUIRE(output.open(QIODevice::ReadOnly));
    const QJsonObject root = QJsonDocument::fromJson(output.readAll()).object();
    const QJsonObject cell = root.value("cells").toArray().at(0).toObject();

    // TODO 3: tarkista, että cellin "id" on "abc123"
    CHECK(cell.value("id").toString() == "abc123");

    const QJsonObject image = cell.value("attachments").toObject().value("kuva.png").toObject();
    CHECK(image.value("image/png").toString() == "testi123");
}

TEST_CASE("Serializer preserves unknown fields")
{
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());

    const QString inputPath = tempDir.filePath("input.ipynb");
    const QString outputPath = tempDir.filePath("output.ipynb");

    // Notebook, jonka solussa ja tulosteessa on ohjelmalle tuntematon kenttä
    QFile input(inputPath);
    REQUIRE(input.open(QIODevice::WriteOnly));
    input.write(R"({
        "cells": [
            {
                "cell_type": "code", "execution_count": 1, "metadata": {}, "source": "1 + 1",
                "cell_extra": "solu",
                "outputs": [
                    { "output_type": "stream", "name": "stdout", "text": "2", "output_extra": "tuloste" }
                ]
            }
        ],
        "metadata": {},
        "nbformat": 4,
        "nbformat_minor": 4
    })");
    input.close();

    NotebookParser parser;
    REQUIRE(parser.load(inputPath));

    NotebookSerializer serializer;
    REQUIRE(serializer.save(outputPath, parser.cells(), parser.metadata(), parser.nbformatMinor()));

    QFile output(outputPath);
    REQUIRE(output.open(QIODevice::ReadOnly));
    const QJsonObject root = QJsonDocument::fromJson(output.readAll()).object();
    const QJsonObject cell = root.value("cells").toArray().at(0).toObject();
    const QJsonObject cellOutput = cell.value("outputs").toArray().at(0).toObject();

    CHECK(cell.value("cell_extra").toString() == "solu");
    CHECK(cellOutput.value("output_extra").toString() == "tuloste");
}
