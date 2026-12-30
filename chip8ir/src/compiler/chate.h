/*
 * chate.h Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#pragma once

#include <cstddef>
#include <vector>
#include <string>
#include <iosfwd>
#include <variant>

namespace compiler {

struct ChateLine
{
	std::string text;
	std::size_t line_no;
};

using ChateSource = std::vector<ChateLine>;

struct ChateToken
{
    enum class Type { VOID, IDENTIFIER, PAREN, BRACE, END_OF_INPUT, INVALID };

    Type type;
    std::string lexeme;
    std::size_t line_no;
    std::size_t column_no;
};

inline std::string to_string( const ChateToken::Type& type )
{
	static const std::vector<std::string> token_strings  = { "VOID", "IDENTIFIER", "PAREN", "BRACE", "END_OF_INPUT", "INVALID" };

	return token_strings[static_cast<std::size_t>(type)];
}


using ChateTokens = std::vector<ChateToken>;

struct ChateASTError
{
	std::string message;
};

struct ChateASTFunction
{
	std::string name;
};

using ChateASTNodeData = std::variant<ChateASTError, ChateASTFunction>;

struct ChateASTNode
{
	ChateASTNodeData node;

	std::size_t line_no;
    std::size_t column_no;
};

struct ChateASTree
{
	std::vector<ChateASTNode> nodes;
};

ChateSource load_chate_source( std::istream& is );
ChateTokens tokenise_chate_source( const ChateSource& source );
ChateASTree parse_chate_tokens( const ChateTokens& tokens );

} // namespace compiler
