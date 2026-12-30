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

using namespace compiler;

TEST(UnitParser, empty_produces_nothing )
{
	const ChateTokens tokens {
		ChateToken{ ChateToken::Type::END_OF_INPUT, "", 0, 0 }
	};

	ChateASTree tree = parse_chate_tokens( tokens );

	ASSERT_EQ( tree.nodes.size(), 1 );
	ASSERT_TRUE( std::holds_alternative<ChateASTError>(tree.nodes[0].node) );

	EXPECT_EQ( std::get<ChateASTError>(tree.nodes[0].node).message, "Cannot match any table entry, type: END_OF_INPUT, and lexeme: " );
}

TEST(UnitParser, basic_program )
{
	const ChateTokens tokens {
		ChateToken{ ChateToken::Type::VOID, "void", 1, 1 },
		ChateToken{ ChateToken::Type::IDENTIFIER, "setup", 1, 6 },
		ChateToken{ ChateToken::Type::PAREN, "(", 1, 11 },
		ChateToken{ ChateToken::Type::PAREN, ")", 1, 12 },
		ChateToken{ ChateToken::Type::BRACE, "{", 2, 1 },
		ChateToken{ ChateToken::Type::BRACE, "}", 3, 1 },
		ChateToken{ ChateToken::Type::END_OF_INPUT, "", 0, 0 }
	};

	ChateASTree tree = parse_chate_tokens( tokens );

	ASSERT_EQ( tree.nodes.size(), 1 );

	const ChateASTNode& ASTNode = tree.nodes[0];
	EXPECT_EQ( ASTNode.column_no, 1 );
	EXPECT_EQ( ASTNode.line_no, 1 );

	ASSERT_TRUE( std::holds_alternative<ChateASTFunction>(ASTNode.node) );

	const ChateASTFunction& node = std::get<ChateASTFunction>(ASTNode.node);
	EXPECT_EQ( node.name, "setup" );
}

ChateASTNode make_error(const ChateASTree& tree)
{
    EXPECT_EQ(tree.nodes.size(), 1);
    EXPECT_TRUE(std::holds_alternative<ChateASTError>(tree.nodes[0].node));
    return tree.nodes[0];
}

ChateTokens basic_function_tokens()
{
    return {
        ChateToken{ ChateToken::Type::VOID, "void", 1, 1 },
        ChateToken{ ChateToken::Type::IDENTIFIER, "setup", 1, 6 },
        ChateToken{ ChateToken::Type::PAREN, "(", 1, 11 },
        ChateToken{ ChateToken::Type::PAREN, ")", 1, 12 },
        ChateToken{ ChateToken::Type::BRACE, "{", 2, 1 },
        ChateToken{ ChateToken::Type::BRACE, "}", 3, 1 },
        ChateToken{ ChateToken::Type::END_OF_INPUT, "", 0, 0 }
    };
}

TEST(UnitParser, empty_produces_one_error)
{
    using namespace compiler;

    const ChateTokens tokens {
        ChateToken{ ChateToken::Type::END_OF_INPUT, "", 0, 0 }
    };

    ChateASTree tree = parse_chate_tokens(tokens);

    ASSERT_EQ(tree.nodes.size(), 1);
    ASSERT_TRUE(std::holds_alternative<ChateASTError>(tree.nodes[0].node));
}

// TEST(UnitParser, basic_program)
// {
//     using namespace compiler;

//     const ChateTokens tokens = basic_function_tokens();

//     ChateASTree tree = parse_chate_tokens(tokens);

//     ASSERT_EQ(tree.nodes.size(), 1);

//     const ChateASTNode& ast_node = tree.nodes[0];

//     EXPECT_EQ(ast_node.column_no, 1);
//     EXPECT_EQ(ast_node.line_no, 1);

//     ASSERT_TRUE(std::holds_alternative<ChateASTFunction>(ast_node.node));

//     const ChateASTFunction& node = std::get<ChateASTFunction>(ast_node.node);
//     EXPECT_EQ(node.name, "setup");
// }

TEST(UnitParser, missing_closing_parenthesis_produces_error)
{
    using namespace compiler;

    ChateTokens tokens = basic_function_tokens();

    // Remove the closing parenthesis.
    tokens.erase(tokens.begin() + 3);

    ChateASTree tree = parse_chate_tokens(tokens);

    ASSERT_EQ(tree.nodes.size(), 1);
    ASSERT_TRUE(std::holds_alternative<ChateASTError>(tree.nodes[0].node));
}

TEST(UnitParser, missing_opening_brace_produces_error)
{
    using namespace compiler;

    ChateTokens tokens = basic_function_tokens();

    // Remove the opening brace.
    tokens.erase(tokens.begin() + 4);

    ChateASTree tree = parse_chate_tokens(tokens);

    ASSERT_EQ(tree.nodes.size(), 1);
    ASSERT_TRUE(std::holds_alternative<ChateASTError>(tree.nodes[0].node));
}

TEST(UnitParser, missing_closing_brace_produces_error)
{
    using namespace compiler;

    ChateTokens tokens = basic_function_tokens();

    // Remove the closing brace.
    tokens.erase(tokens.begin() + 5);

    ChateASTree tree = parse_chate_tokens(tokens);

    ASSERT_EQ(tree.nodes.size(), 1);
    ASSERT_TRUE(std::holds_alternative<ChateASTError>(tree.nodes[0].node));
}

TEST(UnitParser, unexpected_top_level_token_produces_error)
{
    using namespace compiler;

    const ChateTokens tokens {
        ChateToken{ ChateToken::Type::IDENTIFIER, "setup", 1, 1 },
        ChateToken{ ChateToken::Type::END_OF_INPUT, "", 0, 0 }
    };

    ChateASTree tree = parse_chate_tokens(tokens);

    ASSERT_EQ(tree.nodes.size(), 1);
    ASSERT_TRUE(std::holds_alternative<ChateASTError>(tree.nodes[0].node));
}

TEST(UnitParser, unexpected_token_after_function_produces_error)
{
    using namespace compiler;

    ChateTokens tokens = basic_function_tokens();

    // Insert an unexpected identifier after the function body.
    tokens.insert(
        tokens.end() - 1,
        ChateToken{ ChateToken::Type::IDENTIFIER, "unexpected", 4, 1 }
    );

    ChateASTree tree = parse_chate_tokens(tokens);

    ASSERT_EQ(tree.nodes.size(), 2);
    ASSERT_TRUE(std::holds_alternative<ChateASTError>(tree.nodes[1].node));
}
