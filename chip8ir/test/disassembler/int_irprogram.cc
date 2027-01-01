/*
 * integration_test.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "core/program_image.h"
#include "serialisers/emitters.h"

#include "disassembler/translator.h"

#include "disassembler/disassembler.h"
#include "../vectorstream.h"

TEST(IntIRProgram, EncoderDecoderRoundtrip)
{
	auto make_word = [](const std::vector<uint8_t>& img, std::size_t offset = 0) -> uint16_t
	{
		return (static_cast<uint16_t>(img[offset]) << 8) |  static_cast<uint16_t>(img[offset + 1]);
	};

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

	for (const auto& instr : cases)
	{
		ProgramImage bundle;
		bundle.elements.emplace_back( CodeElement{ 0x200, instr });

		std::vector<uint8_t> image;

		ovectorstream image_stream( image );

		emit_binary( image_stream, bundle );

		ASSERT_EQ(image.size(), 2);

        const uint16_t opcode = make_word(image);

        auto result = translate(0x200, opcode);

        ASSERT_TRUE(result.valid);
        EXPECT_EQ(result.instruction, instr);
	}
}

TEST(IntIRProgram, EncoderDecoderRoundtripMultiStatement)
{
	ProgramImage bundle;

	bundle.entry_point = 0x200;
	bundle.program_name = "test_program";

	bundle.elements.emplace_back( CodeElement{ 0x200, Instruction::make_clear() } );
	bundle.elements.emplace_back( CodeElement{ 0x202, Instruction::make_jump(Addr{0x208}) } );
	bundle.elements.emplace_back( DataElement{ 0x204, { 0x01, 0x02, 0x03, 0x04 } } );
	bundle.elements.emplace_back( CodeElement{ 0x208, Instruction::make_ld(Reg{2}, Imm{0xAA}) } );
	bundle.elements.emplace_back( CodeElement{ 0x20A, Instruction::make_add(Reg{2}, Reg{7}) });
	bundle.elements.emplace_back( CodeElement{ 0x20C, Instruction::make_drw(Reg{1}, Reg{2}, Nibble{5})});
	bundle.elements.emplace_back( CodeElement{ 0x20E, Instruction::make_skip_if_key(Reg{4})});
	bundle.elements.emplace_back( CodeElement{ 0x210, Instruction::make_save_regs(Reg{8})});

	bundle.symbols.define_label( "LABEL0", 0x208 );

	std::vector<uint8_t> image;

	ovectorstream image_stream( image );

	emit_binary( image_stream, bundle );

	vectorstream is( image );

    auto reconstructed = disassembler::build_ir( is, "test_program", nullptr, 0x200 );

	EXPECT_EQ( reconstructed, bundle );
}