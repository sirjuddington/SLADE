
// -----------------------------------------------------------------------------
// SLADE - It's a Doom Editor
// Copyright(C) 2008 - 2026 Simon Judd
//
// Email:       sirjuddington@gmail.com
// Web:         http://slade.mancubus.net
// Filename:    StringUtils.cpp
// Description: Various string utility functions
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
#include "StringUtils.h"
#include "App.h"
#include "Archive/Archive.h"
#include "Archive/ArchiveEntry.h"
#include "Archive/ArchiveManager.h"
#include "Tokenizer.h"
#include <charconv>

using namespace slade;


// -----------------------------------------------------------------------------
//
// Variables
//
// -----------------------------------------------------------------------------
namespace slade::wxStringUtils
{
wxRegEx re_int1{ wxS("^[+-]?[0-9]+[0-9]*$"), wxRE_DEFAULT | wxRE_NOSUB };
wxRegEx re_int2{ wxS("^0[0-9]+$"), wxRE_DEFAULT | wxRE_NOSUB };
wxRegEx re_int3{ wxS("^0x[0-9A-Fa-f]+$"), wxRE_DEFAULT | wxRE_NOSUB };
wxRegEx re_float{ wxS("^[-+]?[0-9]*.?[0-9]+([eE][-+]?[0-9]+)?$"), wxRE_DEFAULT | wxRE_NOSUB };
} // namespace slade::wxStringUtils


