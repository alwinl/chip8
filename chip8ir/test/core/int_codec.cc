/*
 * int_codec.cc Copyright 2027 Alwin Leerling dna.leerling@gmail.com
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

#include "core/chip8instruction.h"
#include "core/program_image.h"
#include "core/image_codec.h"

TEST(IntCodec, EncoderDecoderRoundtrip)
{
	const std::vector<Instruction> cases = {
		Instruction::make_clear(),
		Instruction::make_return(),
		Instruction::make_jump(Addr{0x123}),
		Instruction::make_ld(Reg{2}, Imm{0xAA}),
		Instruction::make_add(Reg{2}, Reg{7}),
		Instruction::make_drw(Reg{1}, Reg{2}, Nibble{5}),
		Instruction::make_skip_if_key(Reg{4}),
		Instruction::make_save_regs(Reg{8}),
	};

	for( const auto& instr : cases )
	{
		ProgramImage prog_image;
		prog_image.elements.emplace_back( CodeElement{ 0x200, instr });

		ProgramImage actual = decode( encode( prog_image ) );

		ASSERT_EQ( actual.elements.size(), 1 );
		ASSERT_TRUE( std::holds_alternative<CodeElement>(actual.elements[0]) );

		EXPECT_EQ( std::get<CodeElement>(actual.elements[0]).address, 0x200 );
		EXPECT_EQ( std::get<CodeElement>(actual.elements[0]).instruction, instr );
	}
}

TEST(IntCodec, EncoderDecoderRoundtripMultiStatement)
{
	ProgramImage prog_image;

	prog_image.entry_point = 0x200;
	prog_image.program_name = "test_program";

	prog_image.elements.emplace_back( CodeElement{ 0x200, Instruction::make_clear() } );
	prog_image.elements.emplace_back( CodeElement{ 0x202, Instruction::make_jump(Addr{0x208}) } );
	prog_image.elements.emplace_back( DataElement{ 0x204, { 0x01, 0x02, 0x03, 0x04 } } );
	prog_image.elements.emplace_back( CodeElement{ 0x208, Instruction::make_ld(Reg{2}, Imm{0xAA}) } );
	prog_image.elements.emplace_back( CodeElement{ 0x20A, Instruction::make_add(Reg{2}, Reg{7}) });
	prog_image.elements.emplace_back( CodeElement{ 0x20C, Instruction::make_drw(Reg{1}, Reg{2}, Nibble{5})});
	prog_image.elements.emplace_back( CodeElement{ 0x20E, Instruction::make_skip_if_key(Reg{4})});
	prog_image.elements.emplace_back( CodeElement{ 0x210, Instruction::make_save_regs(Reg{8})});

	prog_image.symbols.define_label( "LABEL0", 0x208 );

	EXPECT_EQ( prog_image, decode( encode( prog_image ) ) );
}