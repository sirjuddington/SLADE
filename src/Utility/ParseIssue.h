#pragma once

#include "Tokenizer.h"

namespace slade
{
struct ParseIssue
{
	enum class Type
	{
		Info,    // Informational message
		Warning, // Warning - something is wrong but not fatal
		Error    // Error - fatal issue, parsing cannot continue
	};

	ParseIssue(Type type, string_view message, unsigned line_no, unsigned column_no, string_view source = {}) :
		type{ type },
		source{ source },
		line_no{ line_no },
		column_no{ column_no },
		message{ message }
	{
	}
	ParseIssue(Type type, string_view message, const Tokenizer& tokenizer, optional<Tokenizer::Token> token);

	Type     type;
	string   source;
	unsigned line_no;
	unsigned column_no;
	string   message;

	string asString(bool include_type = true) const;
};

class ParseIssueLog
{
public:
	ParseIssueLog(const Tokenizer* tokenizer = nullptr) : tokenizer_{ tokenizer } {}

	void open(const Tokenizer* tokenizer) { tokenizer_ = tokenizer; }
	void close() { tokenizer_ = nullptr; }

	const vector<ParseIssue>& issues() const { return issues_; }

	void logIssue(ParseIssue::Type type, string_view message, optional<Tokenizer::Token> token = {});
	void info(string_view message, optional<Tokenizer::Token> token = {})
	{
		logIssue(ParseIssue::Type::Info, message, token);
	}
	void warn(string_view message, optional<Tokenizer::Token> token = {})
	{
		logIssue(ParseIssue::Type::Warning, message, token);
	}
	void error(string_view message, optional<Tokenizer::Token> token = {})
	{
		logIssue(ParseIssue::Type::Error, message, token);
	}

	void writeToLog() const;

private:
	vector<ParseIssue> issues_;
	const Tokenizer*   tokenizer_ = nullptr;
};
} // namespace slade
