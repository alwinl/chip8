/*
 * int_parser.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

using namespace compiler;

TEST(IntParser, basic_program)
{
	std::string input =
R"(
void setup()
{
}
)";

	std::stringstream iss( input );

	const ChateSource source = load_chate_source( iss );
	const ChateTokens tokens = tokenise_chate_source( source );
	const ChateASTree ast    = parse_chate_tokens( tokens );

	ASSERT_EQ( ast.nodes.size(), 1 );

	const ChateASTNode& ASTNode = ast.nodes[0];
	EXPECT_EQ( ASTNode.column_no, 1 );
	EXPECT_EQ( ASTNode.line_no, 2 );

	ASSERT_TRUE( std::holds_alternative<ChateASTFunction>(ASTNode.node) );

	const ChateASTFunction& node = std::get<ChateASTFunction>(ASTNode.node);
	EXPECT_EQ( node.name, "setup" );
}

TEST(IntParser, program_with_loop_function)
{
	std::string input =
R"(
void setup()
{
}

void loop()
{
}
)";

	std::stringstream iss( input );

	const ChateSource source = load_chate_source( iss );
	const ChateTokens tokens = tokenise_chate_source( source );
	const ChateASTree ast    = parse_chate_tokens( tokens );

	ASSERT_EQ( ast.nodes.size(), 2 );

	const ChateASTNode& SetupNode = ast.nodes[0];
	EXPECT_EQ( SetupNode.column_no, 1 );
	EXPECT_EQ( SetupNode.line_no, 2 );

	ASSERT_TRUE( std::holds_alternative<ChateASTFunction>(SetupNode.node) );

	const ChateASTFunction& node = std::get<ChateASTFunction>(SetupNode.node);
	EXPECT_EQ( node.name, "setup" );

	const ChateASTNode& LoopNode = ast.nodes[1];
	EXPECT_EQ( LoopNode.column_no, 1 );
	EXPECT_EQ( LoopNode.line_no, 6 );

	ASSERT_TRUE( std::holds_alternative<ChateASTFunction>(LoopNode.node) );

	const ChateASTFunction& node2 = std::get<ChateASTFunction>(LoopNode.node);
	EXPECT_EQ( node2.name, "loop" );
}

TEST(IntParser, empty_program)
{
	std::string input = R"()";

	std::stringstream iss( input );

	const ChateSource source = load_chate_source( iss );
	const ChateTokens tokens = tokenise_chate_source( source );
	const ChateASTree ast    = parse_chate_tokens( tokens );

	ASSERT_EQ( ast.nodes.size(), 1 );
	ASSERT_TRUE( std::holds_alternative<ChateASTError>(ast.nodes[0].node) );

	EXPECT_EQ( std::get<ChateASTError>(ast.nodes[0].node).message, "Cannot match any table entry, type: END_OF_INPUT, and lexeme: " );
}

TEST(IntParser, program_with_three_functions)
{
	std::string input =
R"(
void setup()
{
}

void loop()
{
}

void draw()
{
}
)";

	std::stringstream iss( input );

	const ChateSource source = load_chate_source( iss );
	const ChateTokens tokens = tokenise_chate_source( source );
	const ChateASTree ast    = parse_chate_tokens( tokens );

	ASSERT_EQ( ast.nodes.size(), 3 );

	const ChateASTNode& SetupNode = ast.nodes[0];
	EXPECT_EQ( SetupNode.column_no, 1 );
	EXPECT_EQ( SetupNode.line_no, 2 );

	ASSERT_TRUE( std::holds_alternative<ChateASTFunction>(SetupNode.node) );

	const ChateASTFunction& node = std::get<ChateASTFunction>(SetupNode.node);
	EXPECT_EQ( node.name, "setup" );

	const ChateASTNode& LoopNode = ast.nodes[1];
	EXPECT_EQ( LoopNode.column_no, 1 );
	EXPECT_EQ( LoopNode.line_no, 6 );

	ASSERT_TRUE( std::holds_alternative<ChateASTFunction>(LoopNode.node) );

	const ChateASTFunction& node2 = std::get<ChateASTFunction>(LoopNode.node);
	EXPECT_EQ( node2.name, "loop" );

	const ChateASTNode& DrawNode = ast.nodes[2];
	EXPECT_EQ( DrawNode.column_no, 1 );
	EXPECT_EQ( DrawNode.line_no, 10 );

	ASSERT_TRUE( std::holds_alternative<ChateASTFunction>(DrawNode.node) );

	const ChateASTFunction& node3 = std::get<ChateASTFunction>(DrawNode.node);
	EXPECT_EQ( node3.name, "draw" );
}

TEST(IntParser, ignores_comments_but_preserves_positions)
{
	std::string input =
R"(
// this is a comment
   void setup()	// Another comment
// Comment between signature and body
{
	// Comment inside body
}
)";

	std::stringstream iss( input );

	const ChateSource source = load_chate_source( iss );
	const ChateTokens tokens = tokenise_chate_source( source );
	const ChateASTree ast    = parse_chate_tokens( tokens );

	ASSERT_EQ( ast.nodes.size(), 1 );

	const ChateASTNode& ASTNode = ast.nodes[0];
	EXPECT_EQ( ASTNode.column_no, 4 );
	EXPECT_EQ( ASTNode.line_no, 3 );

	ASSERT_TRUE( std::holds_alternative<ChateASTFunction>(ASTNode.node) );

	const ChateASTFunction& node = std::get<ChateASTFunction>(ASTNode.node);
	EXPECT_EQ( node.name, "setup" );
}
