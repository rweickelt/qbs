/****************************************************************************
**
** Copyright (C) 2018 The Qt Company Ltd.
** Contact: https://www.qt.io/licensing/
**
** This file is part of Qbs.
**
** $QT_BEGIN_LICENSE:LGPL$
** Commercial License Usage
** Licensees holding valid commercial Qt licenses may use this file in
** accordance with the commercial license agreement provided with the
** Software or, alternatively, in accordance with the terms contained in
** a written agreement between you and The Qt Company. For licensing terms
** and conditions see https://www.qt.io/terms-conditions. For further
** information use the contact form at https://www.qt.io/contact-us.
**
** GNU Lesser General Public License Usage
** Alternatively, this file may be used under the terms of the GNU Lesser
** General Public License version 3 as published by the Free Software
** Foundation and appearing in the file LICENSE.LGPL3 included in the
** packaging of this file. Please review the following information to
** ensure the GNU Lesser General Public License version 3 requirements
** will be met: https://www.gnu.org/licenses/lgpl-3.0.html.
**
** GNU General Public License Usage
** Alternatively, this file may be used under the terms of the GNU
** General Public License version 2.0 or (at your option) the GNU General
** Public license version 3 or any later version approved by the KDE Free
** Qt Foundation. The licenses are as published by the Free Software
** Foundation and appearing in the file LICENSE.GPL2 and LICENSE.GPL3
** included in the packaging of this file. Please review the following
** information to ensure the GNU General Public License requirements will
** be met: https://www.gnu.org/licenses/gpl-2.0.html and
** https://www.gnu.org/licenses/gpl-3.0.html.
**
** $QT_END_LICENSE$
**
****************************************************************************/

#include "xcschemewriter.h"

#include "../pbx/pbxfilereference.h"
#include "../pbx/pbxproject.h"
#include "../pbx/pbxtarget.h"

#include <QtCore/qdir.h>
#include <QtCore/qfile.h>
#include <QtCore/qxmlstream.h>

static const QString yes = QStringLiteral("YES");
static const QString no = QStringLiteral("NO");

namespace qbs {

class XCSchemeWriterPrivate
{
public:
    XCSchemeWriterPrivate(std::string filePath)
        : filePath(std::move(filePath))
    {}
    std::string filePath;
};

XCSchemeWriter::XCSchemeWriter(std::string filePath)
    : d(std::make_unique<XCSchemeWriterPrivate>(std::move(filePath)))
{}

XCSchemeWriter::~XCSchemeWriter() = default;

bool XCSchemeWriter::write(const XCScheme *scheme)
{
    if (!scheme)
        return false;

    QFile file(QString::fromStdString(d->filePath));
    if (file.open(QIODevice::WriteOnly)) {
        QXmlStreamWriter writer(&file);
        writer.setAutoFormatting(true);
        writer.setAutoFormattingIndent(2);

        writer.writeStartDocument();
        writer.writeStartElement(QStringLiteral("Scheme"));

        // now the "actions"
        writer.writeStartElement(QStringLiteral("BuildAction"));
        writer.writeAttribute(
            QStringLiteral("parallelizeBuildables"), scheme->parallelizeBuildables() ? yes : no);
        writer.writeAttribute(
            QStringLiteral("buildImplicitDependencies"),
            scheme->buildImplicitDependencies() ? yes : no);
        writer.writeStartElement(QStringLiteral("BuildActionEntries"));
        writer.writeStartElement(QStringLiteral("BuildActionEntry"));
        writer.writeAttribute(QStringLiteral("buildForTesting"), yes);
        writer.writeAttribute(QStringLiteral("buildForRunning"), yes);
        writer.writeAttribute(QStringLiteral("buildForProfiling"), yes);
        writer.writeAttribute(QStringLiteral("buildForArchiving"), yes);
        writer.writeAttribute(QStringLiteral("buildForAnalyzing"), yes);
        writer.writeStartElement(QStringLiteral("BuildableReference"));
        writer.writeAttribute(QStringLiteral("BuildableIdentifier"), QStringLiteral("primary"));

        if (auto target = scheme->target().lock()) {
            writer.writeAttribute(
                QStringLiteral("BlueprintIdentifier"),
                QString::fromStdString(target->identifier().identifier()));
            writer.writeAttribute(
                QStringLiteral("BlueprintName"), QString::fromStdString(target->name()));
            if (auto productRef = target->productReference().lock())
                writer.writeAttribute(
                    QStringLiteral("BuildableName"), QString::fromStdString(productRef->name()));
        }
        if (auto project = scheme->project().lock()) {
            const auto relativePath
                = QDir(QString::fromStdString(project->projectDirPath()))
                      .relativeFilePath(QString::fromStdString(project->projectWrapperPath()));
            writer.writeAttribute(
                QStringLiteral("ReferencedContainer"),
                QString(QStringLiteral("container:%1")).arg(relativePath));
        }
        writer.writeEndElement();
        writer.writeEndElement();
        writer.writeEndElement();
        writer.writeEndElement();

        if (scheme->isRunnable()) {
            writer.writeStartElement(QStringLiteral("LaunchAction"));

            if (!scheme->target().expired()) {
                writer.writeStartElement(QStringLiteral("BuildableProductRunnable"));
                writer.writeAttribute(QStringLiteral("runnableDebuggingMode"), QStringLiteral("0"));
                writer.writeStartElement(QStringLiteral("BuildableReference"));
                writer.writeAttribute(
                    QStringLiteral("BuildableIdentifier"), QStringLiteral("primary"));
                if (auto target = scheme->target().lock()) {
                    writer.writeAttribute(
                        QStringLiteral("BlueprintIdentifier"),
                        QString::fromStdString(target->identifier().identifier()));
                    writer.writeAttribute(
                        QStringLiteral("BlueprintName"), QString::fromStdString(target->name()));
                    if (auto productRef = target->productReference().lock())
                        writer.writeAttribute(
                            QStringLiteral("BuildableName"),
                            QString::fromStdString(productRef->name()));
                }
                if (auto project = scheme->project().lock()) {
                    const auto relativePath
                        = QDir(QString::fromStdString(project->projectDirPath()))
                              .relativeFilePath(
                                  QString::fromStdString(project->projectWrapperPath()));
                    writer.writeAttribute(
                        QStringLiteral("ReferencedContainer"),
                        QString(QStringLiteral("container:%1")).arg(relativePath));
                }
                writer.writeEndElement();
                writer.writeEndElement();
            } else if (!scheme->customExecutableFilePath().empty()) {
                writer.writeStartElement(QStringLiteral("PathRunnable"));
                writer.writeAttribute(
                    QStringLiteral("FilePath"),
                    QString::fromStdString(scheme->customExecutableFilePath()));
                writer.writeEndElement();
            }

            writer.writeStartElement(QStringLiteral("EnvironmentVariables"));
            for (const auto &it : scheme->runEnvironment()) {
                writer.writeStartElement(QStringLiteral("EnvironmentVariable"));
                writer.writeAttribute(QStringLiteral("key"), QString::fromStdString(it.first));
                writer.writeAttribute(QStringLiteral("value"), QString::fromStdString(it.second));
                writer.writeAttribute(QStringLiteral("isEnabled"), yes);
                writer.writeEndElement();
            }
            writer.writeEndElement();

            writer.writeEndElement();
        }

        writer.writeEndElement();
        writer.writeEndDocument();

        return file.error() == QFile::NoError;
    }

    return false;
}

} // namespace qbs
