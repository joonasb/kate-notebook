#include "notebook_parser.h"

#include <QFile>
#include <QString>
#include <QTemporaryDir>
#include <QTemporaryFile>
#include <catch2/catch_test_macros.hpp>
#include <catch2/catch_tostring.hpp>

namespace Catch {

template <>
struct StringMaker<QString> {
    static std::string convert(const QString& value)
    {
        return value.toStdString();
    }
};

}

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

TEST_CASE("Parser rejects notebook without cells")
{
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());

    const QString filePath = tempDir.filePath("missing-cells.ipynb");

    QFile file(filePath);
    REQUIRE(file.open(QIODevice::WriteOnly));

    const QByteArray notebookJson = R"JSON({
        "metadata": {},
        "nbformat": 4,
        "nbformat_minor": 5
    })JSON";

    REQUIRE(file.write(notebookJson) == notebookJson.size());
    file.close();

    NotebookParser parser;

    CHECK_FALSE(parser.load(filePath));
}

TEST_CASE("Parser rejects invalid cell structure")
{
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());

    const QString filePath = tempDir.filePath("invalid-cell.ipynb");

    const QByteArray notebookJson = R"JSON({
        "cells": [
            "this is not a cell object"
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

    CHECK_FALSE(parser.load(filePath));
}

TEST_CASE("Parser rejects unknown cell type")
{
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());

    const QString filePath = tempDir.filePath("unknown-cell.ipynb");

    const QByteArray notebookJson = R"JSON({
        "cells": [
            {
                "cell_type": "unknown",
                "metadata": {},
                "source": ["Some content"]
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

    CHECK_FALSE(parser.load(filePath));
}

TEST_CASE("Parser handles unknown output type")
{
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());

    const QString filePath = tempDir.filePath("unknown-output.ipynb");

    const QByteArray notebookJson = R"JSON({
        "cells": [
            {
                "cell_type": "code",
                "execution_count": 1,
                "metadata": {},
                "outputs": [
                    {
                        "output_type": "future_output_type"
                    }
                ],
                "source": []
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
    REQUIRE(cells.at(0).outputs.size() == 1);

    CHECK(cells.at(0).outputs.at(0).type == OutputType::Unknown);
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

TEST_CASE("Parser reads all common output types")
{
    QTemporaryDir tempDir;
    REQUIRE(tempDir.isValid());

    const QString filePath = tempDir.filePath("outputs.ipynb");

    const QByteArray notebookJson = R"JSON({
        "cells": [
            {
                "cell_type": "code",
                "execution_count": 1,
                "metadata": {},
                "source": ["print('Hello')"],
                "outputs": [
                    {
                        "output_type": "stream",
                        "name": "stdout",
                        "text": ["Hello\n"]
                    },
                    {
                        "output_type": "display_data",
                        "data": {
                            "text/plain": "Display output"
                        },
                        "metadata": {}
                    },
                    {
                        "output_type": "execute_result",
                        "execution_count": 1,
                        "data": {
                            "text/plain": "42"
                        },
                        "metadata": {}
                    },
                    {
                        "output_type": "error",
                        "ename": "ValueError",
                        "evalue": "Something went wrong",
                        "traceback": ["Traceback information"]
                    }
                ]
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
    REQUIRE(cells.at(0).outputs.size() == 4);

    CHECK(cells.at(0).outputs.at(0).type == OutputType::Stream);
    CHECK(cells.at(0).outputs.at(1).type == OutputType::DisplayData);
    CHECK(cells.at(0).outputs.at(2).type == OutputType::ExecuteResult);
    CHECK(cells.at(0).outputs.at(3).type == OutputType::Error);

    INFO("Checking stream output name");
    CHECK(cells.at(0).outputs.at(0).name == "stdout");
    CAPTURE(cells.at(0).outputs.at(0).text);
    CHECK(cells.at(0).outputs.at(0).text == "Hello\n");

    // Display data
    CHECK(cells.at(0).outputs.at(1).data.value("text/plain").toString()
        == "Display output");

    // Execute result
    CHECK(cells.at(0).outputs.at(2).data.value("text/plain").toString()
        == "42");

    CHECK(cells.at(0).outputs.at(2).executionCount.toInt() == 1);

    // Error
    CHECK(cells.at(0).outputs.at(3).ename == "ValueError");
    CHECK(cells.at(0).outputs.at(3).evalue == "Something went wrong");

    REQUIRE(cells.at(0).outputs.at(3).traceback.size() == 1);
    CHECK(cells.at(0).outputs.at(3).traceback.at(0)
        == "Traceback information");
}

TEST_CASE("Parser preserves previous state after failed load")
{
    NotebookParser parser;

    REQUIRE(parser.load(
        QStringLiteral("../examples/example.ipynb")));

    const auto originalCells = parser.cells();
    const auto originalMetadata = parser.metadata();
    const int originalMinor = parser.nbformatMinor();

    QTemporaryFile invalidFile;
    REQUIRE(invalidFile.open());

    invalidFile.write(R"({"nbformat": 3, "cells": []})");
    invalidFile.close();

    CHECK_FALSE(parser.load(invalidFile.fileName()));

    CHECK(parser.cells().size() == originalCells.size());
    CHECK(parser.metadata() == originalMetadata);
    CHECK(parser.nbformatMinor() == originalMinor);
}
