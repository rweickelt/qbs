/****************************************************************************
**
** Copyright (C) 2017 The Qt Company Ltd.
** Contact: https://www.qt.io/licensing/
**
** This file is part of Qbs.
**
** $QT_BEGIN_LICENSE:GPL-EXCEPT$
** Commercial License Usage
** Licensees holding valid commercial Qt licenses may use this file in
** accordance with the commercial license agreement provided with the
** Software or, alternatively, in accordance with the terms contained in
** a written agreement between you and The Qt Company. For licensing terms
** and conditions see https://www.qt.io/terms-conditions. For further
** information use the contact form at https://www.qt.io/contact-us.
**
** GNU General Public License Usage
** Alternatively, this file may be used under the terms of the GNU
** General Public License version 3 as published by the Free Software
** Foundation with exceptions as appearing in the file LICENSE.GPL3-EXCEPT
** included in the packaging of this file. Please review the following
** information to ensure the GNU General Public License requirements will
** be met: https://www.gnu.org/licenses/gpl-3.0.html.
**
** $QT_END_LICENSE$
**
****************************************************************************/

#include "tst_xcodegen.h"

#include "../shared.h"

#include <io/opensteppropertylist.h>
#include <pbx/pbxobject.h>
#include <pbx/xcbuildconfiguration.h>

#include <tools/hostosinfo.h>
#include <tools/installoptions.h>

#include <QtCore/qdir.h>
#include <QtCore/qfile.h>

#include <QtCore/qjsonarray.h>
#include <QtCore/qjsondocument.h>
#include <QtCore/qjsonobject.h>

#include <QtTest/qtest.h>

using qbs::InstallOptions;
using qbs::Version;
using qbs::Internal::HostOsInfo;

int TestXcodeGen::runProcess(
    const QString &exec, const QStringList &args, QByteArray &stdErr, QByteArray &stdOut)
{
    QProcess process;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    process.setProcessEnvironment(env);

    process.start(exec, args);
    const int waitTime = 10 * 60000;
    if (!process.waitForStarted() || !process.waitForFinished(waitTime)) {
        stdErr = process.readAllStandardError();
        return -1;
    }

    stdErr = process.readAllStandardError();
    stdOut = process.readAllStandardOutput();
    sanitizeOutput(&stdErr);
    sanitizeOutput(&stdOut);

    if (process.exitStatus() != QProcess::NormalExit || process.exitCode() != 0) {
        if (!stdErr.isEmpty())
            qDebug("%s", stdErr.constData());
        if (!stdOut.isEmpty())
            qDebug("%s", stdOut.constData());
    }

    return process.exitStatus() == QProcess::NormalExit ? process.exitCode() : -1;
}

TestXcodeGen::TestXcodeGen()
    : TestBlackboxBase(SRCDIR "/testdata-xcodegen", "blackbox-xcodegen")
{}

void TestXcodeGen::initTestCase()
{
    if (!HostOsInfo::isMacosHost()) {
        QSKIP("only applies on macOS");
        return;
    }

    TestBlackboxBase::initTestCase();
}

