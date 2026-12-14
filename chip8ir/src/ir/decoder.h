/*
 * decoder.h Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include <cstdint>
#include <vector>
#include <array>

#include "ir/chip8instruction.h"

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

DecodeResult decode(uint16_t address, uint16_t opcode );
