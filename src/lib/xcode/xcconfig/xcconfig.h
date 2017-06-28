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

#ifndef XCCONFIG_H
#define XCCONFIG_H

#include <pbx/pbxobject.h>

#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace qbs {

struct XCConfigEntry
{
    virtual ~XCConfigEntry() = default;
};

/*!
 * \brief The XCConfigInclude struct represents an #include statement
 * in an Xcode configuration settings file.
 */
struct XCConfigInclude : XCConfigEntry
{
    /*!
     * \brief path Relative or absolute path to the other .xcconfig file to be included.
     */
    std::string path;

    /*!
     * \brief optional Whether the include is "optional"; i.e. a no-op if the target file
     * does not exist. Represented by #include? in the .xcconfig file grammar.
     */
    bool optional;
    XCConfigInclude(std::string path, bool optional = false)
        : path(std::move(path))
        , optional(optional)
    {}
};

/*!
 * \brief The XCConfigAssignment struct represents a variable assignment
 * in an Xcode configuration settings file.
 */
struct XCConfigAssignment : XCConfigEntry
{
    /*!
     * \brief key Name of the variable that is being assigned.
     */
    std::string key;

    /*!
     * \brief value Value of the variable that is being assigned.
     */
    PBXObjectValue value;

    /*!
     * \brief condition The condition under which the variable assignment will be made.
     * Conditions can be constrained on several keys, such as sdk. For example,
     * \c{VAR[sdk=macosx] = value} will cause \c value to be assigned to \c VAR only when the
     * current SDK is \c macosx.
     */
    std::string condition;

    /*!
     * \brief inherit If the value is a list, whether to insert the \c{$(inherit)} macro at
     * the beginning of the list.
     */
    bool inherit;

    XCConfigAssignment(
        std::string key,
        const PBXObjectValue &value = PBXObjectValue(),
        std::string condition = std::string(),
        bool inherit = false)
        : key(std::move(key))
        , value(value)
        , condition(std::move(condition))
        , inherit(inherit)
    {}
};

class XCConfigPrivate;

/*!
 * \brief The XCConfig class is the data model representing an
 * Xcode configuration settings file (*.xcconfig).
 *
 * The configuration settings can be serialized to a file using \a XCConfigWriter.
 * Each "entry" corresponds to a single line in the file.
 */
class XCConfig
{
public:
    XCConfig();

    XCConfig(const XCConfig &) = delete;
    XCConfig &operator=(const XCConfig &) = delete;

    ~XCConfig();
    std::vector<std::shared_ptr<XCConfigEntry>> entries() const;

    /*!
     * \brief addInclude Adds an #include statement to the configuration settings.
     * \see XCConfigInclude
     */
    void addInclude(const std::string &path, bool optional = false);

    /*!
     * \brief insert Adds a variable assignment to the configuration settings.
     * \see XCConfigAssignment
     */
    void insert(const std::string &key, const PBXObjectValue &value);
    void insert(
        const std::string &key,
        const PBXObjectValue &value,
        const std::string &condition,
        bool inherit = false);

private:
    std::unique_ptr<XCConfigPrivate> d;
};

} // namespace qbs

#endif // XCCONFIG_H
