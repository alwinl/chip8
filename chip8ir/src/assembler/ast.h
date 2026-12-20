/*
 * asm_ast.h Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include <vector>
#include <variant>
#include <optional>
#include <string>
#include <memory>
#include <cstdint>

class ASTExpression;

struct ASTIdentifierExpr
{
    std::string text;
};

struct ASTNumberExpr
{
    uint32_t value;
};

struct ASTRegisterExpr
{
    uint32_t value;
};

struct ASTBinaryExpr
{
	char op;                       // '+', '-', '*', '/'
    std::unique_ptr<ASTExpression> lhs;
    std::unique_ptr<ASTExpression> rhs;
};

using ASTExpressionType = std::variant< std::monostate, ASTNumberExpr, ASTIdentifierExpr, ASTRegisterExpr, ASTBinaryExpr >;

struct ASTExpression
{
	ASTExpressionType expression {};
	std::size_t column;
};

using ASTExpressions = std::vector<ASTExpression>;

struct ASTInstruction
{
	std::string mnemonic;
	std::size_t column;
    ASTExpressions operands;
};

struct ASTDirective
{
    std::string name;
	std::size_t column;
    ASTExpressions args;
};

struct ASTEqu
{
	std::string name;
	std::size_t column;
	ASTExpression value;
};

using ASTElementKind = std::variant< std::monostate, ASTInstruction, ASTDirective, ASTEqu >;

struct ASTLabel
{
	std::string name;
	std::size_t column;
};

struct ASTElement
{
	std::size_t line;
    std::optional<ASTLabel> label;
    ASTElementKind body {};
};

using ASTProgram = std::vector<ASTElement>;
