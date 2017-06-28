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

#ifndef OPENSTEPPROPERTYLIST_H
#define OPENSTEPPROPERTYLIST_H

#include <map>
#include <string>
#include <vector>

class PBXObjectIdentifier;
class PBXObjectValue;
using PBXObjectMap = std::map<PBXObjectIdentifier, PBXObjectValue>;

class OpenStepPropertyList
{
public:
    OpenStepPropertyList() = delete;
    OpenStepPropertyList(const OpenStepPropertyList &) = delete;
    OpenStepPropertyList &operator=(const OpenStepPropertyList &) = delete;

    static const char NewlineToken;
    static const char DictionaryBeginToken;
    static const char DictionarySeparatorToken;
    static const char DictionaryEndToken;
    static const char ArrayBeginToken;
    static const char ArraySeparatorToken;
    static const char ArrayEndToken;
    static const char QuotedStringBeginToken;
    static const char QuotedStringEndToken;
    static const char DataBeginToken;
    static const char DataEndToken;
    static const char IndentationToken;

    static std::string formatString(const std::string &string);

    static std::string toString(const std::map<std::string, PBXObjectValue> &propertyList);
    static std::string toString(const PBXObjectMap &propertyList);
    static std::string toString(const std::vector<PBXObjectValue> &propertyList);

private:
    static std::string toString(
        const std::map<std::string, PBXObjectValue> &propertyList, int indentationLevel);
    static std::string toString(const PBXObjectMap &propertyList, int indentationLevel);
    static std::string toString(
        const std::vector<PBXObjectValue> &propertyList, int indentationLevel);
    static std::string toString(const PBXObjectValue &object, int indentationLevel);
    static std::string toString(const std::vector<char> &object, int indentationLevel);
    static std::string toString(const std::string &object, int indentationLevel);
};

#endif // OPENSTEPPROPERTYLIST_H
