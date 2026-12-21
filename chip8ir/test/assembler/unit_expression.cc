/*
 * expression_test.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "assembler/ast.h"
#include "assembler/symbols.h"
#include "assembler/expression.h"

TEST(UnitExpression, Literal)
{
    const ASMSymbols symbols;

    const ASTExpression expr{ ASTNumberExpr{42}, 0 };

    EXPECT_EQ(std::get<NumberSymbol>(evaluate_expression(expr, symbols)).value, 42);
}

TEST(UnitExpression, Identifier)
{
    ASMSymbols symbols;
    symbols.define_constant("FOO", NumberSymbol{123});

    const ASTExpression expr{ ASTIdentifierExpr{"FOO"}, 0 };

    EXPECT_EQ(std::get<NumberSymbol>(evaluate_expression(expr, symbols)).value, 123);
}

TEST(UnitExpression, BinaryAdd)
{
    const ASMSymbols symbols;

    ASTExpression lhs{ ASTNumberExpr{10}, 0 };
    ASTExpression rhs{ ASTNumberExpr{5}, 0 };

    ASTBinaryExpr bin{
        '+',
        std::make_unique<ASTExpression>(std::move(lhs)),
        std::make_unique<ASTExpression>(std::move(rhs))
    };

    const ASTExpression expr{ std::move(bin), 0 };

    EXPECT_EQ(std::get<NumberSymbol>(evaluate_expression(expr, symbols)).value, 15);
}

TEST(UnitExpression, DivisionByZero)
{
    const ASMSymbols symbols;

    ASTExpression lhs{ ASTNumberExpr{10}, 0 };
    ASTExpression rhs{ ASTNumberExpr{0}, 0 };

    ASTBinaryExpr bin{
        '/',
        std::make_unique<ASTExpression>(std::move(lhs)),
        std::make_unique<ASTExpression>(std::move(rhs))
    };

    const ASTExpression expr{ std::move(bin), 0 };

    EXPECT_THROW( evaluate_expression(expr, symbols), std::runtime_error );
}