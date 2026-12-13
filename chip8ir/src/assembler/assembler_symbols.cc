/*
 * assembler_symbols.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "assembler/assembler_symbols.h"

#include <stdexcept>

void AssemblerSymbols::define_label( std::string name, uint16_t address )
{
	table.define_label( name, address );
}

void AssemblerSymbols::define_constant( std::string name, uint16_t value )
{
	if( constants.find( name) != constants.end() )
		return;

	constants.insert( std::make_pair( name, value ));
}

uint16_t AssemblerSymbols::get_value( const std::string& name ) const
{
	if( auto it = constants.find( name); it != constants.end() )
		return it->second;

	uint16_t address = table.get_address( name );
	if( address != (uint16_t)-1 )
		return address;

	throw std::runtime_error("Undefined symbol: " + name);
}
