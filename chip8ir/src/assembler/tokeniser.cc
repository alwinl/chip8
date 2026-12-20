 /*
  * asm_tokeniser.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "assembler/tokeniser.h"

#include <regex>
#include <unordered_map>
#include <cassert>
#include <string>

namespace {
	struct TokenMatcher
	{
		std::regex pattern;
		ASMToken::Type type;
		bool skip_token;
	};

	std::vector<TokenMatcher> match_set =
	{
		TokenMatcher{ std::regex(R"(^;[^\n]*)"), ASMToken::Type::COMMENT, false},
		TokenMatcher{ std::regex(R"(^\s+)"), ASMToken::Type::WHITESPACE, true },
		TokenMatcher{ std::regex(R"(^[+/*\-])"), ASMToken::Type::OPERATOR, false },
		TokenMatcher{ std::regex(R"(^(=|EQU)\b)", std::regex::icase), ASMToken::Type::ASSIGNMENT, false },
		TokenMatcher{ std::regex(R"(^(OPTION|ALIGN|DB|DW)\b)", std::regex::icase), ASMToken::Type::DIRECTIVE, false },
		TokenMatcher{ std::regex(R"(^[Vv][0-9a-fA-F]\b)"), ASMToken::Type::REGISTER, false },
		TokenMatcher{ std::regex(R"(^[A-Za-z_][A-Za-z_0-9]*:)"), ASMToken::Type::LABEL, false },
		TokenMatcher{ std::regex(R"(^\.[A-Za-z_][A-Za-z_0-9]*)"), ASMToken::Type::DIRECTIVE, false },
		TokenMatcher{ std::regex(R"(^\[[A-Za-z_][A-Za-z_0-9]*\])"), ASMToken::Type::IDENTIFIER, false },
		TokenMatcher{ std::regex(R"(^[A-Za-z_][A-Za-z_0-9]*)"), ASMToken::Type::IDENTIFIER, false },
		TokenMatcher{ std::regex(R"(^#(0[bB][01]+|0[xX][0-9A-Fa-f]+|[0-9A-Fa-f]+))"), ASMToken::Type::NUMBER, false },	// # prefixed (hex-style)
		TokenMatcher{ std::regex(R"(^(0[bB][01]+|0[xX][0-9A-Fa-f]+|\d+))"), ASMToken::Type::NUMBER, false },	// normal numbers
		TokenMatcher{ std::regex(R"(^,)"), ASMToken::Type::COMMA, false }
	};

	void tokenise_line( const std::string& input, std::size_t line_no, ASMTokens & tokens )
	{
		std::size_t cursor = 0;
		auto end = input.cend();

		while( cursor < input.size() ) {

			auto begin = input.cbegin() + cursor;
			std::smatch match;
			bool matched = false;

			for( const auto& match_entry : match_set ) {

				if( ! std::regex_search( begin, end, match, match_entry.pattern) )
					continue;

				assert( match.position() == 0 );
				assert( match.length() > 0 );

				const std::string lexeme = match[0];

				if( ! match_entry.skip_token )
					tokens.push_back( { match_entry.type, lexeme, line_no, cursor + 1 } );

				cursor += lexeme.size();
				matched = true;
				break;
			}

			if( !matched ) {
				tokens.push_back( { ASMToken::Type::INVALID, std::string(1, input[cursor]), line_no, cursor + 1 } );
				cursor++;
			}
		}
	}
} // namespace

ASMTokens tokenise_assembly( ASMSource source )
{
    ASMTokens tokens;

	for( const auto& line : source )
        tokenise_line( line.text, line.line_no, tokens );

	tokens.push_back({ ASMToken::Type::END_OF_INPUT, "", 0, 0 });

    return tokens;
}
