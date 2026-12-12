/*
 * Copyright (C) 2023-present Stdware Collections (https://www.github.com/stdware)
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <QtCore/QByteArray>
#include <QtCore/QCoreApplication>
#include <QtCore/QDebug>
#include <QtCore/QFile>
#include <QtCore/QProcess>
#include <QtCore/QStringList>
#include <QtCore/QTemporaryDir>
#include <QtCore/QXmlStreamReader>
#include <QtTest/QTest>

#include <tuple>

/*
 * Execution of a test function in a child process of the test executable, for the test functions
 * that can crash or leave a process-wide state behind. The parent runs the current test function
 * and data row in the child and reports its result. The child receives the argument --child and
 * runs the body of the test function.
 */
namespace QwkTest {

    // Set in the child process.
    inline bool childProcess = false;

    // Removes --child from arguments, sets childProcess accordingly and returns the arguments.
    [[nodiscard]] inline QStringList takeChildArgument(QStringList arguments) {
        using namespace Qt::StringLiterals;
        childProcess = arguments.removeAll(u"--child"_s) > 0;
        return arguments;
    }

    /** @brief Keeps a GUI test alive across window destruction in parent and child processes. */
    template <class Test, class Application>
    int runWindowTest(Application &app) {
        app.setQuitOnLastWindowClosed(false);
        const auto arguments = takeChildArgument(app.arguments());
        Test test;
        return QTest::qExec(&test, arguments);
    }

    /** @brief Returns whether exactly the requested row passed without warnings or skips. */
    [[nodiscard]] inline bool passedRow(const QByteArray &report, QStringView function,
                                        QStringView tag) {
        QXmlStreamReader xml(report);
        bool selected = false;
        int passes = 0;
        while (!xml.atEnd()) {
            xml.readNext();
            if (!xml.isStartElement())
                continue;
            if (xml.name() == u"TestFunction") {
                const auto name = xml.attributes().value(u"name");
                selected = name == function;
                if (!selected && name != u"initTestCase" && name != u"cleanupTestCase")
                    return false;
            } else if (xml.name() == u"Message") {
                const auto type = xml.attributes().value(u"type");
                if (type == u"qwarn" || type == u"warn" || type == u"skip" || type == u"qcritical")
                    return false;
            } else if (xml.name() == u"Incident") {
                if (xml.attributes().value(u"type") != u"pass")
                    return false;
                QString row;
                while (xml.readNextStartElement()) {
                    if (xml.name() == u"DataTag")
                        row = xml.readElementText();
                    else
                        xml.skipCurrentElement();
                }
                if (selected) {
                    if (row != tag)
                        return false;
                    ++passes;
                }
            }
        }
        return !xml.hasError() && passes == 1;
    }

    /*
     * Runs the current test function and data row in a child process and verifies that the child
     * exits normally with code 0 within 5 seconds. A failure message contains the exit code, the
     * output and the report of the child.
     */
    inline void runCurrentTestInChildProcess() {
        using namespace Qt::StringLiterals;
        QTemporaryDir reports;
        QVERIFY(reports.isValid());
        const auto path = reports.filePath(u"child.xml"_s);
        QProcess child;
        child.setProcessChannelMode(QProcess::MergedChannels);
        const QString function = QString::fromUtf8(QTest::currentTestFunction());
        const QString tag = QString::fromUtf8(QTest::currentDataTag());
        const auto selector = tag.isEmpty() ? function : function + u':' + tag;
        child.start(QCoreApplication::applicationFilePath(),
                    {u"--child"_s, selector, u"-o"_s, path + u",xml"_s});
        QVERIFY(child.waitForStarted(2000));
        const bool finished = child.waitForFinished(5000);
        if (!finished) {
            child.kill();
            // The result is irrelevant, because the test has already failed.
            std::ignore = child.waitForFinished(1000);
        }
        QFile report(path);
        const auto messages = child.readAll();
        const auto xml = report.open(QIODevice::ReadOnly) ? report.readAll() : QByteArray();
        const auto output =
            "Child exit: "_ba + QByteArray::number(child.exitCode()) + '\n' + messages + xml;
        if (!messages.isEmpty())
            qInfo().noquote() << QString::fromLocal8Bit(messages);
        QVERIFY2(finished, output.constData());
        QVERIFY2(child.exitStatus() == QProcess::NormalExit && child.exitCode() == 0,
                 output.constData());
        QVERIFY2(passedRow(xml, function, tag), output.constData());
    }

    /** @brief Runs the current row in a child and returns whether the caller is the parent. */
    [[nodiscard]] inline bool runInChildProcess() {
        if (childProcess)
            return false;
        runCurrentTestInChildProcess();
        return true;
    }

}
