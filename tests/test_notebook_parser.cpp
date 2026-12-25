#include "notebook_parser.h"

#include <catch2/catch_test_macros.hpp>

#include <QFile>
#include <QTemporaryDir>

TEST_CASE("Parser loads a valid notebook")
{
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());

    const QString filePath = tempDir.filePath("test.ipynb");

    const QByteArray notebookJson = R"JSON({
        "cells": [
            {
                "cell_type": "markdown",
                "metadata": {},
                "source": ["# Test notebook\n", "Markdown content"]
            },
            {
                "cell_type": "code",
                "execution_count": 1,
                "metadata": {},
                "outputs": [],
                "source": ["print('Hello')"]
            }
        ],
        "metadata": {},
        "nbformat": 4,
        "nbformat_minor": 5
    })JSON";

    QFile file(filePath);
    REQUIRE(file.open(QIODevice::WriteOnly));
    REQUIRE(file.write(notebookJson) == notebookJson.size());
    file.close();

    NotebookParser parser;

    REQUIRE(parser.load(filePath));

    const auto cells = parser.cells();

    REQUIRE(cells.size() == 2);

    CHECK(cells.at(0).type == CellType::Markdown);
    CHECK(cells.at(0).source == "# Test notebook\nMarkdown content");

    CHECK(cells.at(1).type == CellType::Code);
    CHECK(cells.at(1).source == "print('Hello')");
}


TEST_CASE("Parser rejects invalid JSON")
{
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());

    const QString filePath = tempDir.filePath("invalid.ipynb");

    QFile file(filePath);
    REQUIRE(file.open(QIODevice::WriteOnly));
    REQUIRE(file.write("{ invalid json }") == 16);
    file.close();

    NotebookParser parser;

    CHECK_FALSE(parser.load(filePath));
}
