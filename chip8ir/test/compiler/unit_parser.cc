/*
 * unit_parser.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include <gtest/gtest.h>

#include <compiler/chate.h>

TEST(UnitParser, empty_produces_nothing )
{
	using namespace compiler;

	const ChateTokens tokens {
		ChateToken{ ChateToken::Type::END_OF_INPUT, "", 0, 0 }
	};

	ChateASTree tree = parse_chate_tokens( tokens );

	ASSERT_EQ( tree.nodes.size(), 1 );
	ASSERT_TRUE( std::holds_alternative<ChateASTError>(tree.nodes[0].node) );

	EXPECT_EQ( std::get<ChateASTError>(tree.nodes[0].node).message, "Expected a function definition" );

}

TEST(UnitParser, basic_program )
{
	using namespace compiler;

	const ChateTokens tokens {
		ChateToken{ ChateToken::Type::VOID, "void", 1, 1 },
		ChateToken{ ChateToken::Type::IDENTIFIER, "setup", 1, 6 },
		ChateToken{ ChateToken::Type::LEFT_PAREN, "(", 1, 11 },
		ChateToken{ ChateToken::Type::RIGHT_PAREN, ")", 1, 12 },
		ChateToken{ ChateToken::Type::LEFT_BRACE, "{", 2, 1 },
		ChateToken{ ChateToken::Type::RIGHT_BRACE, "}", 3, 1 },
		ChateToken{ ChateToken::Type::END_OF_INPUT, "", 0, 0 }
	};

	ChateASTree tree = parse_chate_tokens( tokens );



}