void TestXcodeGen::openStepPropertyList_types()
{
    {
        PBXObjectMap obj;
        obj.insert({PBXObjectIdentifier{"id"}, PBXObjectValue("value")});
        const auto s = OpenStepPropertyList::toString(obj);
        QCOMPARE(s, std::string("{\n\tid = value;\n}\n"));
    }

    {
        PBXObjectMap obj;
        obj.insert({PBXObjectIdentifier{"id"}, PBXObjectArray{PBXObjectValue("value")}});
        const auto s = OpenStepPropertyList::toString(obj);
        QCOMPARE(s, std::string("{\n\tid = (\n\t\tvalue,\n\t);\n}\n"));
    }

    {
        PBXObjectMap obj;
        obj.insert({PBXObjectIdentifier{"id"}, PBXObjectValue(std::string("value"))});
        const auto s = OpenStepPropertyList::toString(obj);
        QCOMPARE(s, std::string("{\n\tid = value;\n}\n"));
    }

    {
        PBXObjectMap obj;
        obj.insert({PBXObjectIdentifier{"id"}, PBXObjectValue(1.5)});
        const auto s = OpenStepPropertyList::toString(obj);
        QCOMPARE(s, std::string("{\n\tid = 1.5;\n}\n"));
    }

    {
        PBXObjectMap obj;
        obj.insert({PBXObjectIdentifier{"id"}, PBXObjectValue(int64_t(8))});
        const auto s = OpenStepPropertyList::toString(obj);
        QCOMPARE(s, std::string("{\n\tid = 8;\n}\n"));
    }

    {
        PBXObjectMap obj;
        obj.insert({PBXObjectIdentifier{"id"}, PBXObjectValue(uint64_t(10))});
        const auto s = OpenStepPropertyList::toString(obj);
        QCOMPARE(s, std::string("{\n\tid = 10;\n}\n"));
    }

    {
        PBXObjectMap obj;
        obj.insert({PBXObjectIdentifier{"id"}, PBXObjectValue::fromBool(true)});
        const auto s = OpenStepPropertyList::toString(obj);
        QCOMPARE(s, std::string("{\n\tid = YES;\n}\n"));
    }

    {
        PBXObjectMap obj;
        obj.insert({PBXObjectIdentifier{"id"}, PBXObjectValue::fromBool(false)});
        const auto s = OpenStepPropertyList::toString(obj);
        QCOMPARE(s, std::string("{\n\tid = NO;\n}\n"));
    }

    {
        PBXObjectMap obj;
        obj.insert(
            {PBXObjectIdentifier{"id"},
             PBXObjectArray{
                 PBXObjectValue(std::string("value1")), PBXObjectValue(std::string("value2"))}});
        const auto s = OpenStepPropertyList::toString(obj);
        QCOMPARE(s, std::string("{\n\tid = (\n\t\tvalue1,\n\t\tvalue2,\n\t);\n}\n"));
    }

    {
        PBXObjectMap innerObj;
        innerObj.insert({PBXObjectIdentifier{"thing"}, PBXObjectValue::fromBool(true)});

        PBXObjectMap obj;
        obj.insert({PBXObjectIdentifier{"id"}, PBXObjectValue(innerObj)});
        const auto s = OpenStepPropertyList::toString(obj);
        QCOMPARE(s, std::string("{\n\tid = {\n\t\tthing = YES;\n\t};\n}\n"));
    }
}

void TestXcodeGen::simpleApp()
{
    QDir::setCurrent(testDataDir + "/simple-app");
    QbsRunParameters params;
    params.command = "generate";
    params.arguments << "--generator" << "xcode";
    params.arguments << "config:Release";
    QCOMPARE(runQbs(params), 0);

    const auto pbxprojFilePath = testDataDir + "/simple-app/simple-app.xcodeproj/project.pbxproj";
    QVERIFY2(QFile::exists(pbxprojFilePath), m_qbsStdout.constData());

    QByteArray xcStdOut, xcStdErr;
    QVERIFY2(
        runProcess("xcodebuild", {"-scheme", "simple-app"}, xcStdOut, xcStdErr) == 0,
        xcStdOut.constData());
}

void TestXcodeGen::examples()
{
    QFETCH(QString, projectName);
    QFETCH(QString, baseName);
    QFETCH(QString, scheme);

    const bool ok = QDir(testDataDir).mkpath("examples/" + projectName)
                    && QDir::setCurrent(testDataDir + "/examples/" + projectName);
    QVERIFY(ok);
    QbsRunParameters params;
    params.command = "generate";
    params.arguments << "-f"
                     << (SRCDIR "/../../../examples/" + projectName + "/" + baseName + ".qbs");
    params.arguments << "--generator" << "xcode";
    params.arguments << "config:Release";
    QCOMPARE(runQbs(params), 0);

    const auto pbxprojFilePath = testDataDir + "/examples/" + projectName + "/" + baseName
                                 + ".xcodeproj/project.pbxproj";
    QVERIFY2(QFile::exists(pbxprojFilePath), m_qbsStdout.constData());

    QStringList xcodeArgs;
    if (!scheme.isEmpty())
        xcodeArgs << QStringLiteral("-scheme") << scheme;

    QByteArray xcStdOut, xcStdErr;
    QVERIFY2(runProcess("xcodebuild", xcodeArgs, xcStdOut, xcStdErr) == 0, xcStdOut.constData());
}

void TestXcodeGen::examples_data()
{
    QTest::addColumn<QString>("projectName");
    QTest::addColumn<QString>("baseName");
    QTest::addColumn<QString>("scheme");
    QTest::newRow("cocoa-application") << "cocoa-application"
                                       << "cocoa-application" << QString();
    QTest::newRow("cocoa-touch-application") << "cocoa-touch-application"
                                             << "cocoa-touch-application" << QString();
    QTest::newRow("qbs") << "../"
                         << "qbs" << QStringLiteral("version");
}

QTEST_MAIN(TestXcodeGen)
