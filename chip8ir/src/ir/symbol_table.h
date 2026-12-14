/*
 * symbol_table.h Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#pragma once

#include <string>
#include <istream>
#include <unordered_map>
#include <cstdint>

class ILabelResolver
{
public:
	virtual ~ILabelResolver() = default;

	virtual std::string get_label( uint16_t address ) const = 0;
};

class SymbolTable : public ILabelResolver
{
public:
	void define_label( std::string name, uint16_t address );

	std::string get_label( uint16_t address ) const override;
	uint16_t get_address(const std::string& name) const;

	void read_symbols( std::istream& is );
	void write_symbols( std::ostream& os );

private:
    std::unordered_map<uint16_t, std::string> address_label;
    std::unordered_map<std::string, uint16_t> label_address;
};
