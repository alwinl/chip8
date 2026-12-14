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

#include "ir/chip8formats.h"
#include "ir/chip8ir.h"

#include "ir/encoder.h"
#include "ir/decoder.h"

#include "disassembler/disassembler.h"
#include "disassembler/vectorstream.h"

// class IntegrationTest : public ::testing::Test
// {
// protected:
// 	BinaryEncoder encoder;
//     IRProgram ir;
// 	Decoder decoder;

// 	void SetUp() override {

// 	}
// 	void TearDown() override {
// 	}

// 	static uint16_t make_word(const BinImage& img, std::size_t offset = 0)
// 	{
// 		return (static_cast<uint16_t>(img[offset]) << 8) |  static_cast<uint16_t>(img[offset + 1]);
// 	}
// };

TEST(IntIRProgram, EncoderDecoderRoundtrip)
{
	auto make_word = [](const BinImage& img, std::size_t offset = 0) -> uint16_t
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
		IRProgram ir;
		ir.elements.emplace_back( IRInstruction{ 0x200, instr });

		auto image = encode(ir);

		ASSERT_EQ(image.size(), 2);

        const uint16_t opcode = make_word(image);

        Decoder decoder;
        auto result = decoder.decode(0x200, opcode);

        ASSERT_TRUE(result.valid);
        EXPECT_EQ(result.instruction, instr);
	}
}

TEST(IntIRProgram, EncoderDecoderRoundtripMultiStatement)
{
	IRProgram ir;

	ir.elements.emplace_back( IRInstruction{ 0x200, Instruction::make_clear() } );
	ir.elements.emplace_back( IRInstruction{ 0x202, Instruction::make_jump(Addr{0x208}) } );
	ir.elements.emplace_back( IRDataBlock{ 0x204, { 0x01, 0x02, 0x03, 0x04 } } );
	ir.elements.emplace_back( IRInstruction{ 0x208, Instruction::make_ld(Reg{2}, Imm{0xAA}) } );
	ir.elements.emplace_back( IRInstruction{ 0x20A, Instruction::make_add(Reg{2}, Reg{7}) });
	ir.elements.emplace_back( IRInstruction{ 0x20C, Instruction::make_drw(Reg{1}, Reg{2}, Nibble{5})});
	ir.elements.emplace_back( IRInstruction{ 0x20E, Instruction::make_skip_if_key(Reg{4})});
	ir.elements.emplace_back( IRInstruction{ 0x210, Instruction::make_save_regs(Reg{8})});

	std::vector<uint8_t> image = encode(ir);

	vectorstream is( image );

    auto reconstructed = disassembler::build_ir( is, "test_program", nullptr, 0x200 );

	EXPECT_EQ( reconstructed.ir, ir );
}