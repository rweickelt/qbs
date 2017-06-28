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

#include "pbxprojectwriter.h"
#include "opensteppropertylist.h"

#include "pbx/pbxbuildfile.h"
#include "pbx/pbxbuildphase.h"
#include "pbx/pbxbuildrule.h"
#include "pbx/pbxcontaineritemproxy.h"
#include "pbx/pbxgroup.h"
#include "pbx/pbxnativetarget.h"
#include "pbx/pbxproject.h"
#include "pbx/pbxtargetdependency.h"
#include "pbx/xcbuildconfiguration.h"
#include "pbx/xcconfigurationlist.h"

#include <tools/iosutils.h>

namespace qbs {

using namespace Internal;

class PBXProjectWriterPrivate
{
public:
    PBXProjectWriterPrivate(std::ostream *device)
        : device(device)
    {}
    std::ostream * const device;
};

PBXProjectWriter::PBXProjectWriter(std::ostream *device)
    : d(std::make_unique<PBXProjectWriterPrivate>(device))
{}

PBXProjectWriter::~PBXProjectWriter() = default;

static void writeGroup(PBXObjectMap &objects, const std::shared_ptr<PBXGroup> &group)
{
    objects.insert({group->identifier(), PBXObjectValue(group->toMap())});
    for (const auto &child : group->children()) {
        if (const auto &group = std::dynamic_pointer_cast<PBXGroup>(child))
            writeGroup(objects, group);
        else
            objects.insert({child->identifier(), PBXObjectValue(child->toMap())});
    }
}

bool PBXProjectWriter::write(const PBXProject *project)
{
    PBXObjectMap objects;
    objects.insert({project->identifier(), PBXObjectValue(project->toMap())});

    // Add the project's root group (i.e. the root node in the file tree which contains everything)
    writeGroup(objects, project->rootGroup());

    // Add the project's build configuration list and build configurations to the object map
    objects.insert(
        {project->buildConfigurationList()->identifier(),
         PBXObjectValue(project->buildConfigurationList()->toMap())});
    for (const auto &configuration : project->buildConfigurationList()->buildConfigurations())
        objects.insert({configuration->identifier(), PBXObjectValue(configuration->toMap())});

    // Add the build targets to the object map
    for (const auto &target : project->targets()) {
        objects.insert({target->identifier(), PBXObjectValue(target->toMap())});

        // Add the target's build configuration list and build configurations to the object map
        objects.insert(
            {target->buildConfigurationList()->identifier(),
             PBXObjectValue(target->buildConfigurationList()->toMap())});
        for (const auto &configuration : target->buildConfigurationList()->buildConfigurations())
            objects.insert({configuration->identifier(), PBXObjectValue(configuration->toMap())});

        // Add the target's dependency objects to the object map
        for (const auto &dependency : target->targetDependencies()) {
            objects.insert({dependency->identifier(), PBXObjectValue(dependency->toMap())});

            if (dependency->targetProxy())
                objects.insert(
                    {dependency->targetProxy()->identifier(),
                     PBXObjectValue(dependency->targetProxy()->toMap())});
        }

        // Add the target's build phases...
        for (const auto &buildPhase : target->buildPhases()) {
            objects.insert({buildPhase->identifier(), PBXObjectValue(buildPhase->toMap())});

            // And each of the files within
            for (const auto &buildFile : buildPhase->buildFiles())
                objects.insert({buildFile->identifier(), PBXObjectValue(buildFile->toMap())});
        }

        // Add the target's build rules...
        if (const auto &nativeTarget = std::dynamic_pointer_cast<PBXNativeTarget>(target)) {
            for (const auto &buildRule : nativeTarget->buildRules())
                objects.insert({buildRule->identifier(), PBXObjectValue(buildRule->toMap())});
        }
    }

    // add all subobjects to objects map!

    // Build the root pbxproj object map
    PBXObjectMap map;
    map.insert({PBXObjectIdentifier{"archiveVersion"}, PBXObjectValue("1")});
    map.insert({PBXObjectIdentifier{"classes"}, PBXObjectMap()});
    map.insert({PBXObjectIdentifier{"objectVersion"}, PBXObjectValue("46")});
    map.insert({PBXObjectIdentifier{"objects"}, PBXObjectValue(objects)});
    map.insert({PBXObjectIdentifier{"rootObject"}, PBXObjectValue(project->identifier())});

    if (!fwrite("// !$*UTF8*$!\n", d->device))
        return false;

    if (!fwrite(OpenStepPropertyList::toString(map), d->device))
        return false;

    return true;
}

} // namespace qbs
