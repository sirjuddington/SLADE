
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    ParseIssue.cpp
// Description: Simple struct+class to handle logging of parsing issues, with
//              line/column info from a Tokenizer
//
// This program is free software; you can redistribute it and/or modify it
// under the terms of the GNU General Public License as published by the Free
// Software Foundation; either version 2 of the License, or (at your option)
// any later version.
//
// This program is distributed in the hope that it will be useful, but WITHOUT
// ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or
// FITNESS FOR A PARTICULAR PURPOSE. See the GNU General Public License for
// more details.
//
// You should have received a copy of the GNU General Public License along with
// this program; if not, write to the Free Software Foundation, Inc.,
// 51 Franklin Street, Fifth Floor, Boston, MA  02110 - 1301, USA.
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
//
// Includes
//
// -----------------------------------------------------------------------------
#include "Main.h"
#include "ParseIssue.h"

using namespace slade;


// -----------------------------------------------------------------------------
//
// ParseIssue Struct Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// ParseIssue struct constructor, with line/column info from [tokenizer] and
// optional [token] (if not provided, the current token is used)
// -----------------------------------------------------------------------------
ParseIssue::ParseIssue(Type type, string_view message, const Tokenizer& tokenizer, optional<Tokenizer::Token> token) :
	type{ type },
	source{ tokenizer.source() },
	line_no{ token ? token->line_no : tokenizer.current().line_no },
	column_no{ token ? tokenizer.posOnLine(token->pos_start) : tokenizer.posOnLine(tokenizer.current().pos_start) },
	message{ message }
{
}

// -----------------------------------------------------------------------------
// Returns the issue as a formatted string:
// [source:]line:column - message
// -----------------------------------------------------------------------------
string ParseIssue::asString(bool include_type) const
{
	string str;

	if (include_type)
	{
		str += type == Type::Info ? "[INFO]   " : type == Type::Warning ? "[WARNING]" : "[ERROR]  ";
		str += " ";
	}

	if (!source.empty())
	{
		str += source;
		str += ":";
	}

	str += std::to_string(line_no);
	str += ":";
	str += std::to_string(column_no);
	str += " - ";
	str += message;

	return str;
}


// -----------------------------------------------------------------------------
//
// ParseIssueLog Class Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// Logs a new issue of [type] with [message] and optional [token] for
// line/column info
// -----------------------------------------------------------------------------
void ParseIssueLog::logIssue(ParseIssue::Type type, string_view message, optional<Tokenizer::Token> token)
{
	if (tokenizer_)
		issues_.emplace_back(type, message, *tokenizer_, token);
}

// -----------------------------------------------------------------------------
// Writes all issues to the log
// -----------------------------------------------------------------------------
void ParseIssueLog::writeToLog() const
{
	for (const auto& issue : issues_)
	{
		switch (issue.type)
		{
		case ParseIssue::Type::Info:    log::info(issue.asString(false)); break;
		case ParseIssue::Type::Warning: log::warning(issue.asString(false)); break;
		case ParseIssue::Type::Error:   log::error(issue.asString(false)); break;
		default:                        log::info(issue.asString(false)); break;
		}
	}
}