// -----------------------------------------------------------------------------
//
// strutil Namespace Functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// Returns true if [str] is a valid integer. If [allow_hex] is true, can also
// be a valid hex string
// -----------------------------------------------------------------------------
bool strutil::isInteger(const string& str, bool allow_hex)
{
	if (str.empty())
		return false;

	// If hex is allowed, check for starting 0x
	if (allow_hex)
	{
		if (str.size() >= 3 && str[0] == '0' && (str[1] == 'x' || str[1] == 'X'))
		{
			// Check all remaining characters are valid hex digits
			for (size_t i = 2; i < str.size(); ++i)
			{
				if (const auto c = static_cast<unsigned char>(str[i]);
					!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')))
					return false;
			}
			return true;
		}
	}

	// Check for optional leading + or -...
	size_t i = 0;
	if (str[0] == '+' || str[0] == '-')
	{
		if (str.size() == 1)
			return false;
		i = 1;
	}

	// ...then one or more digits
	if (i >= str.size())
		return false;
	for (; i < str.size(); ++i)
		if (!isdigit(static_cast<unsigned char>(str[i])))
			return false;

	return true;
}

// -----------------------------------------------------------------------------
// Returns true if [str] is a valid hex string
// -----------------------------------------------------------------------------
bool strutil::isHex(const string& str)
{
	if (str.size() < 3)
		return false;

	// Check for starting 0x
	if (str[0] != '0' || !(str[1] == 'x' || str[1] == 'X'))
		return false;

	// Check all remaining characters are valid hex digits
	for (size_t i = 2; i < str.size(); ++i)
		if (const auto c = static_cast<unsigned char>(str[i]);
			!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')))
			return false;

	return true;
}

// -----------------------------------------------------------------------------
// Returns true if [str] is a valid floating-point number
// -----------------------------------------------------------------------------
bool strutil::isFloat(const string& str)
{
	if (str.empty())
		return false;

	// Check for optional leading + or -
	size_t pos = 0;
	if (str[pos] == '+' || str[pos] == '-')
	{
		++pos;
		if (pos >= str.size())
			return false;
	}

	// At least one digit before '.'
	size_t digits_before = 0;
	while (pos < str.size() && isdigit(static_cast<unsigned char>(str[pos])))
	{
		++pos;
		++digits_before;
	}
	if (digits_before == 0)
		return false;

	// Must have a decimal point
	if (pos >= str.size() || str[pos] != '.')
		return false;
	++pos; // Skip '.'

	// Zero or more digits after decimal
	while (pos < str.size() && isdigit(static_cast<unsigned char>(str[pos])))
		++pos;

	// Optional exponent
	if (pos < str.size() && (str[pos] == 'e' || str[pos] == 'E'))
	{
		++pos;
		if (pos < str.size() && (str[pos] == '+' || str[pos] == '-'))
			++pos;

		// Must have at least one digit in exponent
		size_t exp_digits = 0;
		while (pos < str.size() && isdigit(static_cast<unsigned char>(str[pos])))
		{
			++pos;
			++exp_digits;
		}
		if (exp_digits == 0)
			return false;
	}

	// Invalid if we haven't reached the end of the string
	return pos == str.size();
}

// -----------------------------------------------------------------------------
// Returns true if [left] and [right] are equal, ignoring case
// -----------------------------------------------------------------------------
bool strutil::equalCI(string_view left, string_view right)
{
	const auto sz = left.size();
	if (right.size() != sz)
		return false;

	for (auto a = 0u; a < sz; ++a)
		if (std::tolower(static_cast<unsigned char>(left[a])) != std::tolower(static_cast<unsigned char>(right[a])))
			return false;

	return true;
}

// -----------------------------------------------------------------------------
// Returns true if [str] begins with [check]
// -----------------------------------------------------------------------------
bool strutil::startsWith(string_view str, string_view check)
{
	return check.size() <= str.size() && str.starts_with(check);
}
bool strutil::startsWith(string_view str, char check)
{
	return !str.empty() && str[0] == check;
}

// -----------------------------------------------------------------------------
// Returns true if [str] begins with [check], ignoring case
// -----------------------------------------------------------------------------
bool strutil::startsWithCI(string_view str, string_view check)
{
	const auto c_size = check.size();
	if (c_size > str.size())
		return false;

	for (unsigned c = 0; c < c_size; ++c)
		if (std::tolower(static_cast<unsigned char>(str[c])) != std::tolower(static_cast<unsigned char>(check[c])))
			return false;

	return true;
}
bool strutil::startsWithCI(string_view str, char check)
{
	return !str.empty()
		   && std::tolower(static_cast<unsigned char>(str[0])) == std::tolower(static_cast<unsigned char>(check));
}

// -----------------------------------------------------------------------------
// Returns true if [str] ends with [check]
// -----------------------------------------------------------------------------
bool strutil::endsWith(string_view str, string_view check)
{
	return check.size() <= str.size() && str.ends_with(check);
}
bool strutil::endsWith(string_view str, char check)
{
	return !str.empty() && str.back() == check;
}

// -----------------------------------------------------------------------------
// Returns true if [str] ends with [check], ignoring case
// -----------------------------------------------------------------------------
bool strutil::endsWithCI(string_view str, string_view check)
{
	const auto c_size = check.size();
	if (c_size > str.size())
		return false;

	const auto s_size = str.size();
	for (unsigned c = 0; c < c_size; ++c)
		if (std::tolower(static_cast<unsigned char>(str[s_size - c_size + c]))
			!= std::tolower(static_cast<unsigned char>(check[c])))
			return false;

	return true;
}
bool strutil::endsWithCI(string_view str, char check)
{
	return !str.empty()
		   && std::tolower(static_cast<unsigned char>(str.back())) == std::tolower(static_cast<unsigned char>(check));
}

// -----------------------------------------------------------------------------
// Returns true if [str] contains [check]
// -----------------------------------------------------------------------------
bool strutil::contains(string_view str, char check)
{
	return str.find(check) != string::npos;
}
bool strutil::contains(string_view str, string_view check)
{
	return str.find(check) != string::npos;
}

// -----------------------------------------------------------------------------
// Returns true if [str] contains [check], ignoring case
// -----------------------------------------------------------------------------
bool strutil::containsCI(string_view str, char check)
{
	const auto lc = std::tolower(static_cast<unsigned char>(check));
	for (auto c : str)
		if (std::tolower(static_cast<unsigned char>(c)) == lc)
			return true;

	return false;
}
bool strutil::containsCI(string_view str, string_view check)
{
	if (str.size() < check.size())
		return false;

	// TODO: Could be improved to avoid copying strings - it's currently unused so not a priority
	return lower(str).find(lower(check)) != string::npos;
}

// -----------------------------------------------------------------------------
// Returns true if [str] matches [match], which can contain wildcards (* and ?)
// -----------------------------------------------------------------------------
bool strutil::matches(string_view str, string_view match)
{
	// Empty [match] only matches empty [str]
	if (match.empty())
		return str.empty();

	unsigned m_pos = 0;
	unsigned m_start;
	unsigned t_pos = 0;
	unsigned i;
	bool     wildcard;

	while (true)
	{
		wildcard = false;

		if (m_pos == match.size())
			return t_pos == str.size();

		if (match[m_pos] == '*')
		{
			wildcard = true;
			while (match[m_pos] == '*')
			{
				++m_pos;
				if (m_pos == match.size())
					return true; // [match] ends with *, rest of [str] doesn't matter
			}
		}

		// Get part of [match] to check
		m_start = m_pos;
		while (m_pos < match.size() && match[m_pos] != '*')
			++m_pos;

		// Find above part of [match] in [str], beginning at t_pos
		i = 0;
		while (i < m_pos - m_start)
		{
			if (t_pos == str.size())
				return false; // Not found, no match

			if (match[m_start + i] == '?' || str[t_pos] == match[m_start + i])
				++i;
			else if (wildcard)
				i = 0;
			else
				return false;

			++t_pos;
		}
	}
}

// -----------------------------------------------------------------------------
// Returns true if [str] matches [match], which can contain wildcards (* and ?),
// ignoring case
// -----------------------------------------------------------------------------
bool strutil::matchesCI(string_view str, string_view match)
{
	// Empty [match] only matches empty [str]
	if (match.empty())
		return str.empty();

	unsigned m_pos = 0;
	unsigned m_start;
	unsigned t_pos = 0;
	unsigned i;
	bool     wildcard;

	while (true)
	{
		wildcard = false;

		if (m_pos == match.size())
			return t_pos == str.size();

		if (match[m_pos] == '*')
		{
			wildcard = true;
			while (match[m_pos] == '*')
			{
				++m_pos;
				if (m_pos == match.size())
					return true; // [match] ends with *, rest of [str] doesn't matter
			}
		}

		// Get part of [match] to check
		m_start = m_pos;
		while (m_pos < match.size() && match[m_pos] != '*')
			++m_pos;

		// Find above part of [match] in [str], beginning at t_pos
		i = 0;
		while (i < m_pos - m_start)
		{
			if (t_pos == str.size())
				return false; // Not found, no match

			if (match[m_start + i] == '?'
				|| std::tolower(static_cast<unsigned char>(str[t_pos]))
					   == std::tolower(static_cast<unsigned char>(match[m_start + i])))
				++i;
			else if (wildcard)
				i = 0;
			else
				return false;

			++t_pos;
		}
	}
}

// -----------------------------------------------------------------------------
// StringUtils::escapedString
//
// Returns a copy of [str] with escaped double quotes and backslashes.
// If [swap_backslash] is true, instead of escaping it will swap backslashes to
// forward slashes
// -----------------------------------------------------------------------------
string strutil::escapedString(string_view str, bool swap_backslash, bool escape_backslash)
{
	auto escaped = string{ str };

	if (escape_backslash)
		replaceIP(escaped, SLASH_BACK, swap_backslash ? SLASH_FORWARD : ESCAPED_SLASH_BACK);

	replaceIP(escaped, QUOTE_DOUBLE, ESCAPED_QUOTE_DOUBLE);

	return escaped;
}

// -----------------------------------------------------------------------------
// Replaces all occurrences of [from] with [to] in [str]
// -----------------------------------------------------------------------------
string& strutil::replaceIP(string& str, string_view from, string_view to)
{
	if (from.empty())
		return str;

	size_t start_pos = 0;
	while ((start_pos = str.find(from.data(), start_pos, from.size())) != string::npos)
	{
		str.replace(start_pos, from.size(), to.data(), to.size());
		start_pos += to.size();
	}
	return str;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] with all occurrences of [from] changed to [to]
// -----------------------------------------------------------------------------
string strutil::replace(string_view str, string_view from, string_view to)
{
	auto s = string{ str };
	replaceIP(s, from, to);
	return s;
}

// -----------------------------------------------------------------------------
// Replaces the first occurrence of [from] with [to] in [str]
// -----------------------------------------------------------------------------
string& strutil::replaceFirstIP(string& str, string_view from, string_view to)
{
	if (from.empty())
		return str;

	const auto pos = str.find(from.data(), 0, from.size());
	if (pos != string::npos)
		str.replace(pos, from.size(), to.data(), to.size());
	return str;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] with the first occurrence of [from] changed to [to]
// -----------------------------------------------------------------------------
string strutil::replaceFirst(string_view str, string_view from, string_view to)
{
	auto s = string{ str };
	replaceFirstIP(s, from, to);
	return s;
}

// -----------------------------------------------------------------------------
// Converts all characters in [str] to lowercase
// -----------------------------------------------------------------------------
string& strutil::lowerIP(string& str)
{
	std::ranges::transform(str, str.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return str;
}

// -----------------------------------------------------------------------------
// Converts all characters in [str] to uppercase
// -----------------------------------------------------------------------------
string& strutil::upperIP(string& str)
{
	std::ranges::transform(str, str.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
	return str;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] with all characters converted to lowercase
// -----------------------------------------------------------------------------
string strutil::lower(string_view str)
{
	auto s = string{ str };
	std::ranges::transform(s, s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	return s;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] with all characters converted to uppercase
// -----------------------------------------------------------------------------
string strutil::upper(string_view str)
{
	auto s = string{ str };
	std::ranges::transform(s, s.begin(), [](unsigned char c) { return static_cast<char>(std::toupper(c)); });
	return s;
}

// -----------------------------------------------------------------------------
// Trims whitespace from the left of [str]
// -----------------------------------------------------------------------------
string& strutil::ltrimIP(string& str)
{
	const auto p = str.find_first_not_of(WHITESPACE_CHARACTERS);
	if (p == string::npos)
	{
		str.clear();
		return str;
	}
	str.erase(0, p);
	return str;
}

// -----------------------------------------------------------------------------
// Trims whitespace from the right of [str]
// -----------------------------------------------------------------------------
string& strutil::rtrimIP(string& str)
{
	const auto p = str.find_last_not_of(WHITESPACE_CHARACTERS);
	if (p == string::npos)
	{
		str.clear();
		return str;
	}
	str.erase(p + 1);
	return str;
}

// -----------------------------------------------------------------------------
// Trims whitespace from both ends of [str]
// -----------------------------------------------------------------------------
string& strutil::trimIP(string& str)
{
	const auto l = str.find_first_not_of(WHITESPACE_CHARACTERS);
	if (l == string::npos)
	{
		str.clear();
		return str;
	}
	str.erase(0, l); // left
	const auto r = str.find_last_not_of(WHITESPACE_CHARACTERS);
	if (r != string::npos)
		str.erase(r + 1); // right
	return str;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] with whitespace trimmed from the left
// -----------------------------------------------------------------------------
string strutil::ltrim(string_view str)
{
	const auto p = str.find_first_not_of(WHITESPACE_CHARACTERS);
	if (p == string_view::npos)
		return {};
	auto s = string{ str };
	s.erase(0, p);
	return s;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] with whitespace trimmed from the right
// -----------------------------------------------------------------------------
string strutil::rtrim(string_view str)
{
	const auto p = str.find_last_not_of(WHITESPACE_CHARACTERS);
	if (p == string_view::npos)
		return {};
	auto s = string{ str };
	s.erase(p + 1);
	return s;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] with whitespace trimmed from both ends
// -----------------------------------------------------------------------------
string strutil::trim(string_view str)
{
	const auto l = str.find_first_not_of(WHITESPACE_CHARACTERS);
	if (l == string_view::npos)
		return {};
	auto s = string{ str };
	s.erase(0, l); // left
	const auto r = s.find_last_not_of(WHITESPACE_CHARACTERS);
	if (r != string::npos)
		s.erase(r + 1); // right
	return s;
}

// -----------------------------------------------------------------------------
// Returns a string_view of [str] with whitespace trimmed from the left
// -----------------------------------------------------------------------------
string_view strutil::ltrimV(string_view str)
{
	const auto p = str.find_first_not_of(WHITESPACE_CHARACTERS);
	return p == string_view::npos ? string_view{} : str.substr(p);
}

// -----------------------------------------------------------------------------
// Returns a string_view of [str] with whitespace trimmed from the right
// -----------------------------------------------------------------------------
string_view strutil::rtrimV(string_view str)
{
	const auto p = str.find_last_not_of(WHITESPACE_CHARACTERS);
	return p == string_view::npos ? string_view{} : str.substr(0, p + 1);
}

// -----------------------------------------------------------------------------
// Returns a string_view of [str] with whitespace trimmed from both ends
// -----------------------------------------------------------------------------
string_view strutil::trimV(string_view str)
{
	const auto l = str.find_first_not_of(WHITESPACE_CHARACTERS);
	if (l == string_view::npos)
		return string_view{};
	str          = str.substr(l); // left
	const auto r = str.find_last_not_of(WHITESPACE_CHARACTERS);
	return r == string_view::npos ? string_view{} : str.substr(0, r + 1); // right
}

// -----------------------------------------------------------------------------
// Capitalizes the first character of [str] and lowercases the rest
// -----------------------------------------------------------------------------
string& strutil::capitalizeIP(string& str)
{
	if (str.empty())
		return str;

	std::ranges::transform(str, str.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	str[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(str[0])));

	return str;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] with the first character capitalized and the rest
// lowercased
// -----------------------------------------------------------------------------
string strutil::capitalize(string_view str)
{
	if (str.empty())
		return {};

	auto s = string{ str };
	std::ranges::transform(s, s.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
	s[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(s[0])));
	return s;
}

// -----------------------------------------------------------------------------
// Converts a wildcard string to a regex string
// -----------------------------------------------------------------------------
string strutil::wildcardToRegex(string_view str)
{
	// Process [str] to be a valid regex string
	// (replace ? with . and add . before any *)
	auto regex = string{ str };
	regex.reserve(regex.size() * 2);
	for (unsigned c = 0; c < regex.size(); ++c)
	{
		if (regex[c] == '?')
			regex[c] = '.';
		else if (regex[c] == '*')
		{
			regex.insert(regex.begin() + c, '.');
			++c;
		}
	}

	return regex;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] with [prefix] prepended
// -----------------------------------------------------------------------------
string strutil::prepend(string_view str, string_view prefix)
{
	string s{ str.data(), str.size() };
	s.insert(s.begin(), prefix.begin(), prefix.end());
	return s;
}

// -----------------------------------------------------------------------------
// Prepends [prefix] to [str] in-place
// -----------------------------------------------------------------------------
string& strutil::prependIP(string& str, string_view prefix)
{
	str.insert(str.begin(), prefix.begin(), prefix.end());
	return str;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] surrounded by [with]
// (includes brackets as a special case eg. "str" with "(" becomes "(str)")
// -----------------------------------------------------------------------------
string strutil::surround(string_view str, string_view with)
{
	if (with.empty())
		return string{ str };

	// Handle some special cases
	if (with.size() < 2)
	{
		switch (with[0])
		{
		case '(': return fmt::format("({})", str);
		case '[': return fmt::format("[{}]", str);
		case '{': return fmt::format("{{{}}}", str);
		case '<': return fmt::format("<{}>", str);
		default:  break;
		}
	}

	return fmt::format("{0}{1}{0}", with, str);
}

// -----------------------------------------------------------------------------
// Returns a copy of the first [n] characters of [str]
// -----------------------------------------------------------------------------
string strutil::left(string_view str, unsigned n)
{
	return string{ str.substr(0, n) };
}

// -----------------------------------------------------------------------------
// Returns a string_view of the first [n] characters of [str]
// -----------------------------------------------------------------------------
string_view strutil::leftV(string_view str, unsigned n)
{
	return str.substr(0, n);
}

// -----------------------------------------------------------------------------
// Returns a copy of the last [n] characters of [str]
// -----------------------------------------------------------------------------
string strutil::right(string_view str, unsigned n)
{
	if (str.size() <= n)
		return string{ str };

	return string{ str.substr(str.size() - n, n) };
}

// -----------------------------------------------------------------------------
// Returns a string_view of the last [n] characters of [str]
// -----------------------------------------------------------------------------
string_view strutil::rightV(string_view str, unsigned n)
{
	if (str.size() <= n)
		return str;

	return str.substr(str.size() - n, n);
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] after the last occurrence of [chr]
// -----------------------------------------------------------------------------
string strutil::afterLast(string_view str, char chr)
{
	for (int i = static_cast<int>(str.size()) - 1; i >= 0; --i)
		if (str[i] == chr)
			return string{ str.substr(i + 1) };

	return string{ str };
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] after the last occurrence of [token]
// -----------------------------------------------------------------------------
string strutil::afterLast(string_view str, string_view token)
{
	auto pos = str.rfind(token);
	if (pos == string::npos)
		return string{ str };
	return string{ str.substr(pos + token.size()) };
}

// -----------------------------------------------------------------------------
// Returns a string_view of [str] after the last occurrence of [chr]
// -----------------------------------------------------------------------------
string_view strutil::afterLastV(string_view str, char chr)
{
	for (int i = static_cast<int>(str.size()) - 1; i >= 0; --i)
		if (str[i] == chr)
			return str.substr(i + 1);

	return str;
}

// -----------------------------------------------------------------------------
// Returns a string_view of [str] after the last occurrence of [token]
// -----------------------------------------------------------------------------
string_view strutil::afterLastV(string_view str, string_view token)
{
	auto pos = str.rfind(token);
	if (pos == string::npos)
		return str;
	return str.substr(pos + token.size());
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] after the first occurrence of [chr]
// -----------------------------------------------------------------------------
string strutil::afterFirst(string_view str, char chr)
{
	for (unsigned i = 0; i < str.size(); ++i)
		if (str[i] == chr)
			return string{ str.substr(i + 1) };

	return string{ str };
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] after the first occurrence of [token]
// -----------------------------------------------------------------------------
string strutil::afterFirst(string_view str, string_view token)
{
	auto pos = str.find(token);
	if (pos == string::npos)
		return string{ str };
	return string{ str.substr(pos + token.size()) };
}

// -----------------------------------------------------------------------------
// Returns a string_view of [str] after the first occurrence of [chr]
// -----------------------------------------------------------------------------
string_view strutil::afterFirstV(string_view str, char chr)
{
	for (unsigned i = 0; i < str.size(); ++i)
		if (str[i] == chr)
			return str.substr(i + 1);

	return str;
}

// -----------------------------------------------------------------------------
// Returns a string_view of [str] after the first occurrence of [token]
// -----------------------------------------------------------------------------
string_view strutil::afterFirstV(string_view str, string_view token)
{
	auto pos = str.find(token);
	if (pos == string::npos)
		return str;
	return str.substr(pos + token.size());
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] before the last occurrence of [chr]
// -----------------------------------------------------------------------------
string strutil::beforeLast(string_view str, char chr)
{
	for (int i = static_cast<int>(str.size()) - 1; i >= 0; --i)
		if (str[i] == chr)
			return string{ str.substr(0, i) };

	return string{ str };
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] before the last occurrence of [token]
// -----------------------------------------------------------------------------
string strutil::beforeLast(string_view str, string_view token)
{
	auto pos = str.rfind(token);
	if (pos == string::npos)
		return string{ str };
	return string{ str.substr(0, pos) };
}

// -----------------------------------------------------------------------------
// Returns a string_view of [str] before the last occurrence of [chr]
// -----------------------------------------------------------------------------
string_view strutil::beforeLastV(string_view str, char chr)
{
	for (int i = static_cast<int>(str.size()) - 1; i >= 0; --i)
		if (str[i] == chr)
			return str.substr(0, i);

	return str;
}

// -----------------------------------------------------------------------------
// Returns a string_view of [str] before the last occurrence of [token]
// -----------------------------------------------------------------------------
string_view strutil::beforeLastV(string_view str, string_view token)
{
	auto pos = str.rfind(token);
	if (pos == string::npos)
		return str;
	return str.substr(0, pos);
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] before the first occurrence of [chr]
// -----------------------------------------------------------------------------
string strutil::beforeFirst(string_view str, char chr)
{
	for (unsigned i = 0; i < str.size(); i++)
		if (str[i] == chr)
			return string{ str.substr(0, i) };

	return string{ str };
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] before the first occurrence of [token]
// -----------------------------------------------------------------------------
string strutil::beforeFirst(string_view str, string_view token)
{
	auto pos = str.find(token);
	if (pos == string::npos)
		return string{ str };
	return string{ str.substr(0, pos) };
}

// -----------------------------------------------------------------------------
// Returns a string_view of [str] before the first occurrence of [chr]
// -----------------------------------------------------------------------------
string_view strutil::beforeFirstV(string_view str, char chr)
{
	for (unsigned i = 0; i < str.size(); i++)
		if (str[i] == chr)
			return str.substr(0, i);

	return str;
}

// -----------------------------------------------------------------------------
// Returns a string_view of [str] before the first occurrence of [token]
// -----------------------------------------------------------------------------
string_view strutil::beforeFirstV(string_view str, string_view token)
{
	auto pos = str.find(token);
	if (pos == string::npos)
		return str;
	return str.substr(0, pos);
}

// -----------------------------------------------------------------------------
// Splits [str] into a vector of strings using [separator] as the delimiter
// If [skip_duplicates] is true, consecutive separators are treated as one
// -----------------------------------------------------------------------------
vector<string> strutil::split(string_view str, char separator, bool skip_duplicates)
{
	unsigned       start = 0;
	const auto     size  = str.size();
	vector<string> split;
	for (unsigned c = 0; c < size; ++c)
	{
		if (str[c] == separator)
		{
			if (!skip_duplicates || c > start)
				split.emplace_back(str.substr(start, c - start));
			start = c + 1;
		}
	}

	split.emplace_back(str.substr(start, size - start));

	return split;
}

// -----------------------------------------------------------------------------
// Splits [str] into a vector of string_view using [separator] as the delimiter.
// If [skip_duplicates] is true, consecutive separators are treated as one
// -----------------------------------------------------------------------------
vector<string_view> strutil::splitV(string_view str, char separator, bool skip_duplicates)
{
	unsigned            start = 0;
	const auto          size  = str.size();
	vector<string_view> split;
	for (unsigned c = 0; c < size; ++c)
	{
		if (str[c] == separator)
		{
			if (!skip_duplicates || c > start)
				split.push_back(str.substr(start, c - start));
			start = c + 1;
		}
	}

	split.push_back(str.substr(start, size - start));

	return split;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] truncated to [length] characters
// -----------------------------------------------------------------------------
string strutil::truncate(string_view str, unsigned length)
{
	if (str.size() > length)
		return { str.data(), length };
	else
		return { str.data(), str.size() };
}

// -----------------------------------------------------------------------------
// Truncates [str] in-place to [length] characters
// -----------------------------------------------------------------------------
string& strutil::truncateIP(string& str, unsigned length)
{
	if (str.size() > length)
		str.resize(length);
	return str;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] with the last [n] characters removed
// -----------------------------------------------------------------------------
string strutil::removeLast(string_view str, unsigned n)
{
	if (str.size() <= n)
		return {};

	return { str.data(), str.size() - n };
}

// -----------------------------------------------------------------------------
// Removes the last [n] characters from [str] in-place
// -----------------------------------------------------------------------------
string& strutil::removeLastIP(string& str, unsigned n)
{
	if (str.size() <= n)
		str.clear();
	else
		str.resize(str.size() - n);

	return str;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] with the first character removed if it matches
// [prefix]
// -----------------------------------------------------------------------------
string strutil::removePrefix(string_view str, char prefix)
{
	if (!str.empty() && str[0] == prefix)
		str.remove_prefix(1);
	return { str.data(), str.size() };
}

// -----------------------------------------------------------------------------
// Removes the first character from [str] in-place if it matches [prefix]
// -----------------------------------------------------------------------------
string& strutil::removePrefixIP(string& str, char prefix)
{
	if (!str.empty() && str[0] == prefix)
		str.erase(0, 1);
	return str;
}

// -----------------------------------------------------------------------------
// Returns a copy of [str] with the last character removed if it matches
// [suffix]
// -----------------------------------------------------------------------------
string strutil::removeSuffix(string_view str, char suffix)
{
	if (!str.empty() && str.back() == suffix)
		str.remove_suffix(1);
	return { str.data(), str.size() };
}

// -----------------------------------------------------------------------------
// Removes the last character from [str] in-place if it matches [suffix]
// -----------------------------------------------------------------------------
string& strutil::removeSuffixIP(string& str, char suffix)
{
	if (!str.empty() && str.back() == suffix)
		str.pop_back();
	return str;
}


// -----------------------------------------------------------------------------
//
// Path class functions
//
// -----------------------------------------------------------------------------


// -----------------------------------------------------------------------------
// Path Constructor
// -----------------------------------------------------------------------------
strutil::Path::Path(string_view full_path) : full_path_{ full_path.data(), full_path.size() }
{
	// Enforce / as separators
	std::ranges::replace(full_path_, '\\', '/');

	const auto last_sep_pos = full_path_.find_last_of('/');
	filename_start_         = last_sep_pos == string::npos ? 0 : last_sep_pos + 1;
	const auto ext_pos      = full_path_.find_last_of('.');

	// Only treat the '.' as an extension separator if it's actually within the
	// filename part of the path (ie. after the last '/'), otherwise a '.' in a
	// parent directory name (eg. "user.name/My Folder") would cause
	// filename_end_ to end up before filename_start_
	filename_end_ = (ext_pos == string::npos || ext_pos < filename_start_) ? full_path_.size() : ext_pos;
}

// -----------------------------------------------------------------------------
// Returns the path part of the full path
// -----------------------------------------------------------------------------
string_view strutil::Path::path(bool include_end_sep) const
{
	if (filename_start_ == 0 || filename_start_ == string::npos)
		return {};

	return include_end_sep ? string_view{ full_path_.data(), filename_start_ }
						   : string_view{ full_path_.data(), filename_start_ - 1 };
}

// -----------------------------------------------------------------------------
// Returns the filename part of the full path
// -----------------------------------------------------------------------------
string_view strutil::Path::fileName(bool include_extension) const
{
	if (filename_start_ == string::npos)
		return {};

	return include_extension ? string_view{ full_path_.data() + filename_start_ }
							 : string_view{ full_path_.data() + filename_start_, filename_end_ - filename_start_ };
}

// -----------------------------------------------------------------------------
// Returns the extension part of the filename
// -----------------------------------------------------------------------------
string_view strutil::Path::extension() const
{
	if (filename_start_ == string::npos || filename_end_ >= full_path_.size())
		return {};

	return string_view{ full_path_.data() + filename_end_ + 1 };
}

// -----------------------------------------------------------------------------
// Returns the path part of the full path as a vector of string_views
// -----------------------------------------------------------------------------
vector<string_view> strutil::Path::pathParts() const
{
	if (filename_start_ == 0 || filename_start_ == string::npos)
		return {};

	return splitV({ full_path_.data(), filename_start_ - 1 }, '/');
}

// -----------------------------------------------------------------------------
// Returns true if the filename has an extension, false otherwise
// -----------------------------------------------------------------------------
bool strutil::Path::hasExtension() const
{
	return filename_start_ != string::npos && filename_end_ < full_path_.size();
}

// -----------------------------------------------------------------------------
// Returns true if the extension matches [ext], false otherwise
// -----------------------------------------------------------------------------
bool strutil::Path::extensionIs(string_view ext) const
{
	return equalCI(extension(), ext);
}

// -----------------------------------------------------------------------------
// Sets the full path to [full_path] and updates the path, filename, and
// extension parts accordingly
// -----------------------------------------------------------------------------
void strutil::Path::set(string_view full_path)
{
	full_path_ = full_path;

	// Enforce / as separators
	std::ranges::replace(full_path_, '\\', '/');

	const auto last_sep_pos = full_path_.find_last_of('/');
	filename_start_         = last_sep_pos == string::npos ? 0 : last_sep_pos + 1;
	const auto ext_pos      = full_path_.find_last_of('.');
	filename_end_           = (ext_pos == string::npos || ext_pos < filename_start_) ? full_path_.size() : ext_pos;
}

// -----------------------------------------------------------------------------
// Sets the path part of the full path to [path]
// -----------------------------------------------------------------------------
void strutil::Path::setPath(string_view path)
{
	if (filename_start_ == string::npos)
		return;

	// Ensure given path doesn't end with a separator
	if (path.back() == '/' || path.back() == '\\')
		path.remove_suffix(1);

	if (filename_start_ == 0)
	{
		// No path, insert path and separator at beginning
		full_path_.insert(full_path_.begin(), '/');
		full_path_.insert(full_path_.begin(), path.begin(), path.end());
		filename_start_ += path.size() + 1;
		filename_end_ += path.size() + 1;
	}
	else
	{
		full_path_.replace(0, filename_start_ - 1, path.data(), path.size());
		const auto fn_start_old = filename_start_;
		filename_start_         = path.size() + 1;
		filename_end_ -= fn_start_old - filename_start_;
	}
}

// -----------------------------------------------------------------------------
// Sets the filename part of the full path to [file_name]
// -----------------------------------------------------------------------------
void strutil::Path::setFileName(string_view file_name)
{
	if (filename_start_ == string::npos)
		return;

	if (filename_start_ >= full_path_.size())
	{
		filename_start_ = full_path_.size();
		full_path_.append(file_name.data(), file_name.size());
		filename_end_ = full_path_.size();
	}
	else
	{
		full_path_.replace(filename_start_, filename_end_ - filename_start_, file_name.data(), file_name.size());
		filename_end_ = filename_start_ + file_name.size();
	}

	// Sanitize new filename
	std::replace(full_path_.begin() + filename_start_, full_path_.begin() + filename_end_, '/', '_');
	std::replace(full_path_.begin() + filename_start_, full_path_.begin() + filename_end_, '\\', '_');
	std::replace(full_path_.begin() + filename_start_, full_path_.begin() + filename_end_, '.', '_');
}

// -----------------------------------------------------------------------------
// Sets the extension part of the full path to [extension]
// -----------------------------------------------------------------------------
void strutil::Path::setExtension(string_view extension)
{
	if (extension.empty())
	{
		full_path_.erase(filename_end_);
		return;
	}

	if (filename_end_ < full_path_.size())
		full_path_.erase(filename_end_ + 1);
	else
		full_path_.push_back('.');

	full_path_.append(extension.data(), extension.size());

	// Sanitize new extension
	std::replace(full_path_.begin() + filename_end_, full_path_.end(), '/', '_');
	std::replace(full_path_.begin() + filename_end_, full_path_.end(), '\\', '_');
}

// -----------------------------------------------------------------------------
// Returns the filename part of [full_path]
// -----------------------------------------------------------------------------
string_view strutil::Path::fileNameOf(string_view full_path, bool include_extension)
{
	int pos;
	for (pos = static_cast<int>(full_path.size()) - 1; pos > 0; --pos)
		if (full_path[pos - 1] == '/' || full_path[pos - 1] == '\\')
			break;

	if (!include_extension)
	{
		const auto ext_pos = full_path.find_last_of('.');
		if (ext_pos != string_view::npos && ext_pos >= static_cast<size_t>(pos))
			full_path.remove_suffix(full_path.size() - ext_pos);
	}

	return pos > 0 ? full_path.substr(pos) : full_path;
}

// -----------------------------------------------------------------------------
// Returns the extension part of [full_path]
// -----------------------------------------------------------------------------
string_view strutil::Path::extensionOf(string_view full_path)
{
	const auto ext_pos = full_path.find_last_of('.');
	return ext_pos == string_view::npos ? string_view{} : full_path.substr(ext_pos + 1);
}

// -----------------------------------------------------------------------------
// Returns the path part of [full_path]
// -----------------------------------------------------------------------------
string_view strutil::Path::pathOf(string_view full_path, bool include_end_sep)
{
	const auto last_sep_pos = full_path.find_last_of("/\\");
	return last_sep_pos == string_view::npos ? string_view{}
											 : full_path.substr(0, include_end_sep ? last_sep_pos + 1 : last_sep_pos);
}

// -----------------------------------------------------------------------------
// Returns true if [left] and [right] are the same file path, false otherwise
// -----------------------------------------------------------------------------
bool strutil::Path::filePathsMatch(string_view left, string_view right)
{
	const auto sz = left.size();
	if (right.size() != sz)
		return false;

	if (app::platform() == app::Platform::Linux)
	{
		for (auto a = 0u; a < sz; ++a)
		{
			// Backslash and forward-slash are the same
			if (left[a] == '\\' && right[a] == '/' || left[a] == '/' && right[a] == '\\')
				continue;

			// Case-sensitive
			if (left[a] != right[a])
				return false;
		}
	}
	else
	{
		for (auto a = 0u; a < sz; ++a)
		{
			// Backslash and forward-slash are the same
			if (left[a] == '\\' && right[a] == '/' || left[a] == '/' && right[a] == '\\')
				continue;

			// Case-insensitive
			if (std::tolower(static_cast<unsigned char>(left[a])) != std::tolower(static_cast<unsigned char>(right[a])))
				return false;
		}
	}

	return true;
}

// -----------------------------------------------------------------------------
// Reads the text file at [filename], processing any #include statements in the
// file recursively. The resulting 'expanded' text is written to [out]
// -----------------------------------------------------------------------------
void strutil::processIncludes(const string& filename, string& out)
{
	// Open file
	// TODO: Implement reading line to string in SFile
	wxTextFile file;
	if (!file.Open(wxString::FromUTF8(filename)))
		return;

	// Get file path
	const Path fn(filename);
	auto       path = fn.path(true);

	// Go through line-by-line
	string    line = file.GetNextLine().utf8_string();
	Tokenizer tz;
	tz.setSpecialCharacters("");
	while (!file.Eof())
	{
		// Check for #include
		if (startsWithCI(ltrim(line), "#include"))
		{
			// Get filename to include
			tz.openString(line);
			tz.adv(); // Skip #include

			// Process the file
			processIncludes(fmt::format("{}{}", path, tz.next().text), out);
		}
		else
			out.append(line + "\n");

		line = file.GetNextLine().utf8_string();
	}
}

// -----------------------------------------------------------------------------
// Reads the text entry [entry], processing any #include statements in the
// entry text recursively. This will search in the resource folder and archive
// as well as in the parent archive. The resulting 'expanded' text is written
// to [out]
// -----------------------------------------------------------------------------
void strutil::processIncludes(const ArchiveEntry* entry, string& out, bool use_res)
{
	// Check entry was given
	if (!entry)
		return;

	// Write entry to temp file
	const auto filename = app::path(entry->name(), app::Dir::Temp);
	entry->exportFile(filename);

	// Open file
	wxTextFile file;
	if (!file.Open(wxString::FromUTF8(filename)))
		return;

	// Go through line-by-line
	Tokenizer tz;
	tz.setSpecialCharacters("");
	auto line = file.GetFirstLine().utf8_string();
	while (!file.Eof())
	{
		// Check for #include
		if (startsWithCI(ltrim(line), "#include"))
		{
			// Get name of entry to include
			tz.openString(line);
			auto name = entry->path() + tz.next().text;

			// Get the entry
			bool          done      = false;
			ArchiveEntry* entry_inc = entry->parent()->entryAtPath(name);
			// DECORATE paths start from the root, not from the #including entry's directory
			if (!entry_inc)
				entry_inc = entry->parent()->entryAtPath(tz.current().text);
			if (entry_inc)
			{
				processIncludes(entry_inc, out);
				done = true;
			}
			else
				log::warning(2, fmt::format("Couldn't find entry to #include: {}", name));

			// Look in resource pack
			if (use_res && !done && app::archiveManager().programResourceArchive())
			{
				name      = "config/games/" + tz.current().text;
				entry_inc = app::archiveManager().programResourceArchive()->entryAtPath(name);
				if (entry_inc)
				{
					processIncludes(entry_inc, out);
					done = true;
				}
			}

			// Okay, we've exhausted all possibilities
			if (!done)
				log::error(
					fmt::format("Attempting to #include nonexistant entry \"{}\" from entry {}", name, entry->name()));
		}
		else
			out.append(line + "\n");

		line = file.GetNextLine().utf8_string();
	}

	// Delete temp file
	wxRemoveFile(wxString::FromUTF8(filename));
}

// -----------------------------------------------------------------------------
// Joins the given [strings] into a single string, separated by [separator]
// -----------------------------------------------------------------------------
string strutil::join(const vector<string>& strings, string_view separator)
{
	string out;
	for (auto i = 0u; i < strings.size(); ++i)
	{
		if (i > 0)
			out.append(separator);
		out.append(strings[i]);
	}
	return out;
}

// -----------------------------------------------------------------------------
// Converts the given [str] to an integer, using the specified [base]
// -----------------------------------------------------------------------------
int strutil::asInt(string_view str, int base)
{
	int        val    = 0;
	const auto result = std::from_chars(str.data(), str.data() + str.size(), val, base);
	if (result.ec == std::errc::invalid_argument)
		log::error("Can't convert \"{}\" to an integer (invalid)", str);
	else if (result.ec == std::errc::result_out_of_range)
		log::error("Can't convert \"{}\" to an integer (out of range)", str);

	return val;
}

// -----------------------------------------------------------------------------
// Converts the given [str] to an unsigned integer, using the specified [base]
// -----------------------------------------------------------------------------
unsigned strutil::asUInt(string_view str, int base)
{
	unsigned   val    = 0;
	const auto result = std::from_chars(str.data(), str.data() + str.size(), val, base);
	if (result.ec == std::errc::invalid_argument)
		log::error("Can't convert \"{}\" to an unsigned integer (invalid)", str);
	else if (result.ec == std::errc::result_out_of_range)
		log::error("Can't convert \"{}\" to an unsigned integer (out of range)", str);

	return val;
}

// -----------------------------------------------------------------------------
// Converts the given [str] to a float
// -----------------------------------------------------------------------------
float strutil::asFloat(string_view str)
{
	float val = 0;

#ifdef _MSC_VER
	const auto result = std::from_chars(str.data(), str.data() + str.size(), val);
	if (result.ec == std::errc::invalid_argument)
		log::error("Can't convert \"{}\" to a float (invalid)", str);
	else if (result.ec == std::errc::result_out_of_range)
		log::error("Can't convert \"{}\" to a float (out of range)", str);
#else
	// TODO: Remove this once non-MSVC compilers support std::from_chars with float
	try
	{
		val = std::stof(string{ str });
	}
	catch (const std::exception& ex)
	{
		log::error("Can't convert \"{}\" to a float ({})", str, ex.what());
		return 0.f;
	}
#endif

	return val;
}

// -----------------------------------------------------------------------------
// Converts the given [str] to a double
// -----------------------------------------------------------------------------
double strutil::asDouble(string_view str)
{
	double val = 0;

#ifdef _MSC_VER
	const auto result = std::from_chars(str.data(), str.data() + str.size(), val);
	if (result.ec == std::errc::invalid_argument)
		log::error("Can't convert \"{}\" to a double (invalid)", str);
	else if (result.ec == std::errc::result_out_of_range)
		log::error("Can't convert \"{}\" to a double (out of range)", str);
#else
	// TODO: Remove this once non-MSVC compilers support std::from_chars with double
	try
	{
		val = std::stod(string{ str });
	}
	catch (const std::exception& ex)
	{
		log::error("Can't convert \"{}\" to a double ({})", str, ex.what());
		return 0.;
	}
#endif

	return val;
}

// -----------------------------------------------------------------------------
// Converts the given [str] to a boolean.
// Empty, 0 or "false" are false, everything else true
// -----------------------------------------------------------------------------
bool strutil::asBoolean(string_view str)
{
	return !(str.empty() || str == "0" || equalCI(str, "false"));
}

// -----------------------------------------------------------------------------
// Converts the given [str] to an integer, using the specified [base].
// Returns true if successful, false otherwise
// -----------------------------------------------------------------------------
bool strutil::toInt(string_view str, int& target, int base)
{
	const auto result = std::from_chars(str.data(), str.data() + str.size(), target, base);

	if (result.ec == std::errc::invalid_argument)
	{
		log::error("Can't convert \"{}\" to an integer (invalid)", str);
		return false;
	}
	if (result.ec == std::errc::result_out_of_range)
	{
		log::error("Can't convert \"{}\" to an integer (out of range)", str);
		return false;
	}

	return true;
}

// -----------------------------------------------------------------------------
// Converts the given [str] to an unsigned integer, using the specified [base].
// Returns true if successful, false otherwise
// -----------------------------------------------------------------------------
bool strutil::toUInt(string_view str, unsigned& target, int base)
{
	const auto result = std::from_chars(str.data(), str.data() + str.size(), target, base);

	if (result.ec == std::errc::invalid_argument)
	{
		log::error("Can't convert \"{}\" to an unsigned integer (invalid)", str);
		return false;
	}
	if (result.ec == std::errc::result_out_of_range)
	{
		log::error("Can't convert \"{}\" to an unsigned integer (out of range)", str);
		return false;
	}

	return true;
}

// -----------------------------------------------------------------------------
// Converts the given [str] to a float.
// Returns true if successful, false otherwise
// -----------------------------------------------------------------------------
bool strutil::toFloat(string_view str, float& target)
{
#ifdef _MSC_VER
	const auto result = std::from_chars(str.data(), str.data() + str.size(), target);

	if (result.ec == std::errc::invalid_argument)
	{
		log::error("Can't convert \"{}\" to a float (invalid)", str);
		return false;
	}
	if (result.ec == std::errc::result_out_of_range)
	{
		log::error("Can't convert \"{}\" to a float (out of range)", str);
		return false;
	}
#else
	// TODO: Remove this once non-MSVC compilers support std::from_chars with float
	try
	{
		target = std::stof(string{ str });
	}
	catch (const std::exception& ex)
	{
		log::error("Can't convert \"{}\" to a float ({})", str, ex.what());
		return false;
	}
#endif

	return true;
}

// -----------------------------------------------------------------------------
// Converts the given [str] to a double.
// Returns true if successful, false otherwise
// -----------------------------------------------------------------------------
bool strutil::toDouble(string_view str, double& target)
{
#ifdef _MSC_VER
	const auto result = std::from_chars(str.data(), str.data() + str.size(), target);

	if (result.ec == std::errc::invalid_argument)
	{
		log::error("Can't convert \"{}\" to a double (invalid)", str);
		return false;
	}
	if (result.ec == std::errc::result_out_of_range)
	{
		log::error("Can't convert \"{}\" to a double (out of range)", str);
		return false;
	}
#else
	// TODO: Remove this once non-MSVC compilers support std::from_chars with double
	try
	{
		target = std::stod(string{ str });
	}
	catch (const std::exception& ex)
	{
		log::error("Can't convert \"{}\" to a double ({})", str, ex.what());
		return false;
	}
#endif

	return true;
}

// -----------------------------------------------------------------------------
// Converts a string_view [str] to a string, where [str] can be null-terminated.
// If not null-terminated, the size of the string_view is used instead.
// -----------------------------------------------------------------------------
string strutil::toString(string_view str)
{
	const auto end = str.find('\0');
	return string{ str.data(), end == string_view::npos ? str.size() : end };
}

// -----------------------------------------------------------------------------
// Creates and returns a string_view from the given [chars].
// The size of the string_view is either the position of the first found null in
// [chars], or [max_length], whatever comes first.
// -----------------------------------------------------------------------------
string_view strutil::viewFromChars(const char* chars, unsigned max_length)
{
	string_view::size_type size = 0;
	while (size < max_length)
	{
		if (chars[size] == '\0')
			break;

		++size;
	}

	return { chars, size };
}

// -----------------------------------------------------------------------------
// Writes the given [str] to the given [chars] buffer, up to [max_length]
// If [str] is shorter than [max_length], the rest of the buffer is filled with
// nulls
// -----------------------------------------------------------------------------
void strutil::writeChars(string_view str, char* chars, unsigned max_length)
{
	auto size = std::min(static_cast<string_view::size_type>(max_length), str.size());
	std::ranges::copy(str.substr(0, size), chars);
	if (size < max_length)
		std::fill(chars + size, chars + max_length, '\0');
}

// -----------------------------------------------------------------------------
// Splits [str] into tokens, using given [options]
// -----------------------------------------------------------------------------
vector<strutil::Token> strutil::tokenize(const string& str, const TokenizeOptions& options)
{
	vector<Token> tokens;
	tokenize(tokens, str, options);
	return tokens;
}

// -----------------------------------------------------------------------------
// Splits [str] into [tokens], using given [options]
// -----------------------------------------------------------------------------
void strutil::tokenize(vector<Token>& tokens, const string& str, const TokenizeOptions& options)
{
	auto     end           = str.size();
	auto     pos           = 0u;
	auto     line_no       = 1u;
	auto     line_comment  = false;
	auto     block_comment = 0; // 0=none, 1=c, 2=lua
	unsigned token_start   = end;

	while (pos < end)
	{
		auto& current = str[pos];

		// Newline
		if (current == '\n')
		{
			// Add current token if needed
			if (token_start < end)
			{
				tokens.push_back(
					{ .text          = { str.data() + token_start, pos - token_start },
					  .quoted_string = false,
					  .line_no       = line_no,
					  .position      = token_start });
				token_start = end;
			}

			++line_no;
			++pos;
			line_comment = false;

			continue;
		}

		// Within line comment
		if (line_comment)
		{
			++pos;
			continue;
		}

		// Within block comment
		if (block_comment > 0)
		{
			if ((block_comment == 1 && current == '*' && pos + 1 < end && str[pos + 1] == '/') || // C-style
				(block_comment == 2 && current == ']' && pos + 1 < end && str[pos + 1] == ']'))   // Lua
			{
				pos += 2;
				block_comment = 0;
			}
			else
				++pos;

			continue;
		}

		// Whitespace
		// if (current == ' ' || current == '\t' || current == '\r' || current == '\f' || current == '\v')
		if (options.whitespace_characters.find(current) != string::npos)
		{
			// Add current token if needed
			if (token_start < end)
			{
				tokens.push_back(
					{ .text          = { str.data() + token_start, pos - token_start },
					  .quoted_string = false,
					  .line_no       = line_no,
					  .position      = token_start });
				token_start = end;
			}

			++pos;
			continue;
		}

		// C-style block comment
		if (options.comments_cstyle && current == '/' && pos + 1 < end && str[pos + 1] == '*')
		{
			// Add current token if needed
			if (token_start < end)
			{
				tokens.push_back(
					{ .text          = { str.data() + token_start, pos - token_start },
					  .quoted_string = false,
					  .line_no       = line_no,
					  .position      = token_start });
				token_start = end;
			}

			pos += 2;
			block_comment = 1;
			continue;
		}

		// Lua-style comment (block or line)
		if (options.comments_lua && current == '-' && pos + 1 < end && str[pos + 1] == '-')
		{
			// Add current token if needed
			if (token_start < end)
			{
				tokens.push_back(
					{ .text          = { str.data() + token_start, pos - token_start },
					  .quoted_string = false,
					  .line_no       = line_no,
					  .position      = token_start });
				token_start = end;
			}

			pos += 2;

			// Check for block comment (--[[)
			if (pos + 1 < end && str[pos] == '[' && str[pos + 1] == '[')
			{
				block_comment = 2;
				pos += 2;
			}
			else
				line_comment = true;

			continue;
		}

		// CPP-style line comment
		if (options.comments_cppstyle && current == '/' && pos + 1 < end && str[pos + 1] == '/')
		{
			// Add current token if needed
			if (token_start < end)
			{
				tokens.push_back(
					{ .text          = { str.data() + token_start, pos - token_start },
					  .quoted_string = false,
					  .line_no       = line_no,
					  .position      = token_start });
				token_start = end;
			}

			pos += 2;

			// Check for DB editor comment
			if (options.decorate && pos < end && str[pos] == '$')
			{
				// Read to the end of the line
				token_start = pos - 2;
				while (++pos < end)
					if (str[pos] == '\n')
						break;

				// Add as token
				tokens.push_back(
					{ .text          = { str.data() + token_start, pos - token_start },
					  .quoted_string = false,
					  .line_no       = line_no,
					  .position      = token_start });
				token_start = end;
			}
			else
				line_comment = true;

			continue;
		}

		// Double hash line comment
		if (options.comments_doublehash && current == '#' && pos + 1 < end && str[pos + 1] == '#')
		{
			// Add current token if needed
			if (token_start < end)
			{
				tokens.push_back(
					{ .text          = { str.data() + token_start, pos - token_start },
					  .quoted_string = false,
					  .line_no       = line_no,
					  .position      = token_start });
				token_start = end;
			}

			pos += 2;
			line_comment = true;
			continue;
		}

		// Single hash line comment
		if (options.comments_hash && current == '#')
		{
			// Add current token if needed
			if (token_start < end)
			{
				tokens.push_back(
					{ .text          = { str.data() + token_start, pos - token_start },
					  .quoted_string = false,
					  .line_no       = line_no,
					  .position      = token_start });
				token_start = end;
			}

			++pos;
			line_comment = true;
			continue;
		}

		// Shell line comment
		if (options.comments_shell && current == ';')
		{
			// Add current token if needed
			if (token_start < end)
			{
				tokens.push_back(
					{ .text          = { str.data() + token_start, pos - token_start },
					  .quoted_string = false,
					  .line_no       = line_no,
					  .position      = token_start });
				token_start = end;
			}

			++pos;
			line_comment = true;
			continue;
		}

		// Quoted string
		if (current == '"' && pos + 1 < end)
		{
			// Add current token if needed
			if (token_start < end)
				tokens.push_back(
					{ .text          = { str.data() + token_start, pos - token_start },
					  .quoted_string = false,
					  .line_no       = line_no,
					  .position      = token_start });

			++pos;
			token_start = pos;
			while (pos < end)
			{
				if (str[pos] == '"')
				{
					tokens.push_back(
						{ .text          = { str.data() + token_start, pos - token_start },
						  .quoted_string = true,
						  .line_no       = line_no,
						  .position      = token_start });
					++pos;
					break;
				}
				if (str[pos] == options.string_escape)
					++pos;

				++pos;
			}

			token_start = end;
			continue;
		}

		// Special character
		if (options.special_characters.find(current) != string::npos)
		{
			// Add current token if needed
			if (token_start < end)
			{
				tokens.push_back(
					{ .text          = { str.data() + token_start, pos - token_start },
					  .quoted_string = false,
					  .line_no       = line_no,
					  .position      = token_start });
				token_start = end;
			}

			tokens.push_back(
				{ .text = { str.data() + pos, 1 }, .quoted_string = false, .line_no = line_no, .position = pos });
			++pos;
			continue;
		}

		// Anything else - begin or continue token
		if (token_start == end)
			token_start = pos;

		++pos;
	}

	// Add last token if needed
	if (token_start < end)
	{
		tokens.push_back(
			{ .text          = { str.data() + token_start, pos - token_start },
			  .quoted_string = false,
			  .line_no       = line_no,
			  .position      = token_start });
		token_start = end;
	}
}
