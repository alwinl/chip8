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
    // exe_image.contents;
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
