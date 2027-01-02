/*
 * decoder_test.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "core/image_codec.h"

TEST(UnitTranslator, instruction_system_and_flow)
{
	std::stringstream ss;
	auto expect = [&](uint16_t opcode, const char* text)
	{
		ExecutableImage exe_image;
		exe_image.load_address = 0x200;
		exe_image.entry_point = 0x200;
		exe_image.contents.emplace_back( (opcode >> 8) & 0xFF );
		exe_image.contents.emplace_back( (opcode >> 0) & 0xFF );

		ProgramImage prog_image = decode( exe_image );

		ASSERT_EQ( prog_image.elements.size(), 1 ) << "Unexpected size for opcode " << std::hex << opcode << "(" << text << ")";
		ASSERT_TRUE( std::holds_alternative<CodeElement>(prog_image.elements[0]) );

		ss.str("");
		ss << std::get<CodeElement>(prog_image.elements[0]).instruction;
		EXPECT_EQ(ss.str(), text);
	};

	// auto expect = [&](uint16_t opcode, const char* text) {
	// 	ss.str("");
	// 	ss << binary_to_instruction(0x000, opcode).instruction;
	// 	EXPECT_EQ(ss.str(), text);
	// };

    expect( 0x00E0, "Opcode: CLS Operands: []" );
    expect( 0x00EE, "Opcode: RET Operands: []" );
    expect( 0x1234, "Opcode: JP Operands: [0x234]" );
    expect( 0x2DEF, "Opcode: CALL Operands: [0xDEF]" );
    expect( 0x34AA, "Opcode: SE_IMM Operands: [V4, #170]" );
    expect( 0x44AA, "Opcode: SNE_IMM Operands: [V4, #170]" );
    expect( 0x5370, "Opcode: SE_REG Operands: [V3, V7]" );
    expect( 0x9370, "Opcode: SNE_REG Operands: [V3, V7]" );
    expect( 0xB370, "Opcode: JP_V0 Operands: [0x370]" );
}

TEST(UnitTranslator, instruction_register_immediates)
{
	std::stringstream ss;
	auto expect = [&](uint16_t opcode, const char* text)
	{
		ExecutableImage exe_image;
		exe_image.load_address = 0x200;
		exe_image.entry_point = 0x200;
		exe_image.contents.emplace_back( (opcode >> 8) & 0xFF );
		exe_image.contents.emplace_back( (opcode >> 0) & 0xFF );

		ProgramImage prog_image = decode( exe_image );

		ss.str("");
		ss << std::get<CodeElement>(prog_image.elements[0]).instruction;
		EXPECT_EQ(ss.str(), text);
	};

	// auto expect = [&](uint16_t opcode, const char* text) {
	// 	ss.str("");
	// 	ss << binary_to_instruction(0x000, opcode).instruction;
	// 	EXPECT_EQ(ss.str(), text);
	// };

    expect( 0x6020, "Opcode: LD_IMM Operands: [V0, #32]" );
    expect( 0x71AA, "Opcode: ADD_IMM Operands: [V1, #170]" );
    expect( 0xA370, "Opcode: LD_I Operands: [0x370]" );
}

TEST(UnitTranslator, instruction_arithmetic)
{
	std::stringstream ss;
	auto expect = [&](uint16_t opcode, const char* text)
	{
		ExecutableImage exe_image;
		exe_image.load_address = 0x200;
		exe_image.entry_point = 0x200;
		exe_image.contents.emplace_back( (opcode >> 8) & 0xFF );
		exe_image.contents.emplace_back( (opcode >> 0) & 0xFF );

		ProgramImage prog_image = decode( exe_image );

		ASSERT_EQ( prog_image.elements.size(), 1) << "Unexpected number of elements for " << text;
		ASSERT_TRUE( std::holds_alternative<CodeElement>(prog_image.elements[0]) ) << "Element does not hold CodeElement " << text;

		ss.str("");
		ss << std::get<CodeElement>(prog_image.elements[0]).instruction;
		EXPECT_EQ(ss.str(), text);
	};

	// auto expect = [&](uint16_t opcode, const char* text) {
	// 	ss.str("");
	// 	ss << binary_to_instruction(0x000, opcode).instruction;
	// 	EXPECT_EQ(ss.str(), text);
	// };

    expect( 0x8370, "Opcode: LD_REG Operands: [V3, V7]" );
    expect( 0x8371, "Opcode: OR Operands: [V3, V7]" );
    expect( 0x8372, "Opcode: AND Operands: [V3, V7]" );
    expect( 0x8373, "Opcode: XOR Operands: [V3, V7]" );
    expect( 0x8374, "Opcode: ADD_REG Operands: [V3, V7]" );
    expect( 0x8375, "Opcode: SUB Operands: [V3, V7]" );
    expect( 0x8376, "Opcode: SHR Operands: [V3, V7]" );
    expect( 0x8377, "Opcode: SUBN Operands: [V3, V7]" );
    expect( 0x837E, "Opcode: SHL Operands: [V3, V7]" );
}

TEST(UnitTranslator, instruction_drawing_and_keys)
{
	std::stringstream ss;
	auto expect = [&](uint16_t opcode, const char* text)
	{
		ExecutableImage exe_image;
		exe_image.load_address = 0x200;
		exe_image.entry_point = 0x200;
		exe_image.contents.emplace_back( (opcode >> 8) & 0xFF );
		exe_image.contents.emplace_back( (opcode >> 0) & 0xFF );

		ProgramImage prog_image = decode( exe_image );

		ss.str("");
		ss << std::get<CodeElement>(prog_image.elements[0]).instruction;
		EXPECT_EQ(ss.str(), text);
	};

	// auto expect = [&](uint16_t opcode, const char* text) {
	// 	ss.str("");
	// 	ss << binary_to_instruction(0x000, opcode).instruction;
	// 	EXPECT_EQ(ss.str(), text);
	// };

    expect( 0xD45F, "Opcode: DRW Operands: [V4, V5, 0xF]" );
    expect( 0xE99E, "Opcode: SKP Operands: [V9]" );
    expect( 0xE8A1, "Opcode: SKNP Operands: [V8]" );
}

TEST(UnitTranslator, instruction_fx)
{
	std::stringstream ss;
	auto expect = [&](uint16_t opcode, const char* text)
	{
		ExecutableImage exe_image;
		exe_image.load_address = 0x200;
		exe_image.entry_point = 0x200;
		exe_image.contents.emplace_back( (opcode >> 8) & 0xFF );
		exe_image.contents.emplace_back( (opcode >> 0) & 0xFF );

		ProgramImage prog_image = decode( exe_image );

		ss.str("");
		ss << std::get<CodeElement>(prog_image.elements[0]).instruction;
		EXPECT_EQ(ss.str(), text);
	};

	// auto expect = [&](uint16_t opcode, const char* text) {
	// 	ss.str("");
	// 	ss << binary_to_instruction(0x000, opcode).instruction;
	// 	EXPECT_EQ(ss.str(), text);
	// };

    expect( 0xC1AA, "Opcode: RND Operands: [V1, #170]" );
    expect( 0xF207, "Opcode: ST_DT Operands: [V2]" );
    expect( 0xF20A, "Opcode: ST_KEY Operands: [V2]" );
    expect( 0xF215, "Opcode: LD_DT Operands: [V2]" );
    expect( 0xF218, "Opcode: LD_ST Operands: [V2]" );
    expect( 0xF21E, "Opcode: ADD_I Operands: [V2]" );
    expect( 0xF229, "Opcode: LD_SPRITE Operands: [V2]" );
    expect( 0xF233, "Opcode: BCD Operands: [V2]" );
    expect( 0xF255, "Opcode: ST_REGS Operands: [V2]" );
    expect( 0xF265, "Opcode: LD_REGS Operands: [V2]" );
}

// TEST(UnitTranslator, invalids)
// {
// 	std::stringstream ss;
// 	auto expect = [&](uint16_t opcode, const char* text) {
// 		ss.str("");
// 		ss << binary_to_instruction(0x000, opcode).instruction;
// 		EXPECT_EQ(ss.str(), text) << opcode;
// 	};

//     expect( 0x0000, "Opcode: NOP Operands: []" );
//     expect( 0x8FF8, "Opcode: NOP Operands: []" );
//     expect( 0x9001, "Opcode: NOP Operands: []" );
//     expect( 0xE99F, "Opcode: NOP Operands: []" );
//     expect( 0xFFFF, "Opcode: NOP Operands: []" );
//     expect( 0xF045, "Opcode: NOP Operands: []" );
// }

TEST(UnitTranslator, invalid_instructions_are_preserved_as_data)
{
	std::stringstream ss;
	auto expect_invalid = [&](uint16_t opcode)
	{
		ExecutableImage exe_image;
		exe_image.load_address = 0x200;
		exe_image.entry_point = 0x200;
		exe_image.contents.emplace_back( (opcode >> 8) & 0xFF );
		exe_image.contents.emplace_back( (opcode >> 0) & 0xFF );

		ProgramImage prog_image = decode( exe_image );

		ASSERT_EQ( prog_image.elements.size(), 1 ) << " Failed for opcode: 0x" << std::hex << std::uppercase << opcode;
		ASSERT_TRUE( std::holds_alternative<DataElement>(prog_image.elements[0]) );
		const auto& data = std::get<DataElement>(prog_image.elements[0]);
		EXPECT_EQ( data.address, 0x200 );
		EXPECT_EQ( data.bytes, (std::vector<uint8_t>{ uint8_t(opcode >> 8), uint8_t(opcode) }) );
	};

    // Each entry defines a family: mask & allowed low-nibble / byte values
    struct OpcodeFamily {
        uint16_t high_mask;                // mask to extract high nibble(s)
        uint16_t high_bits;                // value of high nibble(s) for this family
        std::vector<uint16_t> valid_suffixes; // allowed low-nibble / byte
    };

    const std::vector<OpcodeFamily> families = {
        // 0x0NNN family (only 00E0, 00EE, 0000 are valid)
        { 0xF000, 0x0000, {0x0000, 0x00E0, 0x00EE} },
        // 8XYN ALU family (low nibble must be 0..7 or E)
        { 0xF000, 0x8000, {0x0,1,2,3,4,5,6,7,0xE} },
        // 9XY0 SNE (low nibble must be 0)
        { 0xF000, 0x9000, {0x0} },
        // EX9E / EXA1 (exact low byte)
        { 0xF000, 0xE000, {0x9E, 0xA1} },
        // FX?? (only valid specific suffixes)
        { 0xF000, 0xF000, {0x07,0x0A,0x15,0x18,0x1E,0x29,0x33,0x55,0x65} },
    };

    for (const auto& fam : families)
    {
        // iterate all possible 12-bit opcode suffixes
        for (uint16_t candidate = 0; candidate <= 0x0FFF; ++candidate)
        {
            // extract the low bits relevant for this family
            uint16_t low = candidate & 0x00FF; // default: low byte
            if (fam.high_bits == 0x8000 || fam.high_bits == 0x9000) {
                low = candidate & 0x000F; // ALU / 9xy uses low nibble
            }

            // skip valid suffixes
            if (std::find(fam.valid_suffixes.begin(), fam.valid_suffixes.end(), low) != fam.valid_suffixes.end())
                continue;

            // construct opcode
            uint16_t opcode = (fam.high_bits & fam.high_mask) | (candidate & ~fam.high_mask);
            expect_invalid(opcode);
        }
    }
}

// TEST(UnitTranslator, control_flow_unconditional)
// {
//     auto r = binary_to_instruction(0x200, 0x1234); // JP 0x234

//     EXPECT_EQ(r.next_addresses.size(), 1);
//     EXPECT_EQ(r.next_addresses[0], 0x234);

//     EXPECT_EQ(r.role, AddressRole::JumpTarget );
//     EXPECT_EQ(r.referenced_address, 0x234);
// }

// TEST(UnitTranslator, control_flow_call)
// {
//     auto r = binary_to_instruction(0x200, 0x2ABC); // CALL 0xABC

//     EXPECT_EQ(r.next_addresses.size(), 2);
//     EXPECT_EQ(r.next_addresses[0], 0x202);
//     EXPECT_EQ(r.next_addresses[1], 0xABC);

//     EXPECT_EQ(r.role, AddressRole::SubroutineTarget );
//     EXPECT_EQ(r.referenced_address, 0xABC);
// }

// TEST(UnitTranslator, control_flow_ret)
// {
//     auto r = binary_to_instruction(0x200, 0x00EE); // RET

//     EXPECT_TRUE(r.next_addresses.empty());
//     EXPECT_EQ(r.role, AddressRole::None );
// }

// TEST(UnitTranslator, control_flow_skip)
// {
//     // SE V1, #AA
//     auto r = binary_to_instruction(0x300, 0x31AA);

//     ASSERT_EQ(r.next_addresses.size(), 2);
//     EXPECT_EQ(r.next_addresses[0], 0x302); // fallthrough
//     EXPECT_EQ(r.next_addresses[1], 0x304); // skip

//     EXPECT_EQ(r.role, AddressRole::None );
// }

// TEST(UnitTranslator, control_flow_key_skip)
// {
//     // SKP V9
//     auto r = binary_to_instruction(0x400, 0xE99E);

//     ASSERT_EQ(r.next_addresses.size(), 2);
//     EXPECT_EQ(r.next_addresses[0], 0x402);
//     EXPECT_EQ(r.next_addresses[1], 0x404);

//     EXPECT_EQ(r.role, AddressRole::None );
// }

// TEST(UnitTranslator, control_flow_fallthrough_only)
// {
//     auto r = binary_to_instruction(0x500, 0x8374); // ADD V3, V7

//     ASSERT_EQ(r.next_addresses.size(), 1);
//     EXPECT_EQ(r.next_addresses[0], 0x502);

//     EXPECT_EQ(r.role, AddressRole::None );
// }

// TEST(UnitTranslator, control_flow_invalid_opcode)
// {
//     auto r = binary_to_instruction(0x600, 0xFFFF);

//     ASSERT_EQ(r.next_addresses.size(), 1);
//     EXPECT_EQ(r.next_addresses[0], 0x602);

//     EXPECT_EQ(r.role, AddressRole::None );
// }
