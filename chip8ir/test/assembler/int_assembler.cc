/*
 * asm_integration_test.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "assembler/assembler.h"
#include "assembler/loader.h"

IRProgramImage bundle_builder(const std::string& text)
{
	std::istringstream is(text);
	return assembler::build_ir(is, "test_program" );
}

TEST(IntAssembler, SimpleProgram)
{
	auto [name, origin, elements, _] = bundle_builder(
R"(
	.ORG 0x200
	CLS
	JP 0x208
	.DB 1,2,3,4
	LD V2, 0xAA
)"
	);

    ASSERT_EQ(elements.size(), 4);

    EXPECT_EQ(std::get<IRCodeBlock>(elements[0]).address, 0x200);
    EXPECT_EQ(std::get<IRCodeBlock>(elements[1]).address, 0x202);
    EXPECT_EQ(std::get<IRDataBlock>(elements[2]).address, 0x204);
    EXPECT_EQ(std::get<IRCodeBlock>(elements[3]).address, 0x208);
}

TEST(IntAssembler, LabelResolution)
{
	auto [name, origin, elements, _] = bundle_builder(
R"(
start:
	JP target
	CLS
target:
	RET
)"
	);

    const auto& jump = std::get<IRCodeBlock>(elements[0]);

    auto operands = jump.instruction.operands();

    ASSERT_EQ(operands.size(), 1);
    EXPECT_EQ(std::get<Addr>(operands[0]).get_value(), 0x204);
}

TEST(IntAssembler, ExpressionEvaluation)
{
	auto [name, origin, elements, _] = bundle_builder(
R"(
	value EQU 10
	LD V1, value + 5
)"
	);

	const auto& inst = std::get<IRCodeBlock>(elements[0]);

    auto operands = inst.instruction.operands();

    EXPECT_EQ(std::get<Imm>(operands[1]).get_value(), 15);
}

TEST(IntAssembler, register_can_be_referenced)
{
	auto [name, origin, elements, symbols] = bundle_builder(
R"(
	PLAYER_X EQU V0

	LD PLAYER_X, 10
)"
	);

    ASSERT_EQ(elements.size(), 1);

	const auto& inst = std::get<IRCodeBlock>(elements[0]);

    auto operands = inst.instruction.operands();

    EXPECT_EQ( std::get<Reg>(operands[0]).get_index(), 0) ;

}

TEST(IntAssembler, multiple_referenced_registers)
{
	auto [name, origin, elements, symbols] = bundle_builder(
R"(
	PLAYER_X EQU V0
	PLAYER_Y EQU VF
	SPRITE_HEIGHT EQU 10

	DRW PLAYER_X, PLAYER_Y, SPRITE_HEIGHT
)"
	);

    ASSERT_EQ(elements.size(), 1);

	const auto& inst = std::get<IRCodeBlock>(elements[0]);

    auto operands = inst.instruction.operands();

    EXPECT_EQ( std::get<Reg>(operands[0]).get_index(), 0) ;
    EXPECT_EQ( std::get<Reg>(operands[1]).get_index(), 15) ;
    EXPECT_EQ( std::get<Nibble>(operands[2]).get_value(), 10) ;
}

TEST(IntAssembler, cascading_register_references_are_valid)
{
	auto [name, origin, elements, symbols] = bundle_builder(
R"(
	REG EQU V0
	PLAYER_X EQU REG

	LD PLAYER_X, 10
)"
	);

    ASSERT_EQ(elements.size(), 1);

	const auto& inst = std::get<IRCodeBlock>(elements[0]);

    auto operands = inst.instruction.operands();

    EXPECT_EQ( std::get<Reg>(operands[0]).get_index(), 0) ;
}

TEST(IntAssembler, wrong_register_definition_should_fail)
{
	EXPECT_THROW (
		bundle_builder(
R"(
	PLAYER_X EQU 0

	ADD PLAYER_X, 5
)"
		), std::runtime_error);
}

TEST(IntAssembler, out_of_range_register_definition_should_fail)
{
	EXPECT_THROW (
		bundle_builder(
R"(
	PLAYER_X EQU VG

	ADD PLAYER_X, 5
)"
		), std::runtime_error);
}

TEST(IntAssembler, arithmatic_on_register_should_fail)
{
	EXPECT_THROW (
		bundle_builder(
R"(
	PLAYER_X EQU V1

	TEMP EQU PLAYER_X + 5
)"
		), std::runtime_error);
}

TEST(IntAssembler, SE_RegisterVsImmediate)
{
	auto [name, origin, elements, _] = bundle_builder(
R"(
	SE V1, V2
	SE V1, 10
)"
	);

	EXPECT_EQ(std::get<IRCodeBlock>(elements[0]).instruction.opcode(), Opcode::SE_REG);
    EXPECT_EQ(std::get<IRCodeBlock>(elements[1]).instruction.opcode(), Opcode::SE_IMM);
}

TEST(IntAssembler, JumpIndexedVsDirect)
{
	auto [name, origin, elements, _] = bundle_builder(
R"(
	JP V0, 0x300
	JP 0x400
)"
	);

	EXPECT_EQ(std::get<IRCodeBlock>(elements[0]).instruction.opcode(), Opcode::JP_V0);
    EXPECT_EQ(std::get<IRCodeBlock>(elements[1]).instruction.opcode(), Opcode::JP);
}

TEST(IntAssembler, OrgDirective)
{
	auto [name, origin, elements, _] = bundle_builder(
R"(
	.ORG 0x300
	CLS
)"
	);

    EXPECT_EQ(std::get<IRCodeBlock>(elements[0]).address, 0x300);
}

TEST(IntAssembler, DataDirective)
{
	auto [name, origin, elements, _] = bundle_builder(
R"(
	.DB 1,2,3,4
)"
	);

    const auto& data = std::get<IRDataBlock>(elements[0]);

    ASSERT_EQ(data.bytes.size(), 4);
    EXPECT_EQ(data.bytes[0], 1);
    EXPECT_EQ(data.bytes[3], 4);
}

TEST(IntAssembler, CommentsAndWhitespace)
{
	auto [name, origin, elements, _] = bundle_builder(
R"(
	; full line comment
	CLS ; inline comment
	; another comment
)"
	);

    ASSERT_EQ(elements.size(), 1);
}

TEST(IntAssembler, ForwardJumpResolvesLabel)
{
	auto [name, origin, elements, _] = bundle_builder(
R"(
        JP target
        LD V1, 0x10
target: ADD V1, 0x02
)"
	);

    ASSERT_EQ(elements.size(), 3);

	const Instruction expected = Instruction::make_jump( Addr{0x204} );

    const auto& actual = std::get<IRCodeBlock>(elements[0]);
    EXPECT_EQ( actual.instruction, expected );
}
