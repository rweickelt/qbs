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

#include "xcconfigwriter.h"
#include "opensteppropertylist.h"
#include "pbx/xcbuildconfiguration.h"

#include <tools/iosutils.h>
#include <tools/stringutils.h>

#include <stdexcept>

namespace qbs {

using namespace Internal;

class XCConfigWriterPrivate
{
public:
    XCConfigWriterPrivate(std::ostream *device)
        : device(device)
    {}
    std::ostream *device;
};

XCConfigWriter::XCConfigWriter(std::ostream *device)
    : d(std::make_unique<XCConfigWriterPrivate>(device))
{}

XCConfigWriter::~XCConfigWriter() = default;

static std::string xcconfigToString(const PBXObjectValue &object)
{
    switch (object.type()) {
    case PBXObjectValue::String:
        return object.get<std::string>(); // don't call formatString; quotes are literal in xcconfig
    case PBXObjectValue::Array: {
        std::vector<std::string> string;
        for (const auto &item : object.get<PBXObjectArray>())
            string.push_back(xcconfigToString(item));
        return join(string, " ");
    }
    default:
        throw std::invalid_argument(
            "Unsupported PBXObjectType " + std::to_string(object.type())
            + " in xcconfig value; only strings and string arrays are supported");
    }
}

bool XCConfigWriter::write(const XCConfig *project)
{
    if (!project)
        return false;

    for (const auto &entry : project->entries()) {
        if (auto include = std::dynamic_pointer_cast<XCConfigInclude>(entry)) {
            if (!fwrite("#include", d->device))
                return false;

            if (include->optional) {
                if (!fwrite("?", d->device))
                    return false;
            }

            if (!fwrite(" \"", d->device))
                return false;

            if (!fwrite(include->path, d->device))
                return false;

            if (!fwrite("\"", d->device))
                return false;

            if (!fwrite("\n", d->device))
                return false;
        }

        if (auto assignment = std::dynamic_pointer_cast<XCConfigAssignment>(entry)) {
            const auto assignmentKey = XCBuildConfiguration::buildSettingKey(
                assignment->key, assignment->condition);
            if (!fwrite(assignmentKey, d->device))
                return false;

            if (!fwrite(" = ", d->device))
                return false;

            if (assignment->inherit) {
                if (!fwrite("$(inherit)", d->device))
                    return false;
            }

            const auto value = xcconfigToString(assignment->value);
            if (!value.empty()) {
                if (assignment->inherit) {
                    if (!fwrite(" ", d->device))
                        return false;
                }

                if (!fwrite(value, d->device))
                    return false;
            }

            if (!fwrite("\n", d->device))
                return false;
        }
    }

    return true;
}

} // namespace qbs
