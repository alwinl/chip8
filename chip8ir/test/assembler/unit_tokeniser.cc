/*
 * unit_tokeniser.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "assembler/tokeniser.h"

TEST(UnitTokeniser, empty_input_generates_EOI_token)
{
	const ASMSource source {
	};

	ASMTokens tokens = tokenise_assembly( source );

    ASSERT_EQ(tokens.size(), 1);
    EXPECT_EQ(tokens[0].type, ASMToken::Type::END_OF_INPUT);
}

TEST(UnitTokeniser, label_only_generates_two_tokens)
{
	const ASMSource source {
		ASMLine { "start:", 1 }
	};

	ASMTokens tokens = tokenise_assembly( source );

    ASSERT_EQ(tokens.size(), 2);

    EXPECT_EQ(tokens[0].type, ASMToken::Type::LABEL);
    EXPECT_EQ(tokens[0].lexeme, "start:");

    EXPECT_EQ(tokens.back().type, ASMToken::Type::END_OF_INPUT);
}

TEST(UnitTokeniser, ld_instruction_generates_four_tokens)
{
	const ASMSource source {
		ASMLine { "LD V0, 10", 1 }
	};

	ASMTokens tokens = tokenise_assembly( source );

    ASSERT_GE(tokens.size(), 4);

    EXPECT_EQ(tokens[0].type, ASMToken::Type::IDENTIFIER);
    EXPECT_EQ(tokens[0].lexeme, "LD");

    EXPECT_EQ(tokens[1].type, ASMToken::Type::REGISTER);
    EXPECT_EQ(tokens[1].lexeme, "V0");

    EXPECT_EQ(tokens[2].type, ASMToken::Type::COMMA);
    EXPECT_EQ(tokens[2].lexeme, ",");

	EXPECT_EQ(tokens[3].type, ASMToken::Type::NUMBER);
    EXPECT_EQ(tokens[3].lexeme, "10");
}

TEST(UnitTokeniser, db_directive_generates_multiple_tokens)
{
	const ASMSource source {
		ASMLine { ".DB 0xFF, 0x01", 1 }
	};

	ASMTokens tokens = tokenise_assembly( source );

    EXPECT_EQ(tokens[0].type, ASMToken::Type::DIRECTIVE);
    EXPECT_EQ(tokens[0].lexeme, ".DB");

    EXPECT_EQ(tokens[1].lexeme, "0xFF");
    EXPECT_EQ(tokens[2].lexeme, ",");
    EXPECT_EQ(tokens[3].lexeme, "0x01");
}

TEST(UnitTokeniser, comment_tokens_are_generated)
{
	const ASMSource source {
		ASMLine { "LD V0, 1 ; comment here", 1 }
	};

	const ASMTokens tokens = tokenise_assembly( source );

    bool found_comment = false;
    for (const auto& tok : tokens)
        if (tok.type == ASMToken::Type::COMMENT)
            found_comment = true;

    EXPECT_TRUE(found_comment);
}

TEST(UnitTokeniser, each_operator_generates_a_token)
{
	const ASMSource source {
		ASMLine { "+-*/", 1 }
	};

	ASMTokens tokens = tokenise_assembly( source );

    ASSERT_EQ(tokens.size(), 5);

    EXPECT_EQ(tokens[0].type, ASMToken::Type::OPERATOR); EXPECT_EQ(tokens[0].lexeme, "+");
    EXPECT_EQ(tokens[1].type, ASMToken::Type::OPERATOR); EXPECT_EQ(tokens[1].lexeme, "-");
    EXPECT_EQ(tokens[2].type, ASMToken::Type::OPERATOR); EXPECT_EQ(tokens[2].lexeme, "*");
    EXPECT_EQ(tokens[3].type, ASMToken::Type::OPERATOR); EXPECT_EQ(tokens[3].lexeme, "/");

    EXPECT_EQ(tokens[4].type, ASMToken::Type::END_OF_INPUT);
}

TEST(UnitTokeniser, all_registers_are_recognised)
{
	for (char c : std::string("0123456789ABCDEF")) {

		const ASMSource source { ASMLine { std::string("V") + c, 1 } };

		ASMTokens tokens = tokenise_assembly( source );

		EXPECT_EQ(tokens[0].type, ASMToken::Type::REGISTER );
		EXPECT_EQ(tokens[0].lexeme, std::string("V") + c );
	}
}

TEST(UnitTokeniser, lowercase_register_is_recognised)
{
	for (char c : std::string("0123456789ABCDEF")) {

		const ASMSource source { ASMLine { std::string("v") + c, 1 } };

		ASMTokens tokens = tokenise_assembly( source );

		EXPECT_EQ(tokens[0].type, ASMToken::Type::REGISTER );
		EXPECT_EQ(tokens[0].lexeme, std::string("v") + c );
	}
}

TEST(UnitTokeniser, identifiers_beginning_with_v_are_not_registers)
{
    for( const auto& str : {"VALUE", "VELOCITY", "VIDEO"} ) {

		const ASMSource source { ASMLine { str, 1 } };

		ASMTokens tokens = tokenise_assembly( source );

		EXPECT_EQ(tokens[0].type, ASMToken::Type::IDENTIFIER );
		EXPECT_EQ(tokens[0].lexeme, str );
	}
}