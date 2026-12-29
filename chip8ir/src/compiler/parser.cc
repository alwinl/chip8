/*
 * parser.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include <stdexcept>
#include <stack>
#include <variant>
#include <cassert>

namespace {

	using namespace compiler;

	using Cursor = ChateTokens::const_iterator;


	enum class NonTerminal { PROGRAM, FUNCTION_DEFINITION, BLOCK };

	using StackEntry = std::variant<NonTerminal, ChateToken::Type>;

	struct TableEntry
	{
		NonTerminal non_terminal;
		ChateToken::Type lookahead;
		std::vector<StackEntry> production;
	};

	using Table = std::vector<TableEntry>;

	const Table parser_table = {
		{
			NonTerminal::PROGRAM,
			ChateToken::Type::VOID,
			{
				StackEntry{ NonTerminal::FUNCTION_DEFINITION }
			}
		},
		{
			NonTerminal::FUNCTION_DEFINITION,
			ChateToken::Type::VOID,
			{
				StackEntry{ ChateToken::Type::VOID},
				StackEntry{ ChateToken::Type::IDENTIFIER},
				StackEntry{ ChateToken::Type::LEFT_PAREN},
				StackEntry{ ChateToken::Type::RIGHT_PAREN},
				StackEntry{ NonTerminal::BLOCK },
			}
		},
		{
			NonTerminal::BLOCK,
			ChateToken::Type::LEFT_BRACE,
			{
				StackEntry{ ChateToken::Type::LEFT_BRACE},
				StackEntry{ ChateToken::Type::RIGHT_BRACE},
			}
		}
	};

	bool match( const Cursor& cursor, const Cursor& end, ChateToken::Type type, std::string lexeme = "" )
	{
		if( cursor == end )
			return false;

		if( cursor->type != type )
			return false;

		if( !lexeme.empty() && cursor->lexeme != lexeme )
			return false;

		return true;
	}

	ChateToken consume( Cursor& cursor, const Cursor& end, ChateToken::Type type, const std::string& lexeme, const std::string& message)
	{
		if( match( cursor, end, type, lexeme ) ) {
			ChateToken token = *cursor;
			++cursor;
			return token;
		}

		throw std::runtime_error(
			"FileName:" + std::to_string(cursor->line_no) + ":" + std::to_string(cursor->column_no)
			+ ": Parse error: " + message + " (expected '" + lexeme + "', got '" + cursor->lexeme + "')" );
	}

} // namespace
namespace compiler
{
	ChateASTree parse_chate_tokens( const ChateTokens& tokens )
	{
		ChateASTree tree{};

		std::stack<StackEntry> the_stack;

		the_stack.push( ChateToken::Type::END_OF_INPUT );
		the_stack.push( NonTerminal::PROGRAM );

		Cursor cursor = tokens.begin();
		Cursor end = tokens.end();

		while( ! the_stack.empty() ) {

			if( std::holds_alternative<NonTerminal>( the_stack.top() ) ) {

				StackEntry current = the_stack.top();

				bool found = false;

				for( const TableEntry& entry : parser_table ) {
					if( entry.non_terminal != std::get<NonTerminal>(current) )
						continue;

					if( entry.lookahead != cursor->type )
						continue;

					found = true;

					the_stack.pop();

					for( auto it = entry.production.rbegin(); it != entry.production.rend(); ++it )
						the_stack.push( *it );

					break;
				}

				if( !found ) {
					// report error
					break;
				}

			} else {

				if( !match( cursor, end, std::get<ChateToken::Type>(the_stack.top()) ) ) {
					; // report error
					break;
				}

				the_stack.pop();
				++cursor;

			}
		};

		if( cursor != tokens.end()) {
			ChateASTNode error {
				ChateASTError {
					"Expected a function definition",
				},
				cursor->line_no,
				cursor->column_no
			};

			tree.nodes.push_back(std::move(error));
		}

		return tree;
	}

}
