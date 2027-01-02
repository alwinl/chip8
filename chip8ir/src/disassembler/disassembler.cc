/*
 * disassembler.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "disassembler/disassembler.h"

#include <variant>
#include <stack>
#include <unordered_set>
#include <istream>

#include "core/program_image.h"
#include "core/image_codec.h"

// #include "disassembler/translator.h"
// #include "disassembler/memory.h"
// #include "disassembler/symbols.h"

// namespace {

// 	void collect_instructions( std::vector<ProgramElement>& elements, DASMMemory& memory, DASMSymbols& symbols )
// 	{
// 		std::stack<uint16_t> address_stack;
// 		std::unordered_set<uint16_t> decoded_instructions;
// 		std::vector<uint16_t> table_addresses;

// 		address_stack.push( memory.start() );	// Push the start address

// 		while( !address_stack.empty() ) {

// 			table_addresses.clear();

// 			while( !address_stack.empty() ) {

// 				const uint16_t address = address_stack.top();
// 				address_stack.pop();

// 				if( !decoded_instructions.insert(address).second )
// 					continue; // already decoded

// 				if( !memory.contains(address) || !memory.contains(address + 1) )
// 					continue; // implicit termination

// 				auto result = binary_to_instruction( address, memory.get_word( address ) );

// 				if( !result.valid )
// 					continue;

// 				elements.emplace_back( CodeElement { address, result.instruction } );

// 				for( auto next_address : result.next_addresses )
// 					address_stack.push( next_address );

// 				switch( result.role ) {
// 				case AddressRole::None: break;
// 				case AddressRole::JumpTarget:       symbols.define_label( eSymbolKind::JUMP, result.referenced_address       ); break;
// 				case AddressRole::SubroutineTarget: symbols.define_label( eSymbolKind::SUBROUTINE, result.referenced_address ); break;
// 				case AddressRole::ILoadTarget:      symbols.define_label( eSymbolKind::I_TARGET, result.referenced_address   ); break;
// 				case AddressRole::IndexedBase:      table_addresses.emplace_back( result.referenced_address ); break;
// 				}

// 				memory.mark_instruction( address );
// 			}

// 			/* We cannot process the table addresses in the first loop as we need to make sure that we can stop on a label
// 			 * further in the code. As we are progressing liniary through the bytes, there is a chance that the instruction
// 			 * that follows the table has not been refered to (either as I data, a subroutine or a regular jump target).
// 			 * Therefore this instruction might not have a label defined which would prevent us from discovering the end of
// 			 * the table. Now that we have run through the whole program, the label should be in place, so we can now add
// 			 * each table entry as an instruction target to the stack.
// 			 */
// 			for( auto table_address : table_addresses ) {

// 				while( memory.contains(table_address) && symbols.build_table().label(table_address).empty() ) {

// 					address_stack.push( table_address );
// 					table_address += 2;
// 				}
// 			}
// 		}
// 	}

// 	void collect_data_bytes( std::vector<ProgramElement>& elements, DASMMemory& memory, const SymbolTable& symbols )
// 	{
// 		std::vector<uint8_t> datarun;
// 		uint16_t run_start = 0;

// 		const uint16_t start = memory.start();
// 		const uint16_t end   = memory.end();

// 		auto flush = [&]()
// 		{
// 			if( !datarun.empty() ) {
// 				elements.emplace_back( DataElement { run_start, datarun } );
// 				datarun.clear();
// 			}
// 		};

// 		// The raw bytes that have not been marked as instruction bytes are thus data bytes
// 		// Chunk them together into IRDataBlock objects

// 		for( uint16_t addr = start; addr < end; ++addr ) {

// 			if( memory.is_data(addr) ) {		// If byte is NOT part of an instruction → it's data

// 				// If this byte is a jump target → end previous run
// 				if( ! symbols.label( addr ).empty() )
// 					flush();

// 				if( datarun.empty() )
// 					run_start = addr;

// 				datarun.push_back( memory.get_byte(addr) );

// 			} else            // Instruction byte interrupts data run
// 				flush();
// 		}

// 		flush();
// 	}

// 	void sort_elements( std::vector<ProgramElement>& elements )
// 	{
// 		std::sort( elements.begin(), elements.end(),
// 			[]( const ProgramElement& lhs, const ProgramElement& rhs )
// 			{
// 				return std::visit( []( const auto& lhs, const auto& rhs ) { return lhs.address < rhs.address; } , lhs, rhs );
// 			});
// 	}

// } // namespace

namespace disassembler
{
	ProgramImage build_ir( std::istream& is, std::string program_name, const SymbolTable* fixed_table, uint16_t start_address )
	{
		// DASMMemory memory{ is, start_address };
		// DASMSymbols symbols( fixed_table );
		// ProgramElements elements{ {} };

		// collect_instructions( elements, memory, symbols );
		// collect_data_bytes( elements, memory, symbols.build_table() );
		// sort_elements( elements );

		// return { program_name, start_address, std::move(elements), symbols.build_table() };

		std::string image((std::istreambuf_iterator<char>(is)), std::istreambuf_iterator<char>());

		ExecutableImage exe_image;

		exe_image.name = program_name;
		exe_image.load_address = start_address;
		exe_image.entry_point = start_address;
		for( const auto& it : image )
			exe_image.contents.emplace_back(it);

		// exe_image.contents = std::vector<uint8_t>(std::istreambuf_iterator<uint8_t>(is), std::istreambuf_iterator<uint8_t>());

		if( fixed_table )
			exe_image.symbols = *fixed_table;

		return decode( exe_image );
	}

} // namespace disassembler