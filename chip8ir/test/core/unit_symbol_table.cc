/*
 * unit_symbol_table.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include <sstream>

#include "core/program_image.h"

#include "serialisers/symbols_serialiser.h"

TEST(UnitSymbolTable, define_label_returns_true_for_new_symbol)
{
    SymbolTable symbols;

    EXPECT_TRUE(symbols.define_label("START", 0x200));
}

TEST(UnitSymbolTable, define_label_rejects_duplicate_name)
{
    SymbolTable symbols;

    EXPECT_TRUE(symbols.define_label("START", 0x200));
    EXPECT_FALSE(symbols.define_label("START", 0x300));

    EXPECT_EQ(symbols.get_address("START"), 0x200);
}

TEST(UnitSymbolTable, define_label_rejects_duplicate_address)
{
    SymbolTable symbols;

    EXPECT_TRUE(symbols.define_label("START", 0x200));
    EXPECT_FALSE(symbols.define_label("MAIN", 0x200));

    EXPECT_EQ(symbols.get_label(0x200), "START");
    EXPECT_EQ(symbols.get_address("MAIN"), static_cast<uint16_t>(-1));
}

TEST(UnitSymbolTable, get_label_returns_correct_label)
{
    SymbolTable symbols;

    symbols.define_label("START", 0x200);
    symbols.define_label("MAIN", 0x300);

    EXPECT_EQ(symbols.get_label(0x200), "START");
    EXPECT_EQ(symbols.get_label(0x300), "MAIN");
}

TEST(UnitSymbolTable, get_address_returns_correct_address)
{
    SymbolTable symbols;

    symbols.define_label("START", 0x200);
    symbols.define_label("MAIN", 0x300);

    EXPECT_EQ(symbols.get_address("START"), 0x200);
    EXPECT_EQ(symbols.get_address("MAIN"), 0x300);
}

TEST(UnitSymbolTable, unknown_address_returns_empty)
{
    SymbolTable symbols;

    symbols.define_label("START", 0x200);

    EXPECT_EQ(symbols.get_label(0x201), "");
}

TEST(UnitSymbolTable, unknown_name_returns_invalid_address)
{
    SymbolTable symbols;

    symbols.define_label("START", 0x200);

    EXPECT_EQ(symbols.get_address("UNKNOWN"), static_cast<uint16_t>(-1));
}

TEST(UnitSymbolTable, read_symbols_loads_labels)
{
    SymbolTable symbols;
    std::istringstream input(
        "0200 START\n"
        "0300 MAIN\n"
        "0400 DRAW\n"
    );
    std::ostringstream errors;

    symbols_reader(input, errors, symbols);

    EXPECT_EQ(symbols.get_label(0x200), "START");
    EXPECT_EQ(symbols.get_label(0x300), "MAIN");
    EXPECT_EQ(symbols.get_label(0x400), "DRAW");
    EXPECT_TRUE(errors.str().empty());
}

TEST(UnitSymbolTable, read_symbols_ignores_empty_lines)
{
    SymbolTable symbols;
    std::istringstream input(
        "0200 START\n"
        "\n"
        "0300 MAIN\n"
    );
    std::ostringstream errors;

    symbols_reader(input, errors, symbols);

    EXPECT_EQ(symbols.get_label(0x200), "START");
    EXPECT_EQ(symbols.get_label(0x300), "MAIN");
    EXPECT_TRUE(errors.str().empty());
}

TEST(UnitSymbolTable, read_symbols_ignores_full_line_comments)
{
    SymbolTable symbols;
    std::istringstream input(
        "# Program entry point\n"
        "0200 START\n"
        "# Main routine\n"
        "0300 MAIN\n"
    );
    std::ostringstream errors;

    symbols_reader(input, errors, symbols);

    EXPECT_EQ(symbols.get_label(0x200), "START");
    EXPECT_EQ(symbols.get_label(0x300), "MAIN");
    EXPECT_TRUE(errors.str().empty());
}

TEST(UnitSymbolTable, read_symbols_accepts_inline_comments)
{
    SymbolTable symbols;
    std::istringstream input(
        "0200 START # Program entry point\n"
        "0300 MAIN # Main routine\n"
    );
    std::ostringstream errors;

    symbols_reader(input, errors, symbols);

    EXPECT_EQ(symbols.get_label(0x200), "START");
    EXPECT_EQ(symbols.get_label(0x300), "MAIN");
    EXPECT_TRUE(errors.str().empty());
}

TEST(UnitSymbolTable, read_symbols_reports_malformed_line)
{
    SymbolTable symbols;
    std::istringstream input(
        "0200 START\n"
        "INVALID\n"
        "0300 MAIN\n"
    );
    std::ostringstream errors;

    symbols_reader(input, errors, symbols);

    EXPECT_EQ(symbols.get_label(0x200), "START");
    EXPECT_EQ(symbols.get_label(0x300), "MAIN");
    EXPECT_EQ(errors.str(), "Symbol parsing error on line 2\n");
}

TEST(UnitSymbolTable, read_symbols_reports_duplicate_symbols)
{
    SymbolTable symbols;
    std::istringstream input(
        "0200 START\n"
        "0300 MAIN\n"
        "0400 START\n"
        "0300 DRAW\n"
    );
    std::ostringstream errors;

    symbols_reader(input, errors, symbols);

    EXPECT_EQ(symbols.get_label(0x200), "START");
    EXPECT_EQ(symbols.get_label(0x300), "MAIN");
    EXPECT_EQ(symbols.get_label(0x400), "");

    EXPECT_EQ(errors.str(),
        "Duplicate symbol on line 3\n"
        "Duplicate symbol on line 4\n");
}

TEST(UnitSymbolTable, read_symbols_warns_about_unexpected_text)
{
    SymbolTable symbols;
    std::istringstream input(
        "0200 START unexpected\n"
    );
    std::ostringstream errors;

    symbols_reader(input, errors, symbols);

    EXPECT_EQ(symbols.get_label(0x200), "START");
    EXPECT_EQ(errors.str(), "Warning: unexpected text on line 1\n");
}

TEST(UnitSymbolTable, write_symbols_outputs_labels)
{
    SymbolTable symbols;
    symbols.define_label("START", 0x200);
    symbols.define_label("MAIN", 0x300);

    std::ostringstream output;

    symbols_writer(output, symbols);

    EXPECT_EQ(output.str(),
        "0200 START\n"
        "0300 MAIN\n");
}

TEST(UnitSymbolTable, write_symbols_sorts_by_address)
{
    SymbolTable symbols;
    symbols.define_label("DRAW", 0x400);
    symbols.define_label("START", 0x200);
    symbols.define_label("MAIN", 0x300);

    std::ostringstream output;

    symbols_writer(output, symbols);

    EXPECT_EQ(output.str(),
        "0200 START\n"
        "0300 MAIN\n"
        "0400 DRAW\n");
}

TEST(UnitSymbolTable, write_symbols_uses_uppercase_hex)
{
    SymbolTable symbols;
    symbols.define_label("TEST", 0x2ABC);

    std::ostringstream output;

    symbols_writer(output, symbols);

    EXPECT_EQ(output.str(), "2ABC TEST\n");
}

TEST(UnitSymbolTable, write_symbols_on_empty_table_produces_empty_output)
{
    SymbolTable symbols;
    std::ostringstream output;

    symbols_writer(output, symbols);

    EXPECT_TRUE(output.str().empty());
}

TEST(UnitSymbolTable, symbols_survive_write_and_read)
{
    SymbolTable original;
    original.define_label("START", 0x200);
    original.define_label("MAIN", 0x300);
    original.define_label("DRAW", 0xABC);

    std::stringstream file;
    symbols_writer(file, original);

    SymbolTable loaded;
    std::ostringstream errors;
    symbols_reader(file, errors, loaded);

    EXPECT_TRUE(errors.str().empty());

    EXPECT_EQ(loaded.get_label(0x200), "START");
    EXPECT_EQ(loaded.get_label(0x300), "MAIN");
    EXPECT_EQ(loaded.get_label(0xABC), "DRAW");
}