/*
 * symbol_table.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "disassembler/disassembler_symbols.h"

#include <algorithm>
#include <cassert>
#include <memory>

void DisasmSymbolTable::define_label( eSymbolKind kind, uint16_t address )
{
	symbol_lists[kind].push_back( address );
}

void DisasmSymbolTable::sort_vectors()
{
	static constexpr std::array<const char *,eSymbolKind::COUNT> prefixes{ "DATA", "FUNC", "LABEL" };

	for( auto& symbol_list : symbol_lists ) {
		std::sort( symbol_list.begin(), symbol_list.end() );
		symbol_list.erase( std::unique( symbol_list.begin(), symbol_list.end()), symbol_list.end() );
	}

	for( std::size_t kind = 0; kind < eSymbolKind::COUNT; ++ kind ) {

		std::size_t idx = 0;

		for( uint16_t address : symbol_lists[kind] ) {
			if( address_label.find( address ) == address_label.end() ) {
				std::string name = std::string( prefixes[kind] ) + 	std::to_string(idx);
				address_label.insert( std::make_pair( address, name ));
				++idx;
			}
		}
	}
	sorted = true;
}

std::string DisasmSymbolTable::get_label( uint16_t address ) const
{
	assert( sorted );

	if( auto it = address_label.find( address); it != address_label.end() )
		return it->second;

	return "";
}
