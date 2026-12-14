/*
 * int_ir_generator.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include <assembler/loader.h>
#include <assembler/tokeniser.h>
#include <assembler/parser.h>

#include "assembler/ir_generator.h"
#include "assembler/ast.h"
#include "assembler/symbols.h"
#include "ir/chip8ir.h"

namespace
{
	ASTProgram ast_builder( const std::string& input )
	{
		std::stringstream is( input );

		return parse_tokens(
				tokenise_assembly(
					load_assembly_source( is )
				)
			);
	}
}	// namespace

TEST(IntIRGenerator, EmptyProgram)
{
    const ASTProgram program;
    const ASMSymbols symbols;

    const IRProgram ir = generate_ir(program, symbols);

    EXPECT_EQ(ir.origin, 0x200);
    EXPECT_TRUE(ir.elements.empty());
}

TEST(IntIRGenerator, InstructionEmittedAtInitialAddress)
{
    const ASMSymbols symbols;
	ASTProgram program = ast_builder(
R"(
	CLS
)" );

    const IRProgram ir = generate_ir(program, symbols);

    ASSERT_EQ(ir.elements.size(), 1);

    const auto* generated = std::get_if<IRInstruction>(&ir.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->address, 0x200);
}

TEST(IntIRGenerator, InstructionsAdvanceAddressByTwo)
{
    const ASMSymbols symbols;
	ASTProgram program = ast_builder(
R"(
	CLS
	RET
)" );

    const IRProgram ir = generate_ir(program, symbols);

    ASSERT_EQ(ir.elements.size(), 2);

    const auto* first = std::get_if<IRInstruction>(&ir.elements[0]);
    const auto* second = std::get_if<IRInstruction>(&ir.elements[1]);

    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);

    EXPECT_EQ(first->address, 0x200);
    EXPECT_EQ(second->address, 0x202);
}

TEST(IntIRGenerator, DataBlockEmitsBytes)
{
    const ASMSymbols symbols;
	ASTProgram program = ast_builder(
R"(
	DB 0x12, 0x34, 0x56
)" );

    const IRProgram ir = generate_ir(program, symbols);

    ASSERT_EQ(ir.elements.size(), 1);

    const auto* generated = std::get_if<IRDataBlock>(&ir.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->address, 0x200);
    EXPECT_EQ(generated->bytes, (std::vector<uint8_t>{ 0x12, 0x34, 0x56 }));
}

TEST(IntIRGenerator, DataBlockAdvancesAddressByByteCount)
{
    const ASMSymbols symbols;
	ASTProgram program = ast_builder(
R"(
	DB 0x12, 0x34, 0x56
	CLS
)" );

    const IRProgram ir = generate_ir(program, symbols);

    ASSERT_EQ(ir.elements.size(), 2);

    const auto* data = std::get_if<IRDataBlock>(&ir.elements[0]);
    const auto* instruction_ir = std::get_if<IRInstruction>(&ir.elements[1]);

    ASSERT_NE(data, nullptr);
    ASSERT_NE(instruction_ir, nullptr);

    EXPECT_EQ(data->address, 0x200);
    EXPECT_EQ(instruction_ir->address, 0x203);
}

TEST(IntIRGenerator, OrgChangesCurrentAddress)
{
    const ASMSymbols symbols;
	ASTProgram program = ast_builder(
R"(
	.ORG 0x300
	CLS
)" );

    const IRProgram ir = generate_ir(program, symbols);

    ASSERT_EQ(ir.elements.size(), 1);

    const auto* generated = std::get_if<IRInstruction>(&ir.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->address, 0x300);
}

TEST(IntIRGenerator, EquDoesNotEmitIRElement)
{
    const ASMSymbols symbols;
	ASTProgram program = ast_builder(
R"(
	VALUE EQU 0x42
	CLS
)" );

    const IRProgram ir = generate_ir(program, symbols);

    ASSERT_EQ(ir.elements.size(), 1);

    const auto* generated = std::get_if<IRInstruction>(&ir.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->address, 0x200);
}

TEST(IntIRGenerator, EmptyElementDoesNotEmitIRElement)
{
    const ASMSymbols symbols;
	ASTProgram program = ast_builder(
R"(
	START:
		CLS
)" );

    ASSERT_EQ(program.size(), 2);
    // ASTProgram program;
    // program.emplace_back( element(ASTEmpty{}) );
    // program.emplace_back( element(instruction("CLS")) );

    // const AssemblerSymbols symbols;

    const IRProgram ir = generate_ir(program, symbols);

    ASSERT_EQ(ir.elements.size(), 1);

    const auto* generated = std::get_if<IRInstruction>(&ir.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->address, 0x200);
}

TEST(IntIRGenerator, DotDbDirectiveIsRecognised)
{
    const ASMSymbols symbols;
	ASTProgram program = ast_builder(
R"(
	.DB 0xAB
)" );

    const IRProgram ir = generate_ir(program, symbols);

    ASSERT_EQ(ir.elements.size(), 1);

    const auto* generated = std::get_if<IRDataBlock>(&ir.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->bytes, (std::vector<uint8_t>{ 0xAB }));
}

TEST(IntIRGenerator, DotOrgDirectiveIsRecognised)
{
    const ASMSymbols symbols;
	ASTProgram program = ast_builder(
R"(
	.ORG 0x400
	CLS
)" );

    const IRProgram ir = generate_ir(program, symbols);

    ASSERT_EQ(ir.elements.size(), 1);

    const auto* generated = std::get_if<IRInstruction>(&ir.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->address, 0x400);
}
