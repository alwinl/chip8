/*
 * targets_test.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

// #include "ir/chip8ir.h"
#include "disassembler/disassembler_symbols.h"

TEST(UnitSymbolTable, add_single_target)
{
    DisassemblerSymbols symbols;

    symbols.define_label( JUMP, 0x234 );

    EXPECT_EQ(symbols.build_table().get_label(0x234), "LABEL0");
}

TEST(UnitSymbolTable, multiple_targets_same_kind)
{
    DisassemblerSymbols symbols;

    symbols.define_label( SUBROUTINE, 0x300 );
    symbols.define_label( SUBROUTINE, 0x200 );
    symbols.define_label( SUBROUTINE, 0x280 );

    EXPECT_EQ(symbols.build_table().get_label(0x200), "FUNC0");
    EXPECT_EQ(symbols.build_table().get_label(0x280), "FUNC1");
    EXPECT_EQ(symbols.build_table().get_label(0x300), "FUNC2");
}

TEST(UnitSymbolTable, duplicate_targets_are_removed)
{
    DisassemblerSymbols symbols;

    symbols.define_label( JUMP, 0x234 );
    symbols.define_label( JUMP, 0x234 );
    symbols.define_label( JUMP, 0x234 );

    EXPECT_EQ(symbols.build_table().get_label(0x234), "LABEL0");
}

TEST(UnitSymbolTable, subroutine_takes_precedence_over_jump)
{
    DisassemblerSymbols symbols;

    symbols.define_label( JUMP, 0x400 );
    symbols.define_label( SUBROUTINE, 0x400 );

    EXPECT_EQ(symbols.build_table().get_label(0x400), "FUNC0"); // SUBROUTINE checked first?
}
