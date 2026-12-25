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

TEST_CASE("Parser reads execution count")
{
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());

    const QString filePath = tempDir.filePath("execution.ipynb");

    const QByteArray notebookJson = R"JSON({
        "cells": [
            {
                "cell_type": "code",
                "execution_count": 42,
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

    REQUIRE(cells.size() == 1);
    CHECK(cells.at(0).executionCount.toInt() == 42);
}

TEST_CASE("Parser handles null execution count")
{
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());

    const QString filePath = tempDir.filePath("null_execution.ipynb");

    const QByteArray notebookJson = R"JSON({
        "cells": [
            {
                "cell_type": "code",
                "execution_count": null,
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

    REQUIRE(cells.size() == 1);
    CHECK(cells.at(0).executionCount.isNull());
}

TEST_CASE("Parser reads notebook metadata")
{
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());

    const QString filePath = tempDir.filePath("metadata.ipynb");

    const QByteArray notebookJson = R"JSON({
        "cells": [],
        "metadata": {
            "kernelspec": {
                "display_name": "Python 3",
                "language": "python",
                "name": "python3"
            }
        },
        "nbformat": 4,
        "nbformat_minor": 5
    })JSON";

    QFile file(filePath);
    REQUIRE(file.open(QIODevice::WriteOnly));
    REQUIRE(file.write(notebookJson) == notebookJson.size());
    file.close();

    NotebookParser parser;

    REQUIRE(parser.load(filePath));

    const auto metadata = parser.metadata();
    const auto kernelSpec = metadata.value("kernelspec").toObject();

    CHECK(kernelSpec.value("display_name").toString() == "Python 3");
    CHECK(kernelSpec.value("language").toString() == "python");
    CHECK(kernelSpec.value("name").toString() == "python3");
}

TEST_CASE("Parser reads nbformat minor version")
{
    QTemporaryDir dir;
    REQUIRE(dir.isValid());

    const QString filePath = dir.filePath("test.ipynb");

    QFile file(filePath);
    REQUIRE(file.open(QIODevice::WriteOnly));

    const QByteArray json = R"({
        "nbformat": 4,
        "nbformat_minor": 6,
        "metadata": {},
        "cells": []
    })";

    file.write(json);
    file.close();

    NotebookParser parser;
    REQUIRE(parser.load(filePath));
    REQUIRE(parser.nbformatMinor() == 6);
}
