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

#include "disassembler/symbols.h"

TEST(UnitDASMSymbols, add_single_target)
{
    DASMSymbols symbols(nullptr);

    symbols.define_label( JUMP, 0x234 );

    EXPECT_EQ(symbols.build_table().get_label(0x234), "LABEL0");
}

TEST(UnitDASMSymbols, multiple_targets_same_kind)
{
    DASMSymbols symbols(nullptr);

    symbols.define_label( SUBROUTINE, 0x300 );
    symbols.define_label( SUBROUTINE, 0x200 );
    symbols.define_label( SUBROUTINE, 0x280 );

    EXPECT_EQ(symbols.build_table().get_label(0x200), "FUNC0");
    EXPECT_EQ(symbols.build_table().get_label(0x280), "FUNC1");
    EXPECT_EQ(symbols.build_table().get_label(0x300), "FUNC2");
}

TEST(UnitDASMSymbols, duplicate_targets_are_removed)
{
    DASMSymbols symbols(nullptr);

    symbols.define_label( JUMP, 0x234 );
    symbols.define_label( JUMP, 0x234 );
    symbols.define_label( JUMP, 0x234 );

    EXPECT_EQ(symbols.build_table().get_label(0x234), "LABEL0");
}

TEST(UnitDASMSymbols, subroutine_takes_precedence_over_jump)
{
    DASMSymbols symbols(nullptr);

    symbols.define_label( JUMP, 0x400 );
    symbols.define_label( SUBROUTINE, 0x400 );

    EXPECT_EQ(symbols.build_table().get_label(0x400), "FUNC0"); // SUBROUTINE checked first?
}

TEST(UnitDASMSymbols, previous_added_labels_are_not_lost_on_new_build)
{
    DASMSymbols symbols(nullptr);

    symbols.define_label( SUBROUTINE, 0x400 );

    EXPECT_EQ(symbols.build_table().get_label(0x400), "FUNC0");

    symbols.define_label( I_TARGET, 0x500 );

    EXPECT_EQ(symbols.build_table().get_label(0x400), "FUNC0");
    EXPECT_EQ(symbols.build_table().get_label(0x500), "DATA0");
}

TEST(UnitDASMSymbols, jump_is_overwritte_by_subroutine_on_new_build)
{
    DASMSymbols symbols(nullptr);

    symbols.define_label( JUMP, 0x400 );

    EXPECT_EQ(symbols.build_table().get_label(0x400), "LABEL0");

    symbols.define_label( SUBROUTINE, 0x400 );

    EXPECT_EQ(symbols.build_table().get_label(0x400), "FUNC0");
}

TEST(UnitDASMSymbols, skipped_addresses_do_not_consume_indices)
{
    DASMSymbols symbols(nullptr);

    symbols.define_label(I_TARGET, 0x400);
    symbols.define_label(I_TARGET, 0x500);

    symbols.define_label(SUBROUTINE, 0x400);
    symbols.define_label(SUBROUTINE, 0x600);

    EXPECT_EQ(symbols.build_table().get_label(0x400), "DATA0");
    EXPECT_EQ(symbols.build_table().get_label(0x500), "DATA1");
    EXPECT_EQ(symbols.build_table().get_label(0x600), "FUNC0");
}

TEST(UnitDASMSymbols, duplicate_addresses_do_not_create_duplicate_labels)
{
    DASMSymbols symbols(nullptr);

    symbols.define_label(I_TARGET, 0x400);
    symbols.define_label(I_TARGET, 0x400);
    symbols.define_label(I_TARGET, 0x500);

    EXPECT_EQ(symbols.build_table().get_label(0x400), "DATA0");
    EXPECT_EQ(symbols.build_table().get_label(0x500), "DATA1");
}

TEST(UnitDASMSymbols, passed_labels_are_preserved)
{
	IRSymbolTable fixed_symbols;
	fixed_symbols.define_label( "start", 0x200 );

    DASMSymbols symbols(&fixed_symbols);

    symbols.define_label( JUMP, 0x400 );
    symbols.define_label( SUBROUTINE, 0x400 );

    EXPECT_EQ(symbols.build_table().get_label(0x200), "start");
}

TEST(UnitDASMSymbols, passed_labels_are_not_overwritten)
{
	IRSymbolTable fixed_symbols;
	fixed_symbols.define_label( "start", 0x200 );

    DASMSymbols symbols(&fixed_symbols);

    symbols.define_label( JUMP, 0x200 );
    symbols.define_label( I_TARGET, 0x400 );

    EXPECT_EQ(symbols.build_table().get_label(0x200), "start");
    EXPECT_EQ(symbols.build_table().get_label(0x400), "DATA0");
}

TEST(UnitDASMSymbols, passed_labels_are_not_overwritten_by_any_kind)
{
    IRSymbolTable fixed_symbols;
    fixed_symbols.define_label("start", 0x200);

    DASMSymbols symbols(&fixed_symbols);

    symbols.define_label(I_TARGET, 0x200);
    symbols.define_label(SUBROUTINE, 0x200);
    symbols.define_label(JUMP, 0x200);

    EXPECT_EQ(symbols.build_table().get_label(0x200), "start");
}

TEST(UnitDASMSymbols, passed_labels_survive_multiple_builds)
{
    IRSymbolTable fixed_symbols;
    fixed_symbols.define_label("start", 0x200);

    DASMSymbols symbols(&fixed_symbols);

    symbols.define_label(JUMP, 0x400);
    symbols.build_table();

    symbols.define_label(I_TARGET, 0x500);
    symbols.build_table();

    EXPECT_EQ(symbols.build_table().get_label(0x200), "start");
    EXPECT_EQ(symbols.build_table().get_label(0x400), "LABEL0");
    EXPECT_EQ(symbols.build_table().get_label(0x500), "DATA0");
}
