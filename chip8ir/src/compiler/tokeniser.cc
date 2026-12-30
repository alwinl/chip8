/*
 * tokeniser.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston,
 * MA 02110-1301, USA.
 */

#include "compiler/chate.h"

#include <regex>
#include <cassert>

namespace compiler
{
	using TokenMatcher = std::pair<std::regex, ChateToken::Type>;
	const std::regex whitespace = std::regex(R"(^\s+)");
	const std::regex comment = std::regex(R"(^//[^\n]*)");

	const std::vector<TokenMatcher> match_set =
	{
		{ std::regex(R"(^[()])"), ChateToken::Type::PAREN },
		{ std::regex(R"(^[{}])"), ChateToken::Type::BRACE },
		{ std::regex(R"(^void)"), ChateToken::Type::VOID },
		{ std::regex(R"(^[A-Za-z_][A-Za-z_0-9]*)"), ChateToken::Type::IDENTIFIER },

		// { std::regex(R"(^\\\\[^\n]*)"), ChateToken::Type::COMMENT },
		// { std::regex(R"(^[+/*\-])"), ChateToken::Type::OPERATOR },
		// { std::regex(R"(^(=|EQU)\b)", std::regex::icase), ChateToken::Type::ASSIGNMENT },
		// { std::regex(R"(^(OPTION|ALIGN|DB|DW)\b)", std::regex::icase), ChateToken::Type::DIRECTIVE },
		// { std::regex(R"(^[Vv][0-9a-fA-F]\b)"), ChateToken::Type::REGISTER },
		// { std::regex(R"(^[A-Za-z_][A-Za-z_0-9]*:)"), ChateToken::Type::LABEL },
		// { std::regex(R"(^\.[A-Za-z_][A-Za-z_0-9]*)"), ChateToken::Type::DIRECTIVE },
		// { std::regex(R"(^\[[A-Za-z_][A-Za-z_0-9]*\])"), ChateToken::Type::IDENTIFIER },
		// { std::regex(R"(^[A-Za-z_][A-Za-z_0-9]*)"), ChateToken::Type::IDENTIFIER },
		// { std::regex(R"(^#(0[bB][01]+|0[xX][0-9A-Fa-f]+|[0-9A-Fa-f]+))"), ChateToken::Type::NUMBER },
		// { std::regex(R"(^(0[bB][01]+|0[xX][0-9A-Fa-f]+|\d+))"), ChateToken::Type::NUMBER },
		// { std::regex(R"(^,)"), ChateToken::Type::COMMA }
	};

	void tokenise_line( const std::string& input, std::size_t line_no, ChateTokens& tokens )
	{
		std::size_t cursor = 0;
		auto end = input.cend();

		while( cursor < input.size() ) {

			auto begin = input.cbegin() + cursor;
			std::smatch match;
			bool matched = false;

			// filter out whitespace
			if( std::regex_search( begin, end, match, whitespace) ) {
				cursor += match[0].length();
				if( cursor >= input.size())
					break;

				begin  += match[0].length();
			}

			if( std::regex_search( begin, end, match, comment) ) {
				cursor += match[0].length();
				if( cursor >= input.size())
					break;

				begin  += match[0].length();
			}

			for( const auto& [pattern, type] : match_set ) {

				if( ! std::regex_search( begin, end, match, pattern) )
					continue;

				assert( match.position() == 0 );
				assert( match.length() > 0 );

				const std::string lexeme = match[0];

				tokens.push_back( { type, lexeme, line_no, cursor + 1 } );

				cursor += lexeme.size();
				matched = true;
				break;
			}

			if( !matched ) {
				tokens.push_back( { ChateToken::Type::INVALID, std::string(1, input[cursor]), line_no, cursor + 1 } );
				cursor++;
			}
		}
	}

	ChateTokens tokenise_chate_source( const ChateSource& source )
	{
		ChateTokens tokens{};

		for( const auto& [text, line_no] : source )
			tokenise_line( text, line_no, tokens );

		tokens.push_back( { ChateToken::Type::END_OF_INPUT, "", 0, 0 } );

		return tokens;
	}
}