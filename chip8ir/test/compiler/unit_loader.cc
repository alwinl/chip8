/*
 * unit_loader.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include <istream>

#include <compiler/chate.h>

TEST( UnitLoader, empy_stream_produces_nothing )
{
	using namespace compiler;

	std::string input("");
	std::istringstream iss(input);

	ChateSource actual = load_chate_source( iss );

	EXPECT_EQ( actual.size(), 0 );
}

TEST( UnitLoader, empy_lines_are_ignored )
{
	using namespace compiler;

	std::string input("\n\n\n");
	std::istringstream iss(input);

	ChateSource actual = load_chate_source( iss );

	EXPECT_EQ( actual.size(), 0 );
}

TEST( UnitLoader, lines_with_whitespace_pass_through )
{
	using namespace compiler;

	std::string input("\n   \n\t\n");
	std::istringstream iss(input);

	ChateSource actual = load_chate_source( iss );

	ASSERT_EQ( actual.size(), 2 );

	EXPECT_EQ( actual[0].text, "   ");
	EXPECT_EQ( actual[1].text, "\t");
}

TEST( UnitLoader, lines_are_preserved )
{
    using namespace compiler;

    std::istringstream iss("first line\nsecond line\nthird line");

    ChateSource actual = load_chate_source(iss);

    ASSERT_EQ(actual.size(), 3);

    EXPECT_EQ(actual[0].text, "first line");
    EXPECT_EQ(actual[1].text, "second line");
    EXPECT_EQ(actual[2].text, "third line");
}

TEST( UnitLoader, empty_lines_between_content_are_ignored )
{
    using namespace compiler;

    std::istringstream iss("first\n\nsecond\n\nthird");

    ChateSource actual = load_chate_source(iss);

    ASSERT_EQ(actual.size(), 3);

    EXPECT_EQ(actual[0].text, "first");
    EXPECT_EQ(actual[1].text, "second");
    EXPECT_EQ(actual[2].text, "third");
}

TEST( UnitLoader, original_line_numbers_are_preserved )
{
    using namespace compiler;

    std::istringstream iss("first\n\nthird\n");

    ChateSource actual = load_chate_source(iss);

    ASSERT_EQ(actual.size(), 2);

    EXPECT_EQ(actual[0].line_no, 1);
    EXPECT_EQ(actual[1].line_no, 3);
}

TEST( UnitLoader, trailing_newline_does_not_produce_extra_line )
{
    using namespace compiler;

    std::istringstream iss("first\nsecond\n");

    ChateSource actual = load_chate_source(iss);

    ASSERT_EQ(actual.size(), 2);
}

TEST( UnitLoader, trailing_empty_lines_are_ignored )
{
    using namespace compiler;

    std::istringstream iss("first\n\n\n");

    ChateSource actual = load_chate_source(iss);

    ASSERT_EQ(actual.size(), 1);

    EXPECT_EQ(actual[0].text, "first");
}
