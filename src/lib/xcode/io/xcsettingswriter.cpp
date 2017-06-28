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

#include "xcsettingswriter.h"

#include <QtCore/qfile.h>
#include <QtCore/qxmlstream.h>

namespace qbs {

class XCSettingsWriterPrivate
{
public:
    XCSettingsWriterPrivate(std::string filePath)
        : filePath(std::move(filePath))
    {}
    std::string filePath;
};

XCSettingsWriter::XCSettingsWriter(std::string filePath)
    : d(std::make_unique<XCSettingsWriterPrivate>(std::move(filePath)))
{}

XCSettingsWriter::~XCSettingsWriter() = default;

bool XCSettingsWriter::write(const XCSettings *settings)
{
    if (!settings)
        return false;

    QFile file(QString::fromStdString(d->filePath));
    if (file.open(QIODevice::WriteOnly)) {
        QXmlStreamWriter writer(&file);
        writer.setAutoFormatting(true);
        writer.setAutoFormattingIndent(-1);

        writer.writeStartDocument();
        writer.writeDTD(QStringLiteral(
            "<!DOCTYPE plist PUBLIC \"-//Apple//DTD PLIST 1.0//EN\" "
            "\"http://www.apple.com/DTDs/PropertyList-1.0.dtd\">"));

        writer.writeStartElement(QStringLiteral("plist"));
        writer.writeAttribute(QStringLiteral("version"), QStringLiteral("1.0"));
        writer.writeStartElement(QStringLiteral("dict"));

        writer.writeTextElement(
            QStringLiteral("key"),
            QStringLiteral("IDEWorkspaceSharedSettings_AutocreateContextsIfNeeded"));
        writer.writeEmptyElement(
            settings->autocreateSchemes() ? QStringLiteral("true") : QStringLiteral("false"));

        writer.writeEndElement(); // </dict>
        writer.writeEndElement(); // </plist>
        writer.writeEndDocument();

        return file.error() == QFile::NoError;
    }

    return false;
}

} // namespace qbs
