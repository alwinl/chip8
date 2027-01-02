/*
 * decoder.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "core/image_codec.h"

#include "core/chip8instruction.h"

#include <stack>
#include <unordered_set>

namespace {

	struct OperandSpec
	{
		enum class Type {  Addr, Reg, Imm, Nibble };

		Type type;
		uint8_t shift_by;
	};

	struct OpData
	{
		std::string mnemonic;
		uint16_t base;
		uint16_t op_count;
		std::array<OperandSpec, 3> operands;
	};

	static const std::array<OpData, opcode_count> base =
	{
		/* Opcode::NOP */		OpData{ "NOP",       0x0000, 0, {{ {}, {}, {} }} },
		/* Opcode::CLS */		OpData{ "CLS",       0x00E0, 0, {{ {}, {}, {} }} },
		/* Opcode::RET */		OpData{ "RET",       0x00EE, 0, {{ {}, {}, {} }} },
		/* Opcode::JP */		OpData{ "JP",        0x1000, 1, {{ { OperandSpec::Type::Addr, 0 }, {}, {} }} },
		/* Opcode::CALL */		OpData{ "CALL",      0x2000, 1, {{ { OperandSpec::Type::Addr, 0 }, {}, {} }} },
		/* Opcode::SE_IMM */	OpData{ "SE_IMM",    0x3000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Imm, 0 }, {} }} },
		/* Opcode::SNE_IMM */	OpData{ "SNE_IMM",   0x4000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Imm, 0 }, {} }} },
		/* Opcode::SE_REG */	OpData{ "SE_REG",    0x5000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
		/* Opcode::LD_IMM */	OpData{ "LD_IMM",    0x6000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Imm, 0 }, {} }} },
		/* Opcode::ADD_IMM */	OpData{ "ADD_IMM",   0x7000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Imm, 0 }, {} }} },
		/* Opcode::LD_REG */	OpData{ "LD_REG",    0x8000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
		/* Opcode::OR */		OpData{ "OR",        0x8001, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
		/* Opcode::AND */		OpData{ "AND",       0x8002, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
		/* Opcode::XOR */		OpData{ "XOR",       0x8003, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
		/* Opcode::ADD_REG */	OpData{ "ADD_REG",   0x8004, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
		/* Opcode::SUB */		OpData{ "SUB",       0x8005, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
		/* Opcode::SHR */		OpData{ "SHR",       0x8006, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
		/* Opcode::SUBN */		OpData{ "SUBN",      0x8007, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
		/* Opcode::SHL */		OpData{ "SHL",       0x800E, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
		/* Opcode::SNE_REG */	OpData{ "SNE_REG",   0x9000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, {} }} },
		/* Opcode::LD_I */		OpData{ "LD_I",      0xA000, 1, {{ { OperandSpec::Type::Addr, 0 }, {}, {} }} },
		/* Opcode::JP_V0 */		OpData{ "JP_V0",     0xB000, 1, {{ { OperandSpec::Type::Addr, 0 }, {}, {} }} },
		/* Opcode::RND */		OpData{ "RND",       0xC000, 2, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Imm, 0 }, {} }} },
		/* Opcode::DRW */		OpData{ "DRW",       0xD000, 3, {{ { OperandSpec::Type::Reg, 8 }, { OperandSpec::Type::Reg, 4 }, { OperandSpec::Type::Nibble, 0 } }} },
		/* Opcode::SKP */		OpData{ "SKP",       0xE09E, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
		/* Opcode::SKNP */		OpData{ "SKNP",      0xE0A1, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
		/* Opcode::LD_DT */		OpData{ "LD_DT",     0xF015, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
		/* Opcode::LD_ST */		OpData{ "LD_ST",     0xF018, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
		/* Opcode::ST_KEY */	OpData{ "ST_KEY",    0xF00A, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
		/* Opcode::ST_DT */		OpData{ "ST_DT",     0xF007, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
		/* Opcode::ADD_I */		OpData{ "ADD_I",     0xF01E, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
		/* Opcode::LD_SPRITE */	OpData{ "LD_SPRITE", 0xF029, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
		/* Opcode::BCD */		OpData{ "BCD",       0xF033, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
		/* Opcode::ST_REGS */	OpData{ "ST_REGS",   0xF055, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} },
		/* Opcode::LD_REGS */	OpData{ "LD_REGS",   0xF065, 1, {{ { OperandSpec::Type::Reg, 8 }, {}, {} }} }
	};

	using AddressList = std::vector<uint16_t>;

	enum class AddressRole
	{
		None,
		JumpTarget,
		SubroutineTarget,
		ILoadTarget,
		IndexedBase
	};

	struct DecodeResult
	{
		Instruction instruction;
		AddressList next_addresses;

		bool valid = true;

		AddressRole role = AddressRole::None;
		uint16_t referenced_address = 0;
	};

	using Dispatcher = std::array<DecodeResult (*)(uint16_t address, uint16_t opcode), 16>;

	DecodeResult decode_SYS( uint16_t address, uint16_t opcode )
	{
		uint16_t next_address = address + 2;

		switch( opcode & 0xFFF ) {

		/* opcodes 0000 .. 00DF not defined */

		case 0x0E0: // CLS : clear screen
			return { Instruction::make_clear(), AddressList{ next_address } };

		/* opcodes 00E1 .. 00ED not defined */

		case 0x0EE: // RET : return from subroutine
			return { Instruction::make_return(), AddressList{} };

		/* opcodes 00EF .. 0FFF not defined */

		default:
			return { Instruction::make_nop(), AddressList{ next_address }, false };
		}
	}

	DecodeResult decode_LD( uint16_t address, uint16_t opcode )
	{
		Reg reg_x { uint8_t((opcode >> 8) & 0xF) };
		Imm byte { uint8_t(opcode & 0xFF) };
		uint16_t next_address( address + 2 );

		return { Instruction::make_ld( reg_x, byte ), AddressList{ next_address } };
	}

	DecodeResult decode_ADD( uint16_t address, uint16_t opcode )
	{
		Reg reg_x { uint8_t((opcode >> 8) & 0xF) };
		Imm byte { uint8_t(opcode & 0xFF) };
		uint16_t next_address( address + 2 );

		return { Instruction::make_add( reg_x, byte ), AddressList{ next_address } };
	}

	DecodeResult decode_MathOp( uint16_t address, uint16_t opcode )
	{
		Reg reg_x { uint8_t((opcode >> 8) & 0xF) };
		Reg reg_y { uint8_t((opcode >> 4) & 0xF) };
		uint16_t next_address( address + 2 );

		switch( opcode & 0xF ) {
		case 0x0: // LD Vx, Vy : Set Vx = Vy.
			return { Instruction::make_ld( reg_x, reg_y ), AddressList{ next_address } };

		case 0x1: // OR Vx, Vy : Set Vx = Vx OR Vy
			return { Instruction::make_or( reg_x, reg_y ), AddressList{ next_address } };

		case 0x2: // AND Vx, Vy : Set Vx = Vx AND Vy
			return { Instruction::make_and( reg_x, reg_y ), AddressList{ next_address } };

		case 0x3: // XOR Vx, Vy : Set Vx = Vx XOR Vy
			return { Instruction::make_xor( reg_x, reg_y ), AddressList{ next_address } };

		case 0x4: // ADD Vx, Vy : Set Vx = Vx + Vy, set VF = carry
			return { Instruction::make_add( reg_x, reg_y ), AddressList{ next_address } };

		case 0x5: // SUB Vx, Vy : Set Vx = Vx - Vy, set VF = NOT borrow.
			return { Instruction::make_sub( reg_x, reg_y ), AddressList{ next_address } };

		/*
		* Note from Wikipedia:
		*
		* 	CHIP-8's opcodes 8XY6 and 8XYE (the bit shift instructions), which were in fact undocumented opcodes in the
		*original interpreter, shifted the value in the register VY and stored the result in VX. The CHIP-48 and SCHIP
		*implementations instead ignored VY, and simply shifted VX
		*/
		case 0x6: // SHR Vx {, Vy} : Set Vx = Vx SHR 1.	Error in documentation! should be Vx = Vy SHR 1
			return { Instruction::make_shift_right( reg_x, reg_y ), AddressList{ next_address } };

		case 0x7: // SUBN Vx, Vy : Set Vx = Vy - Vx, set VF = NOT borrow.
			return { Instruction::make_subn( reg_x, reg_y ), AddressList{ next_address } };

		/* opcodes 8xy8 .. 8xyD not defined */
		case 0xE: // SHL Vx {, Vy} : Set Vx = Vx SHL 1. Error in documentation, should be Vx = Vy SHL 1
			return { Instruction::make_shift_left( reg_x, reg_y ), AddressList{ next_address } };

		/* opcode 8xyF not defined */
		default:
			return { Instruction::make_nop(), AddressList{ next_address }, false };
		}
	}

	DecodeResult decode_RND( uint16_t address, uint16_t opcode )
	{
		Reg reg_x { uint8_t((opcode >> 8) & 0xF) };
		Imm byte { uint8_t(opcode & 0xFF) };
		uint16_t next_address( address + 2 );

		return { Instruction::make_rnd( reg_x, byte ), AddressList{ next_address } };
	}

	DecodeResult decode_DRW( uint16_t address, uint16_t opcode )
	{
		Reg reg_x { uint8_t((opcode >> 8) & 0xF) };
		Reg reg_y { uint8_t((opcode >> 4) & 0xF) };
		Nibble nibble { uint8_t(opcode & 0xF) };
		uint16_t next_address( address + 2 );

		return { Instruction::make_drw( reg_x, reg_y, nibble ), AddressList{ next_address } };
	}

	DecodeResult decode_Misc( uint16_t address, uint16_t opcode )
	{
		Reg reg_x { uint8_t((opcode >> 8) & 0xF) };
		uint16_t next_address( address + 2 );

		switch( opcode & 0xFF ) {
		/* opcodes Fx00 .. Fx06 not defined */
		case 0x07: // Fx07 - LD Vx, DT : Set Vx = delay timer value.
			return { Instruction::make_store_delay_timer( reg_x ), AddressList{ next_address } };

		/* opcodes Fx08 .. Fx09 not defined */
		case 0x0A: // Fx0A - LD Vx, K : Wait for a key press, store the value of the key in Vx. Stops execution
			return { Instruction::make_store_key( reg_x ), AddressList{ next_address } };

		/* opcodes Fx0B .. Fx14 not defined */
		case 0x15: // Fx15 - LD DT, Vx : Set delay timer = Vx.
			return { Instruction::make_load_delay_timer( reg_x ), AddressList{ next_address } };

		/* opcodes Fx16 and Fx17 not defined */
		case 0x18: // Fx18 - LD ST, Vx : Set sound timer = Vx.
			return { Instruction::make_load_sound_timer( reg_x ), AddressList{ next_address } };

		/* opcodes Fx19 .. Fx1D not defined */
		case 0x1E: // Fx1E - ADD I, Vx : Set I = I + Vx
			return { Instruction::make_add_i( reg_x ), AddressList{ next_address } };

		/* opcodes Fx1F .. Fx28 not defined */
		case 0x29: // Fx29 - LD F, Vx : Set I = location of sprite for digit Vx.
			return { Instruction::make_sprite_for( reg_x ), AddressList{ next_address } };

		/* opcodes Fx2A .. Fx32 not defined */
		case 0x33: // Fx33 - LD B, Vx : Store BCD representation of Vx in memory locations I, I+1, and I+2
			return { Instruction::make_bcd( reg_x ), AddressList{ next_address } };

		/* opcodes Fx34 .. Fx54 not defined */
		case 0x55: // Fx55 - LD [I], Vx : Store registers V0 through Vx in memory starting at location I
			return { Instruction::make_save_regs( reg_x ), AddressList{ next_address } };

		/* opcodes Fx56 .. Fx64 not defined */
		case 0x65: // Fx65 - LD Vx, [I] : Read registers V0 through Vx from memory starting at location I
			return { Instruction::make_load_regs( reg_x ), AddressList{ next_address } };

		/* opcodes Fx66 .. FxFF not defined */
		default:
			return { Instruction::make_nop(), AddressList{ next_address }, false };
		}
	}

	DecodeResult decode_SEI( uint16_t address, uint16_t opcode )
	{
		Reg reg_x { uint8_t((opcode >> 8) & 0xF) };
		Imm byte { uint8_t(opcode & 0xFF) };
		uint16_t next_address = address + 2;
		uint16_t skip_address = address + 4;

		return { Instruction::make_skip_eq( reg_x, byte ), AddressList{ next_address, skip_address } };
	}

	DecodeResult decode_SNEI( uint16_t address, uint16_t opcode )
	{
		Reg reg_x { uint8_t((opcode >> 8) & 0xF) };
		Imm byte { uint8_t(opcode & 0xFF) };
		uint16_t next_address = address + 2;
		uint16_t skip_address = address + 4;

		return { Instruction::make_skip_neq( reg_x, byte ), AddressList{ next_address, skip_address } };
	}

	DecodeResult decode_SER( uint16_t address, uint16_t opcode )
	{
		Reg reg_x { uint8_t((opcode >> 8) & 0xF) };
		Reg reg_y { uint8_t((opcode >> 4) & 0xF) };
		uint16_t next_address = address + 2;
		uint16_t skip_address = address + 4;

		switch( opcode & 0xF ) {
		case 0x0:
			return { Instruction::make_skip_eq( reg_x, reg_y ), AddressList{ next_address, skip_address } };

		/* opcodes 5xy1 .. 5xyF not defined */

		default:
			return { Instruction::make_nop(), AddressList{ next_address }, false };
		}
	}

	DecodeResult decode_SNE( uint16_t address, uint16_t opcode )
	{
		Reg reg_x { uint8_t((opcode >> 8) & 0xF) };
		Reg reg_y { uint8_t((opcode >> 4) & 0xF) };
		uint16_t next_address = address + 2;
		uint16_t skip_address = address + 4;

		if( opcode & 0x0F )
			return { Instruction::make_nop(), AddressList{ next_address }, false };

		return { Instruction::make_skip_neq( reg_x, reg_y ), AddressList{ next_address, skip_address } };
	}

	DecodeResult decode_Key( uint16_t address, uint16_t opcode )
	{
		Reg reg_x { uint8_t((opcode >> 8) & 0xF) };
		uint16_t next_address = address + 2;
		uint16_t skip_address = address + 4;

		switch( opcode & 0xFF ) {
		/* opcodes Ex00 .. Ex9D not defined */
		case 0x9E: // Ex9E - SKP Vx : Skip next instruction if key with the value of Vx is pressed
			return { Instruction::make_skip_if_key( reg_x ), AddressList{ next_address, skip_address } };

		/* opcodes Ex9F .. ExA0 not defined */
		case 0xA1: // ExA1 - SKNP Vx : Skip next instruction if key with the value of Vx is not pressed.
			return { Instruction::make_skip_not_key( reg_x ), AddressList{ next_address, skip_address } };

		/* opcodes ExA2 .. ExFF not defined */
		default:
			return { Instruction::make_nop(), AddressList{ next_address }, false };
		}
	}

	DecodeResult decode_JP( uint16_t /*address*/, uint16_t opcode )
	{
		uint16_t jmp_address = opcode & 0xFFF;

		return DecodeResult {
			Instruction::make_jump( Addr { jmp_address } ),
			AddressList { jmp_address },
			true,
			AddressRole::JumpTarget,
			jmp_address
		};
	}

	DecodeResult decode_CALL( uint16_t address, uint16_t opcode )
	{
		uint16_t jmp_address = opcode & 0xFFF;
		uint16_t next_address = address + 2;

		return DecodeResult {
			Instruction::make_call( Addr { jmp_address } ),
			AddressList { next_address, jmp_address },
			true,
			AddressRole::SubroutineTarget,
			jmp_address
		};
	}

	DecodeResult decode_LDI( uint16_t address, uint16_t opcode )
	{
		uint16_t load_address = opcode & 0xFFF;
		uint16_t next_address = address + 2;

		return DecodeResult {
			Instruction::make_ld_i( Addr { load_address } ),
			AddressList { next_address },
			true,
			AddressRole::ILoadTarget,
			load_address
		};
	}

	DecodeResult decode_JMP( uint16_t /*address*/, uint16_t opcode )
	{
		uint16_t table_base = ( opcode >> 0 ) & 0xFFF;
		/*
			This looks a problem; we do not know the value of V0, so we cannot mark
			the proper address as an instruction. However this is going to be resovled
			at a higher level of abstraction, so putting table base in the AddressList
			is the right thing to do here.
		*/
		uint16_t jmp_address = table_base /* + [V0]*/;

		return DecodeResult {
			Instruction::make_jump_indexed( Addr { jmp_address } ),
			AddressList { jmp_address },
			true,
			AddressRole::IndexedBase,
			jmp_address,
		};
	}

	DecodeResult binary_to_instruction( uint16_t address, uint16_t opcode )
	{
		static Dispatcher dispatcher =
		{
			&decode_SYS,
			&decode_JP,
			&decode_CALL,
			&decode_SEI,
			&decode_SNEI,
			&decode_SER,
			&decode_LD,
			&decode_ADD,
			&decode_MathOp,
			&decode_SNE,
			&decode_LDI,
			&decode_JMP,
			&decode_RND,
			&decode_DRW,
			&decode_Key,
			&decode_Misc,
		};

		return (*dispatcher[(opcode >> 12) & 0x0F])( address, opcode );
	}

	uint16_t instruction_to_binary( const Instruction& inst )
	{
		const auto& op_data = base.at(static_cast<std::size_t>(inst.opcode()));

		assert( inst.operands().size() == op_data.op_count );

		uint16_t result = op_data.base;

		for( std::size_t idx = 0; idx < op_data.op_count; ++idx ) {

			const auto shift = op_data.operands[idx].shift_by;

			switch( op_data.operands[idx].type ) {
			case OperandSpec::Type::Addr:
				result |= (std::get<Addr>(inst.operands()[idx]).get_value() << shift);
				break;
			case OperandSpec::Type::Reg:
				result |= (std::get<Reg>(inst.operands()[idx]).get_index() << shift );
				break;
			case OperandSpec::Type::Imm:
				result |= (std::get<Imm>(inst.operands()[idx]).get_value() << shift );
				break;
			case OperandSpec::Type::Nibble:
				result |= (std::get<Nibble>(inst.operands()[idx]).get_value() << shift );
				break;
			}
		}

		return result;
	}

}	// namespace

ProgramImage decode( const ExecutableImage& exe_image )
{
	ProgramImage prog_image;

	enum eSymbolKind { I_TARGET, SUBROUTINE, JUMP, COUNT };
	static constexpr std::array<const char *,eSymbolKind::COUNT> prefixes{ "DATA", "FUNC", "LABEL" };
	using ListArray = std::array<std::vector<uint16_t>, eSymbolKind::COUNT>;

	std::stack<uint16_t> address_stack;
	std::vector<uint16_t> table_addresses;
	std::unordered_set<uint16_t> decoded_instructions;
    std::vector<uint8_t> instruction_flag( exe_image.contents.size(), false );
	ListArray symbol_lists;
	bool symbol_added = false;

    auto contains = [&]( uint16_t addr ) { return( (addr >= exe_image.load_address) && ( addr - exe_image.load_address < exe_image.contents.size() ) ); };
    auto get_byte = [&]( uint16_t addr ) { assert( contains( addr ) ); return exe_image.contents[addr - exe_image.load_address]; };
	auto get_word = [&]( uint16_t addr ) { return ( get_byte( addr ) << 8 ) | get_byte( addr + 1 ); };
	auto mark_byte = [&]( uint16_t addr ) { assert( contains( addr ) ); instruction_flag[addr - exe_image.load_address] = true; };
    auto mark_word = [&]( uint16_t addr ) { mark_byte( addr + 1); mark_byte( addr ); }; // We do it in reverse as the + 1 is more likely to fail
	auto define_label = [&]( eSymbolKind kind, uint16_t address ) { symbol_lists[kind].push_back( address ); symbol_added = true; };
	auto is_data = [&]( uint16_t addr ) { return contains( addr ) ? !instruction_flag[addr - exe_image.load_address] : false; };

	prog_image.program_name = exe_image.name;
	prog_image.entry_point = exe_image.entry_point;
	prog_image.symbols = exe_image.symbols;

	address_stack.push( prog_image.entry_point );

	while( !address_stack.empty() ) {

		table_addresses.clear();

		while( !address_stack.empty() ) {

			const uint16_t address = address_stack.top();
			address_stack.pop();

			if( !decoded_instructions.insert(address).second )
				continue; // already decoded

			if( !contains(address) || !contains(address + 1) )
				continue; // implicit termination

			auto result = binary_to_instruction( address, get_word( address ) );

			if( !result.valid )
				continue;

			prog_image.elements.emplace_back( CodeElement { address, result.instruction } );

			for( auto next_address : result.next_addresses )
				address_stack.push( next_address );

			switch( result.role ) {
			case AddressRole::None: break;
			case AddressRole::JumpTarget:       define_label( eSymbolKind::JUMP, result.referenced_address       ); break;
			case AddressRole::SubroutineTarget: define_label( eSymbolKind::SUBROUTINE, result.referenced_address ); break;
			case AddressRole::ILoadTarget:      define_label( eSymbolKind::I_TARGET, result.referenced_address   ); break;
			case AddressRole::IndexedBase:      table_addresses.emplace_back( result.referenced_address ); break;
			}

			mark_word( address );
		}

		// rebuild the symbol table (if needed)
		// we need to start from scratch every time because symbols might have been generated in between other symbols
		// This will affect the numbering

		if( symbol_added ) {

			prog_image.symbols = exe_image.symbols;

			for( std::size_t kind = 0; kind < eSymbolKind::COUNT; ++ kind ) {

				if( !symbol_lists[kind].empty() ) {

					std::sort( symbol_lists[kind].begin(), symbol_lists[kind].end() );
					symbol_lists[kind].erase( std::unique( symbol_lists[kind].begin(), symbol_lists[kind].end()), symbol_lists[kind].end() );

					std::size_t idx = 0;

					for( uint16_t address : symbol_lists[kind] ) {
						if( prog_image.symbols.label( address ).empty() ) {
							std::string name = std::string( prefixes[kind] ) + 	std::to_string(idx);
							prog_image.symbols.define_label( name, address );
							++idx;
						}
					}
				}
			}
		}

		/* We cannot process the table addresses in the first loop as we need to make sure that we can stop on a label
		 * further in the code. As we are progressing liniary through the bytes, there is a chance that the instruction
		 * that follows the table has not been refered to (either as I data, a subroutine or a regular jump target).
		 * Therefore this instruction might not have a label defined which would prevent us from discovering the end of
		 * the table. Now that we have run through the whole program, the label should be in place, so we can now add
		 * each table entry as an instruction target to the stack.
		 */
		for( auto table_address : table_addresses ) {

			while( contains(table_address) && prog_image.symbols.label(table_address).empty() ) {

				address_stack.push( table_address );
				table_address += 2;
			}
		}
	}

	// collect data bytes
	std::vector<uint8_t> datarun;
	uint16_t run_start = 0;

	auto flush = [&]()
	{
		if( !datarun.empty() ) {
			prog_image.elements.emplace_back( DataElement { run_start, datarun } );
			datarun.clear();
		}
	};

	// The raw bytes that have not been marked as instruction bytes are data bytes
	// Chunk them together into DataElement objects

	for( uint16_t addr = exe_image.entry_point; addr < exe_image.entry_point + exe_image.contents.size(); ++addr ) {

		if( is_data(addr) ) {		// If byte is NOT part of an instruction → it's data

			// If this byte is a jump target → end previous run
			if( ! prog_image.symbols.label( addr ).empty() )
				flush();

			if( datarun.empty() )
				run_start = addr;

			datarun.push_back( get_byte(addr) );

		} else            // Instruction byte interrupts data run
			flush();
	}

	flush();

	std::sort( prog_image.elements.begin(), prog_image.elements.end(),
		[]( const ProgramElement& lhs, const ProgramElement& rhs )
		{
			return std::visit( []( const auto& lhs, const auto& rhs ) { return lhs.address < rhs.address; } , lhs, rhs );
		});

	return prog_image;
}

/** \todo
 2. One thing to watch: addresses

Your implementation currently appends elements sequentially:
image.push_back(...);
image.insert(...);

It doesn't use element.address.

That's perfectly fine if your invariant is that elements are contiguous and already ordered by address.

However, if you eventually allow gaps or non-sequential elements, you'll need to decide how those are represented in ExecutableImage.contents.

I'd document that invariant somewhere, because it's an important assumption of your current encoding operation.
 */

ExecutableImage encode( const ProgramImage& program_image )
{
	ExecutableImage exe_image;

    exe_image.name = program_image.program_name;
    exe_image.load_address = program_image.entry_point;
    exe_image.entry_point = program_image.entry_point;
    exe_image.symbols = program_image.symbols;

	std::vector<uint8_t>& image = exe_image.contents;

	for( const auto& element : program_image.elements ) {
        std::visit( [&]( const auto& element )
		{
			using T = std::decay_t<decltype(element)>;

			if constexpr( std::is_same_v<T, CodeElement> ) {

				const uint16_t word = instruction_to_binary( element.instruction );

				image.push_back( (word >> 8) & 0xFF );
				image.push_back( (word     ) & 0xFF );

			}
			else if constexpr( std::is_same_v<T, DataElement> ) {

				image.insert( image.end(), element.bytes.begin(), element.bytes.end() );

			}
			else
				static_assert( std::is_same_v<T, void>, "Unhandled ProgramElement type" );

		}, element );
	}

	return exe_image;
}
