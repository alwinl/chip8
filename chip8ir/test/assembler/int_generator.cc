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

#include "assembler/generator.h"
#include "assembler/ast.h"
#include "assembler/symbols.h"

#include "core/program_image.h"

namespace
{
	// ASTProgram ast_builder( const std::string& input )
	// {
	// 	std::stringstream is( input );

	// 	return parse_tokens(
	// 			tokenise_assembly(
	// 				load_assembly_source( is )
	// 			)
	// 		);
	// }

	ProgramImage program_builder( const std::string& input )
	{
		std::stringstream is( input );

		return generate_program(
				parse_tokens(
					tokenise_assembly(
						load_assembly_source( is )
					)
				),
				ASMSymbols{}
			);
	}
}	// namespace

TEST(IntGenerator, EmptyProgram)
{
    const ProgramImage program = program_builder( "" );

    EXPECT_TRUE(program.elements.empty());
}

TEST(IntGenerator, InstructionEmittedAtInitialAddress)
{
	const ProgramImage program = program_builder(
R"(
	CLS
)" );

    ASSERT_EQ(program.elements.size(), 1);

    const auto* generated = std::get_if<CodeElement>(&program.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->address, 0x200);
}

TEST(IntGenerator, InstructionsAdvanceAddressByTwo)
{
	const ProgramImage program = program_builder(
R"(
	CLS
	RET
)" );

    ASSERT_EQ(program.elements.size(), 2);

    const auto* first = std::get_if<CodeElement>(&program.elements[0]);
    const auto* second = std::get_if<CodeElement>(&program.elements[1]);

    ASSERT_NE(first, nullptr);
    ASSERT_NE(second, nullptr);

    EXPECT_EQ(first->address, 0x200);
    EXPECT_EQ(second->address, 0x202);
}

TEST(IntGenerator, DataBlockEmitsBytes)
{
	const ProgramImage program = program_builder(
R"(
	DB 0x12, 0x34, 0x56
)" );

    ASSERT_EQ(program.elements.size(), 1);

    const auto* generated = std::get_if<DataElement>(&program.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->address, 0x200);
    EXPECT_EQ(generated->bytes, (std::vector<uint8_t>{ 0x12, 0x34, 0x56 }));
}

TEST(IntGenerator, DataBlockAdvancesAddressByByteCount)
{
	const ProgramImage program = program_builder(
R"(
	DB 0x12, 0x34, 0x56
	CLS
)" );

    ASSERT_EQ(program.elements.size(), 2);

    const auto* data = std::get_if<DataElement>(&program.elements[0]);
    const auto* instruction_ir = std::get_if<CodeElement>(&program.elements[1]);

    ASSERT_NE(data, nullptr);
    ASSERT_NE(instruction_ir, nullptr);

    EXPECT_EQ(data->address, 0x200);
    EXPECT_EQ(instruction_ir->address, 0x203);
}

TEST(IntGenerator, OrgChangesCurrentAddress)
{
	const ProgramImage program = program_builder(
R"(
	.ORG 0x300
	CLS
)" );

    ASSERT_EQ(program.elements.size(), 1);

    const auto* generated = std::get_if<CodeElement>(&program.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->address, 0x300);
}

TEST(IntGenerator, EquDoesNotEmitIRElement)
{
	const ProgramImage program = program_builder(
R"(
	VALUE EQU 0x42
	CLS
)" );

    ASSERT_EQ(program.elements.size(), 1);

    const auto* generated = std::get_if<CodeElement>(&program.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->address, 0x200);
}

TEST(IntGenerator, EmptyElementDoesNotEmitIRElement)
{
	const ProgramImage program = program_builder(
R"(
	START:
		CLS
)" );

    ASSERT_EQ(program.elements.size(), 1);

    const auto* generated = std::get_if<CodeElement>(&program.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->address, 0x200);
}

TEST(IntGenerator, DotDbDirectiveIsRecognised)
{
	const ProgramImage program = program_builder(
R"(
	.DB 0xAB
)" );

    ASSERT_EQ(program.elements.size(), 1);

    const auto* generated = std::get_if<DataElement>(&program.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->bytes, (std::vector<uint8_t>{ 0xAB }));
}

TEST(IntGenerator, DotOrgDirectiveIsRecognised)
{
	const ProgramImage program = program_builder(
R"(
	.ORG 0x400
	CLS
)" );

    ASSERT_EQ(program.elements.size(), 1);

    const auto* generated = std::get_if<CodeElement>(&program.elements[0]);
    ASSERT_NE(generated, nullptr);

    EXPECT_EQ(generated->address, 0x400);
}
