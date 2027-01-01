/*
 * int_symbol_collector.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "assembler/generator.h"
#include <assembler/symbols.h>
#include <assembler/loader.h>
#include <assembler/tokeniser.h>
#include <assembler/parser.h>

namespace {

	ASMSymbols symbols_builder( const std::string& input )
	{
		std::stringstream is( input );

		return collect_symbols(
				parse_tokens(
					tokenise_assembly(
						load_assembly_source( is )
					)
				)
		);
	}

} // namespace


TEST(IntSymbolCollector, InstructionAdvancesAddressByTwo)
{
	const ASMSymbols symbols = symbols_builder(
R"(
		NOP
next:
)"
	);

    EXPECT_EQ(std::get<NumberSymbol>(symbols.get_value("next")).value, 0x202);
}

TEST(IntSymbolCollector, ByteDirectiveAdvancesAddressByByteCount)
{
	const ASMSymbols symbols = symbols_builder(
R"(
	.DB 0x01, 0x02, 0x03
after_data:
)"
	);

    EXPECT_EQ(std::get<NumberSymbol>(symbols.get_value("after_data")).value, 0x203);
}

TEST(IntSymbolCollector, OriginDirectiveChangesAddress)
{
	const ASMSymbols symbols = symbols_builder(
R"(
	.ORG 0x300
start:
)"
	);

    EXPECT_EQ(std::get<NumberSymbol>(symbols.get_value("start")).value, 0x300);
}

TEST(IntSymbolCollector, EquDefinesConstant)
{
	const ASMSymbols symbols = symbols_builder(
R"(
	SCREEN EQU 0xF00
)"
	);

    EXPECT_EQ(std::get<NumberSymbol>(symbols.get_value("SCREEN")).value, 0xF00);
}

TEST(IntSymbolCollector, EquDefinesRegister)
{
	const ASMSymbols symbols = symbols_builder(
R"(
PLAYER_X EQU VF
)"
	);

    EXPECT_EQ(std::get<RegisterSymbol>(symbols.get_value("PLAYER_X")).value, 0xF);
}

TEST(IntSymbolCollector, LabelIsAssignedBeforeElementAdvancesAddress)
{
	const ASMSymbols symbols = symbols_builder(
R"(
entry:
)"
	);

    EXPECT_EQ(std::get<NumberSymbol>(symbols.get_value("entry")).value, 0x200);
}

TEST(IntSymbolCollector, TracksAddressesAcrossInstructionsAndData)
{
	const ASMSymbols symbols = symbols_builder(
R"(
		CLS
data:	.DB 0x11, 0x22
next:
)"
	);

    EXPECT_EQ(std::get<NumberSymbol>(symbols.get_value("data")).value, 0x202);
    EXPECT_EQ(std::get<NumberSymbol>(symbols.get_value("next")).value, 0x204);
}

TEST(IntSymbolCollector, OriginDirectiveChangesSubsequentLabelAddress)
{
	const ASMSymbols symbols = symbols_builder(
R"(
			.ORG 0x300

at_origin:
)"
	);

    EXPECT_EQ(std::get<NumberSymbol>(symbols.get_value("at_origin")).value, 0x300);
}

TEST(IntSymbolCollector, ConstantCanBeUsedByLaterOriginDirective)
{
	const ASMSymbols symbols = symbols_builder(
R"(
start EQU 0x320
	.ORG start
target:
)"
	);

    EXPECT_EQ(std::get<NumberSymbol>(symbols.get_value("start")).value, 0x320);
    EXPECT_EQ(std::get<NumberSymbol>(symbols.get_value("target")).value, 0x320);
}

TEST(IntSymbolCollector, CannotForwardReferenceConstants)
{
	EXPECT_THROW( symbols_builder(
R"(
start EQU target
	.ORG 0x340
target:
)"
	), std::runtime_error );
}
