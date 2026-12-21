/*
 * unit_assembler_symbols.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "assembler/symbols.h"

TEST(UnitAssemblerSymbols, DefineLabel)
{
	ASMSymbols asm_symbols;

	asm_symbols.define_label("start", 0x200);

	EXPECT_EQ(std::get<NumberSymbol>(asm_symbols.get_value("start")).value, 0x200);

	auto symbols = asm_symbols.build_table();

	EXPECT_EQ(symbols.get_label(0x200), "start");
}

TEST(UnitAssemblerSymbols, DefineConstant)
{
	ASMSymbols asm_symbols;

	asm_symbols.define_constant("SCREEN_WIDTH", NumberSymbol{64});

	EXPECT_EQ(std::get<NumberSymbol>(asm_symbols.get_value("SCREEN_WIDTH")).value, 64 );
}

TEST(UnitAssemblerSymbols, DefineMultipleLabels)
{
	ASMSymbols asm_symbols;

	asm_symbols.define_label("start", 0x200);
	asm_symbols.define_label("loop", 0x208);

	EXPECT_EQ(std::get<NumberSymbol>(asm_symbols.get_value("start")).value, 0x200);
	EXPECT_EQ(std::get<NumberSymbol>(asm_symbols.get_value("loop")).value, 0x208);

	auto symbols = asm_symbols.build_table();

	EXPECT_EQ(symbols.get_label(0x200), "start");
	EXPECT_EQ(symbols.get_label(0x208), "loop");
}

TEST(UnitAssemblerSymbols, DefineMultipleConstants)
{
	ASMSymbols asm_symbols;

	asm_symbols.define_constant("X_POS", NumberSymbol{10});
	asm_symbols.define_constant("Y_POS", NumberSymbol{20});

	EXPECT_EQ(std::get<NumberSymbol>(asm_symbols.get_value("X_POS")).value, 10);
	EXPECT_EQ(std::get<NumberSymbol>(asm_symbols.get_value("Y_POS")).value, 20);
}

TEST(UnitAssemblerSymbols, LabelAndConstantCanCoexist)
{
	ASMSymbols asm_symbols;

	asm_symbols.define_label("start", 0x200);
	asm_symbols.define_constant("SCREEN_WIDTH", NumberSymbol{64});

	auto symbols = asm_symbols.build_table();

	EXPECT_EQ(std::get<NumberSymbol>(asm_symbols.get_value("start")).value, 0x200);
	EXPECT_EQ(symbols.get_label(0x200), "start");
	EXPECT_EQ(std::get<NumberSymbol>(asm_symbols.get_value("SCREEN_WIDTH")).value, 64);
}

TEST(UnitAssemblerSymbols, MissingLabelReturnsEmptyString)
{
	ASMSymbols asm_symbols;

	auto symbols = asm_symbols.build_table();

	EXPECT_EQ(symbols.get_label(0x200), "");
}

TEST(UnitAssemblerSymbols, MissingSymbolReturnsSentinel)
{
	const ASMSymbols asm_symbols;

	EXPECT_THROW(asm_symbols.get_value("missing"), std::runtime_error);
}

TEST(UnitAssemblerSymbols, DuplicateLabelDoesNotOverwriteExistingDefinition)
{
	ASMSymbols asm_symbols;

	asm_symbols.define_label("start", 0x200);
	asm_symbols.define_label("start", 0x300);

	EXPECT_EQ(std::get<NumberSymbol>(asm_symbols.get_value("start")).value, 0x200);

	auto symbols = asm_symbols.build_table();

	EXPECT_EQ(symbols.get_label(0x200), "start");
	EXPECT_EQ(symbols.get_label(0x300), "");
}

TEST(UnitAssemblerSymbols, DuplicateConstantDoesNotOverwriteExistingDefinition)
{
	ASMSymbols asm_symbols;

	asm_symbols.define_constant("SCREEN_WIDTH", NumberSymbol{64});
	asm_symbols.define_constant("SCREEN_WIDTH", NumberSymbol{128});

	EXPECT_EQ(std::get<NumberSymbol>(asm_symbols.get_value("SCREEN_WIDTH")).value, 64);
}
