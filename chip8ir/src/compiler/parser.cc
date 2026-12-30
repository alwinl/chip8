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

#include <cassert>
#include <stack>
#include <stdexcept>
#include <variant>

namespace
{

using namespace compiler;

using Cursor = ChateTokens::const_iterator;

enum class NonTerminal { PROGRAM, PROGRAM_TAIL, FUNCTION_DEFINITION, BLOCK };

struct Terminal
{
	ChateToken::Type type;
	std::string lexeme;
	bool retain;
};

enum class Action { MAKE_FUNCTION };

using StackEntry = std::variant<NonTerminal, Terminal, Action>;

struct TableEntry {
	NonTerminal non_terminal;
	Terminal lookahead;
	std::vector<StackEntry> production;
};

using Table = std::vector<TableEntry>;

const Table parser_table = {
	{
		NonTerminal::PROGRAM,
		Terminal{ ChateToken::Type::VOID, "", false },
		{
			StackEntry{ NonTerminal::FUNCTION_DEFINITION },
			StackEntry{ NonTerminal::PROGRAM_TAIL }
		}
	},
	{
		NonTerminal::PROGRAM_TAIL,
		Terminal{ ChateToken::Type::VOID, "", false },
		{
			StackEntry{ NonTerminal::FUNCTION_DEFINITION },
			StackEntry{ NonTerminal::PROGRAM_TAIL }
		}
	},
	{
		NonTerminal::PROGRAM_TAIL,
		Terminal{ ChateToken::Type::END_OF_INPUT, "", false },
		{
		}
	},
	{
		NonTerminal::FUNCTION_DEFINITION,
		Terminal {ChateToken::Type::VOID, "", false },
		{
			StackEntry{ Terminal{ ChateToken::Type::VOID, "", true } },
			StackEntry{ Terminal{ ChateToken::Type::IDENTIFIER, "", true } },
			StackEntry{ Terminal{ ChateToken::Type::PAREN,"(", false } },
			StackEntry{ Terminal{ ChateToken::Type::PAREN, ")", false } },
			StackEntry{ NonTerminal::BLOCK },
			StackEntry{ Action::MAKE_FUNCTION }
		}
	},
	{
		NonTerminal::BLOCK,
		Terminal{ ChateToken::Type::BRACE, "{", false },
		{
			StackEntry{ Terminal{ ChateToken::Type::BRACE, "{", false } },
			StackEntry{ Terminal{ ChateToken::Type::BRACE, "}", false } },
		}
	}
};

bool match( const Cursor &cursor, const Cursor &end, ChateToken::Type type, std::string lexeme = "" )
{
	if( cursor == end )
		return false;

	if( cursor->type != type )
		return false;

	if( !lexeme.empty() && cursor->lexeme != lexeme )
		return false;

	return true;
}

// ChateToken consume( Cursor &cursor, const Cursor &end, ChateToken::Type type, const std::string &lexeme,
// 					const std::string &message )
// {
// 	if( match( cursor, end, type, lexeme ) ) {
// 		ChateToken token = *cursor;
// 		++cursor;
// 		return token;
// 	}

// 	throw std::runtime_error( "FileName:" + std::to_string( cursor->line_no ) + ":" +
// 							  std::to_string( cursor->column_no ) + ": Parse error: " + message + " (expected '" +
// 							  lexeme + "', got '" + cursor->lexeme + "')" );
// }

} // namespace
namespace compiler
{
ChateASTree parse_chate_tokens( const ChateTokens &tokens )
{
	ChateASTree tree{};

	std::stack<StackEntry> parse_stack;
	std::stack<ChateToken> semantic_stack;
	bool parse_error = false;

	parse_stack.push( Terminal {ChateToken::Type::END_OF_INPUT, ""} );
	parse_stack.push( NonTerminal::PROGRAM );

	Cursor cursor = tokens.begin();
	Cursor end = tokens.end();

	while( !parse_stack.empty() ) {

		StackEntry current = parse_stack.top();

		if( std::holds_alternative<NonTerminal>(current) ) {

			bool found = false;

			for( const TableEntry &entry : parser_table ) {
				if( entry.non_terminal != std::get<NonTerminal>( current ) )
					continue;

				if( !match( cursor, end, entry.lookahead.type, entry.lookahead.lexeme ) )
					continue;

				found = true;

				parse_stack.pop();

				for( auto it = entry.production.rbegin(); it != entry.production.rend(); ++it )
					parse_stack.push( *it );

				break;
			}

			if( !found ) {
				ChateASTNode error{ ChateASTError{
										"Cannot match any table entry, type: " + to_string(cursor->type) + ", and lexeme: " + cursor->lexeme,
									},
									cursor->line_no, cursor->column_no };

				tree.nodes.push_back( std::move( error ) );

				parse_stack.pop();

				parse_error = true;
				break;
			}

		} else if( std::holds_alternative<Terminal>(current) ) {

			const auto& entry = std::get<Terminal>( current );

			if( !match( cursor, end, entry.type, entry.lexeme ) ) {

				ChateASTNode error{ ChateASTError{
										"Match failed. Expected " + to_string( entry.type) + ", " + entry.lexeme + ". "
										"Got " + to_string(cursor->type) + ", " + cursor->lexeme
									},
									cursor->line_no, cursor->column_no };

				tree.nodes.push_back( std::move( error ) );

				parse_stack.pop();

				parse_error = true;
				break;
			}

			if( entry.retain )
				semantic_stack.push( *cursor );

			parse_stack.pop();
			++cursor;

		} else if( std::holds_alternative<Action>(current) ) {

			const auto& entry = std::get<Action>( current );

			switch( entry ) {
			case Action::MAKE_FUNCTION:
				{
					if( semantic_stack.size() < 2 ) {
						ChateASTNode error{ ChateASTError{ "Function definition malformed" }, cursor->line_no, cursor->column_no };
						tree.nodes.push_back( std::move( error ) );
						break;
					}

					std::string name = semantic_stack.top().lexeme;
					semantic_stack.pop();

					size_t line_no = semantic_stack.top().line_no;
					size_t column_no = semantic_stack.top().column_no;
					semantic_stack.pop();

					tree.nodes.push_back( ChateASTNode{ ChateASTFunction{ name }, line_no, column_no } );
				}
				break;

			default:
				break;
			}

			parse_stack.pop();
		}
	}

	if( !parse_error && (cursor != end) ) {
		ChateASTNode error{ ChateASTError{ "Unexpected tokens remaining at end of parsing pass" }, cursor->line_no, cursor->column_no };

		tree.nodes.push_back( std::move( error ) );
	}

	return tree;
}

} // namespace compiler
