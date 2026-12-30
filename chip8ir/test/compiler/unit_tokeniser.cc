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

#include <compiler/chate.h>

TEST( UnitTokeniser, empty_source_makes_eof_token )
{
	using namespace compiler;

	ChateSource empty{};

	ChateTokens actual = tokenise_chate_source( empty );

	ASSERT_EQ( actual.size(), 1 );
	EXPECT_EQ( actual[0].type, ChateToken::Type::END_OF_INPUT );
}

TEST( UnitTokeniser, filters_out_whitespace )
{
	using namespace compiler;

	ChateSource whitespace {
		{ ChateLine{ "    ", 1} },
		{ ChateLine{ "\t   \t ", 1} },
	};

	ChateTokens actual = tokenise_chate_source( whitespace );

	ASSERT_EQ( actual.size(), 1 );
	EXPECT_EQ( actual[0].type, ChateToken::Type::END_OF_INPUT );
}

TEST( UnitTokeniser, unrecognised_character_produces_invalid_token )
{
    using namespace compiler;

    ChateSource source {
        { "?", 1 }
    };

    ChateTokens actual = tokenise_chate_source(source);

    ASSERT_EQ(actual.size(), 2);

    EXPECT_EQ(actual[0].type, ChateToken::Type::INVALID);
    EXPECT_EQ(actual[0].lexeme, "?");
    EXPECT_EQ(actual[1].type, ChateToken::Type::END_OF_INPUT);
}

TEST( UnitTokeniser, multiple_unrecognised_characters_produce_multiple_invalid_tokens )
{
    using namespace compiler;

    ChateSource source {
        { "???", 1 }
    };

    ChateTokens actual = tokenise_chate_source(source);

    ASSERT_EQ(actual.size(), 4);

    EXPECT_EQ(actual[0].type, ChateToken::Type::INVALID);
    EXPECT_EQ(actual[1].type, ChateToken::Type::INVALID);
    EXPECT_EQ(actual[2].type, ChateToken::Type::INVALID);
    EXPECT_EQ(actual[3].type, ChateToken::Type::END_OF_INPUT);
}

TEST( UnitTokeniser, whitespace_between_invalid_characters_is_ignored )
{
    using namespace compiler;

    ChateSource source {
        { "? ? ?", 1 }
    };

    ChateTokens actual = tokenise_chate_source(source);

    ASSERT_EQ(actual.size(), 4);

    EXPECT_EQ(actual[0].lexeme, "?");
    EXPECT_EQ(actual[1].lexeme, "?");
    EXPECT_EQ(actual[2].lexeme, "?");
    EXPECT_EQ(actual[3].type, ChateToken::Type::END_OF_INPUT);
}

TEST( UnitTokeniser, invalid_token_records_source_location )
{
    using namespace compiler;

    ChateSource source {
        { "  ?", 7 }
    };

    ChateTokens actual = tokenise_chate_source(source);

    ASSERT_EQ(actual.size(), 2);

    EXPECT_EQ(actual[0].line_no, 7);
    EXPECT_EQ(actual[0].column_no, 3);
}

TEST( UnitTokeniser, produces_void_token )
{
    using namespace compiler;

    ChateSource source {
        { "void", 1 }
    };

    ChateTokens actual = tokenise_chate_source(source);

    ASSERT_EQ(actual.size(), 2);

    EXPECT_EQ(actual[0].type, ChateToken::Type::VOID);
    EXPECT_EQ(actual[1].type, ChateToken::Type::END_OF_INPUT);
}

TEST( UnitTokeniser, produces_identifier_token )
{
    using namespace compiler;

    ChateSource source {
        { "setup", 1 }
    };

    ChateTokens actual = tokenise_chate_source(source);

    ASSERT_EQ(actual.size(), 2);

    EXPECT_EQ(actual[0].type, ChateToken::Type::IDENTIFIER);
	EXPECT_EQ(actual[0].lexeme, "setup" );
    EXPECT_EQ(actual[1].type, ChateToken::Type::END_OF_INPUT);
}

TEST( UnitTokeniser, ignores_comment_lines )
{
    using namespace compiler;

    ChateSource source {
        { "// this is a comment", 1 }
    };

    ChateTokens actual = tokenise_chate_source(source);

    ASSERT_EQ(actual.size(), 1);
    EXPECT_EQ(actual[0].type, ChateToken::Type::END_OF_INPUT);
}

TEST( UnitTokeniser, ignores_comments_after_whitespace )
{
    using namespace compiler;

    ChateSource source {
        { "    // this is a comment", 1 }
    };

    ChateTokens actual = tokenise_chate_source(source);

    ASSERT_EQ(actual.size(), 1);
    EXPECT_EQ(actual[0].type, ChateToken::Type::END_OF_INPUT);
}

TEST( UnitTokeniser, ignores_comments_after_program_text )
{
    using namespace compiler;

    ChateSource source {
        { "setup// this is a comment", 1 }
    };

    ChateTokens actual = tokenise_chate_source(source);

    ASSERT_EQ(actual.size(), 2);
    EXPECT_EQ(actual[0].type, ChateToken::Type::IDENTIFIER);
	EXPECT_EQ(actual[0].lexeme, "setup" );
    EXPECT_EQ(actual[1].type, ChateToken::Type::END_OF_INPUT);
}
