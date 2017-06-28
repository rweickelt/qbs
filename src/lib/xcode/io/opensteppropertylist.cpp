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

#include "opensteppropertylist.h"
#include "../pbx/pbxobject.h"

#include <tools/stringutils.h>

#include <cassert>
#include <iomanip>
#include <sstream>
#include <stack>
#include <stdexcept>

const char OpenStepPropertyList::NewlineToken = '\n';
const char OpenStepPropertyList::DictionaryBeginToken = '{';
const char OpenStepPropertyList::DictionarySeparatorToken = ';';
const char OpenStepPropertyList::DictionaryEndToken = '}';
const char OpenStepPropertyList::ArrayBeginToken = '(';
const char OpenStepPropertyList::ArraySeparatorToken = ',';
const char OpenStepPropertyList::ArrayEndToken = ')';
const char OpenStepPropertyList::QuotedStringBeginToken = '"';
const char OpenStepPropertyList::QuotedStringEndToken = '"';
const char OpenStepPropertyList::DataBeginToken = '<';
const char OpenStepPropertyList::DataEndToken = '>';
const char OpenStepPropertyList::IndentationToken = '\t';

static bool isValidUnquotedStringCharacter(char x)
{
    return std::isalnum(x) || x == '_' || x == '$' || x == '/' || x == ':' || x == '.';
}

std::string OpenStepPropertyList::formatString(const std::string &string)
{
    bool isQuoted = string.empty();
    if (!isQuoted) {
        for (const auto &c : string) {
            if (!isValidUnquotedStringCharacter(c)) {
                isQuoted = true;
                break;
            }
        }
    }

    std::string outString;
    for (const auto &c : string) {
        switch (c) {
        case '\\':
        case '"':
            outString.push_back('\\');
            // fallthrough
        default:
            outString.push_back(c);
            break;
        }
    }

    if (isQuoted)
        outString.insert(outString.begin(), OpenStepPropertyList::QuotedStringBeginToken);
    if (isQuoted)
        outString.push_back(OpenStepPropertyList::QuotedStringEndToken);

    return outString;
}

std::string OpenStepPropertyList::toString(
    const std::map<std::string, PBXObjectValue> &propertyList)
{
    PBXObjectMap newMap;
    for (const auto &it : propertyList)
        newMap.insert({PBXObjectIdentifier{it.first}, it.second});
    return toString(newMap);
}

std::string OpenStepPropertyList::toString(const PBXObjectMap &propertyList)
{
    return toString(propertyList, 0) + NewlineToken;
}

std::string OpenStepPropertyList::toString(
    const std::map<std::string, PBXObjectValue> &propertyList, int indentationLevel)
{
    PBXObjectMap newMap;
    for (const auto &it : propertyList)
        newMap.insert({PBXObjectIdentifier{it.first}, it.second});
    return toString(newMap, indentationLevel);
}

std::string OpenStepPropertyList::toString(const PBXObjectMap &propertyList, int indentationLevel)
{
    std::string string(std::max(0, indentationLevel), IndentationToken);
    string.push_back(DictionaryBeginToken);

    static const PBXObjectIdentifier isa{"isa"};

    const bool isFlat = propertyList.find(isa) != propertyList.cend()
                        && (propertyList.at(isa).get<std::string>() == "PBXBuildFile"
                            || propertyList.at(isa).get<std::string>() == "PBXFileReference");
    if (!isFlat)
        string.push_back(NewlineToken);

    std::stack<std::string> isas;
    auto writeMapEntry = [&](const PBXObjectIdentifier &vkey, const PBXObjectValue &object) {
        if (!vkey.isa().empty()) {
            if (!isas.empty() && vkey.isa() != isas.top()) {
                string.append("/* End " + isas.top() + " section */\n");
                isas.pop();
            }

            if (isas.empty()) {
                isas.push(vkey.isa());
                string.append("\n/* Begin " + vkey.isa() + " section */\n");
            }
        }

        string.append(
            std::string(std::max(0, !isFlat ? (indentationLevel + 1) : 0), IndentationToken));
        string.append(toString(PBXObjectValue(vkey), -1));
        string.append(" = ");

        if (object.type() == PBXObjectValue::Dictionary || object.type() == PBXObjectValue::Array
            || object.type() == PBXObjectValue::Data)
            string.append(
                qbs::Internal::trimmed(toString(object, !isFlat ? (indentationLevel + 1) : 0)));
        else
            string.append(toString(object, 0));

        string.push_back(DictionarySeparatorToken);
        string.push_back(!isFlat ? NewlineToken : ' ');
    };

    // The isa property is always written first
    const auto isaIt = propertyList.find(isa);
    if (isaIt != propertyList.cend())
        writeMapEntry(isaIt->first, isaIt->second);

    for (const auto &it : propertyList) {
        if (it.first != isa)
            writeMapEntry(it.first, it.second);
    }

    if (!isas.empty()) {
        string.append("/* End " + isas.top() + " section */\n");
        isas.pop();
    }

    if (!isFlat)
        string.append(std::string(std::max(0, indentationLevel), IndentationToken));

    string.push_back(DictionaryEndToken);
    return string;
}

std::string OpenStepPropertyList::toString(const std::vector<PBXObjectValue> &propertyList)
{
    return toString(propertyList, 0) + NewlineToken;
}

std::string OpenStepPropertyList::toString(
    const std::vector<PBXObjectValue> &propertyList, int indentationLevel)
{
    std::string string(std::max(0, indentationLevel), IndentationToken);
    string.push_back(ArrayBeginToken);
    string.push_back(NewlineToken);

    for (const auto &object : propertyList) {
        string.append(toString(object, indentationLevel + 1));
        string.push_back(ArraySeparatorToken);
        string.push_back(NewlineToken);
    }

    string.append(std::string(std::max(0, indentationLevel), IndentationToken) + ArrayEndToken);
    return string;
}

std::string OpenStepPropertyList::toString(const PBXObjectValue &object, int indentationLevel)
{
    switch (object.type()) {
    case PBXObjectValue::Identifier: {
        auto objid = object.get<PBXObjectIdentifier>();
        auto s = toString(objid.identifier(), indentationLevel);
        if (!objid.comment().empty()) {
            s.append(" /* ");
            const auto comment = objid.comment();
            assert(comment.find("*/") == std::string::npos);
            s.append(comment);
            s.append(" */");
        }
        return s;
    }
    case PBXObjectValue::Data:
        return toString(object.get<PBXObjectData>(), indentationLevel);
    case PBXObjectValue::Array:
        return toString(object.get<PBXObjectArray>(), indentationLevel);
    case PBXObjectValue::Dictionary:
        return toString(object.get<PBXObjectMap>(), indentationLevel);
    case PBXObjectValue::String:
        return toString(object.get<std::string>(), indentationLevel);
    default:
        throw std::invalid_argument("Invalid PBXObjectType: " + std::to_string(object.type()));
    }
}

static std::string toHex(const std::vector<char> &vec)
{
    std::stringstream ss;
    ss << std::hex << std::setfill('0');
    for (const auto &c : vec)
        ss << std::setw(2) << c;
    return ss.str();
}

std::string OpenStepPropertyList::toString(const std::vector<char> &object, int indentationLevel)
{
    std::string string(std::max(0, indentationLevel), IndentationToken);
    string += DataBeginToken + toHex(object) + DataEndToken;
    return string;
}

std::string OpenStepPropertyList::toString(const std::string &object, int indentationLevel)
{
    std::string string(std::max(0, indentationLevel), IndentationToken);
    string += formatString(object);
    return string;
}
