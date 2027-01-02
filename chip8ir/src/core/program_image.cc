 /*
  * program_image.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "core/program_image.h"

#include <iostream>
#include <utility>
#include <algorithm>
#include <cassert>
#include <variant>
#include <iomanip>
#include <vector>
#include <sstream>

bool SymbolTable::define_label( std::string name, uint16_t address )
{
	if( label_address.find( name) != label_address.end() || address_label.find( address ) != address_label.end() )
		return false;

	address_label.insert( std::make_pair( address, name ));
	label_address.insert( std::make_pair( name, address ));

	return true;
}

std::string SymbolTable::label( uint16_t address ) const
{
	if( auto it = address_label.find( address); it != address_label.end() )
		return it->second;

	return "";
}

uint16_t SymbolTable::address(const std::string& name) const
{
	if( auto it = label_address.find( name ); it != label_address.end() )
		return it->second;

	return (uint16_t) -1;
}

std::vector<std::pair<uint16_t, std::string>> SymbolTable::symbols() const
{
	std::vector<std::pair<uint16_t, std::string>> symbols;

	for (const auto& [address, name] : address_label )
		symbols.emplace_back( std::make_pair( address, name ) );

	return symbols;
}

bool operator==( const SymbolTable& lhs, const SymbolTable& rhs )
{
	if (lhs.address_label.size() != rhs.address_label.size())
		return false;

	for (const auto& [lhs_address, lhs_name] : lhs.address_label ) {
		std::string rhs_name = rhs.label( lhs_address );
		if( rhs_name.empty() || (lhs_name != rhs_name) )
			return false;
	}

	return true;
}

bool operator==( const CodeElement& lhs, const CodeElement& rhs )
{
	if( lhs.address != rhs.address )
		return false;

	if( lhs.instruction != rhs.instruction )
		return false;

	return true;
}

bool operator==( const DataElement& lhs, const DataElement& rhs )
{
	if( lhs.address != rhs.address )
		return false;

	if( lhs.bytes.size() != rhs.bytes.size() )
		return false;

	for( std::size_t i = 0; i < lhs.bytes.size(); ++i )
		if( lhs.bytes[i] != rhs.bytes[i] )
			return false;

	return true;
}

bool operator==( const ProgramElement& lhs, const ProgramElement& rhs )
{
    return std::visit( []( const auto& lhs, const auto& rhs ) -> bool
		{
			using L = std::decay_t<decltype(lhs)>;
			using R = std::decay_t<decltype(rhs)>;

			if constexpr (!std::is_same_v<L,R>)
				return false;
			else
				return lhs == rhs;
		}, lhs, rhs
	);
}

bool operator==( const ProgramElements& lhs, const ProgramElements& rhs )
{
	if( lhs.size() != rhs.size() )
		return false;

	for( std::size_t i = 0; i < lhs.size(); ++i )
		if( lhs[i] != rhs[i] )
			return false;

	return true;
}

bool operator==( const ProgramImage& lhs, const ProgramImage& rhs )
{
	if( lhs.program_name != rhs.program_name )
		return false;

    if( lhs.entry_point != rhs.entry_point )
		return false;

	if( lhs.elements != rhs.elements )
		return false;

	if( lhs.symbols != rhs.symbols )
		return false;

	return true;
}

bool operator==( const ExecutableImage& lhs, const ExecutableImage& rhs )
{
    if( lhs.name != rhs.name )
		return false;

    if( lhs.load_address != rhs.load_address )
		return false;

    if( lhs.entry_point != rhs.entry_point )
		return false;

    if( lhs.contents != rhs.contents )
		return false;

	if( lhs.symbols != rhs.symbols )
		return false;

	return true;
}
