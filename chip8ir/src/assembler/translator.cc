/*
 * instruction_generator.cc Copyright 2026 Alwin Leerling dna.leerling@gmail.com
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

#include "assembler/translator.h"
#include "assembler/expression.h"

#include <unordered_map>
#include <functional>

namespace {

	using InstructionGenerator = std::unordered_map< std::string, std::function<Instruction( const ASTInstruction&, const ASMSymbols& )> >;

	bool is_identifier( const ASTExpression& expr, std::string content )
	{
		if( !std::holds_alternative<ASTIdentifierExpr>(expr.expression) )
			return false;

		const auto& identifier = std::get<ASTIdentifierExpr>(expr.expression).text;
		return !identifier.empty() && content == identifier;
	}

	bool is_special_identifier( const ASTExpression& expr )
	{
		std::vector<std::string> exceptions = { "K", "DT", "ST", "F", "B", "[I]","I" };

		for( const auto& exception : exceptions )
			if( is_identifier(expr, exception ) )
				return true;

		return false;
	}

	void require_operand_count( const ASTInstruction& instruction, std::size_t expected )
	{
		if (instruction.operands.size() != expected)
			throw std::runtime_error(
				"Incorrect operand count for " + instruction.mnemonic);
	}

	bool is_register( const ASTExpression& expr, const ASMSymbols &symbols )
	{
		if( std::holds_alternative<ASTRegisterExpr>(expr.expression) )
			return true;

		if( std::holds_alternative<ASTIdentifierExpr>(expr.expression) && !is_special_identifier(expr) ) {
			auto val = evaluate_expression( expr, symbols );

			return std::holds_alternative<RegisterSymbol>(val);
		}

		return false;
	}

	Reg parse_reg( const ASTExpression& expr, const ASMSymbols &symbols )
	{
		if( std::holds_alternative<ASTRegisterExpr>(expr.expression) )
			return Reg{ static_cast<uint8_t>( std::get<ASTRegisterExpr>(expr.expression).value ) };

		if( std::holds_alternative<ASTIdentifierExpr>(expr.expression) && !is_special_identifier(expr) ) {
			auto val = evaluate_expression( expr, symbols );

			if( std::holds_alternative<RegisterSymbol>(val) )
				return Reg{ static_cast<uint8_t>(std::get<RegisterSymbol>(val).value) };
		}

		throw std::runtime_error("Expected register");
	}

	Addr parse_addr( const ASTExpression& expr, const ASMSymbols &symbols )
	{
		auto symbol = evaluate_expression( expr, symbols );

		if( !std::holds_alternative<NumberSymbol>(symbol) )
			throw std::runtime_error("An address needs to resolve to a number");

		uint16_t addr = std::get<NumberSymbol>(symbol).value;

		if (addr > 0xFFF)
			throw std::runtime_error("Address out of range");

		return Addr{ addr };
	}

	Imm parse_imm( const ASTExpression& expr, const ASMSymbols &symbols )
	{
		auto symbol = evaluate_expression( expr, symbols );

		if( !std::holds_alternative<NumberSymbol>(symbol) )
			throw std::runtime_error("An immediate needs to resolve to a number");

		uint16_t immediate = std::get<NumberSymbol>(symbol).value;
		if (immediate > 0xFF)
			throw std::runtime_error("Immediate out of range");

		return Imm{ static_cast<uint8_t>(immediate) };
	}

	Nibble parse_nibble( const ASTExpression& expr, const ASMSymbols &symbols )
	{
		auto symbol = evaluate_expression( expr, symbols );

		if( !std::holds_alternative<NumberSymbol>(symbol) )
			throw std::runtime_error("A nibble needs to resolve to a number");

		uint16_t nibble = std::get<NumberSymbol>(symbol).value;
		if (nibble > 0xF)
			throw std::runtime_error("Nibble out of range");

		return Nibble{ static_cast<uint8_t>(nibble) };
	}

	const InstructionGenerator& get_instruction_generators()
	{
		static const InstructionGenerator generators =
		{
			{ "CLS",  []( const ASTInstruction &/*ast_inst*/, const ASMSymbols &/*symbols*/ ) {
				return Instruction::make_clear();
			} },

			{ "RET",  []( const ASTInstruction &/*ast_inst*/, const ASMSymbols &/*symbols*/ ) {
				return Instruction::make_return();
			} },

			{ "CALL", []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 1 );
				return Instruction::make_call( parse_addr( ast_inst.operands[0], symbols ));
			} },

			{ "OR",   []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 2 );
				return Instruction::make_or( parse_reg( ast_inst.operands[0], symbols ), parse_reg( ast_inst.operands[1], symbols ));
			} },

			{ "AND",  []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 2 );
				return Instruction::make_and( parse_reg( ast_inst.operands[0], symbols ), parse_reg( ast_inst.operands[1], symbols ));
			} },

			{ "XOR",  []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 2 );
				return Instruction::make_xor( parse_reg( ast_inst.operands[0], symbols ), parse_reg( ast_inst.operands[1], symbols ));
			} },

			{ "SUB",  []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 2 );
				return Instruction::make_sub( parse_reg( ast_inst.operands[0], symbols ), parse_reg( ast_inst.operands[1], symbols ));
			} },

			{ "SHR",  []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 2 );
				return Instruction::make_shift_right( parse_reg( ast_inst.operands[0], symbols ), parse_reg( ast_inst.operands[1], symbols ));
			} },

			{ "SUBN", []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 2 );
				return Instruction::make_subn( parse_reg( ast_inst.operands[0], symbols ), parse_reg( ast_inst.operands[1], symbols ));
			} },

			{ "SHL",  []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 2 );
				return Instruction::make_shift_left( parse_reg( ast_inst.operands[0], symbols ), parse_reg( ast_inst.operands[1], symbols ));
			} },

			{ "RND",  []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 2 );
				return Instruction::make_rnd( parse_reg( ast_inst.operands[0], symbols ), parse_imm( ast_inst.operands[1], symbols ) );
			} },

			{ "DRW",  []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 3 );
				return Instruction::make_drw( parse_reg( ast_inst.operands[0], symbols ), parse_reg( ast_inst.operands[1], symbols ), parse_nibble( ast_inst.operands[2], symbols ));
			} },

			{ "SKP",  []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 1 );
				return Instruction::make_skip_if_key( parse_reg( ast_inst.operands[0], symbols ) );
			} },

			{ "SKNP", []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 1 );
				return Instruction::make_skip_not_key( parse_reg( ast_inst.operands[0], symbols ) );
			} },

			{ "SNE",  []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 2 );
				return ( is_register( ast_inst.operands[1], symbols ) ) ?
					Instruction::make_skip_neq( parse_reg( ast_inst.operands[0], symbols ), parse_reg( ast_inst.operands[1], symbols ) ) :
					Instruction::make_skip_neq( parse_reg( ast_inst.operands[0], symbols ), parse_imm( ast_inst.operands[1], symbols ) );
			} },

			{ "SE", []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {
				require_operand_count( ast_inst, 2 );
				return ( is_register( ast_inst.operands[1], symbols ) ) ?
					Instruction::make_skip_eq( parse_reg( ast_inst.operands[0], symbols ), parse_reg( ast_inst.operands[1], symbols ) ) :
					Instruction::make_skip_eq( parse_reg( ast_inst.operands[0], symbols ), parse_imm( ast_inst.operands[1], symbols ) );
			} },

			{ "JP", []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {

				if( ast_inst.operands.empty() )
					throw std::runtime_error("Need at least one operand in JP statement");

				if( is_register(ast_inst.operands[0], symbols) ) {

					require_operand_count( ast_inst, 2 );

					if( parse_reg( ast_inst.operands[0], symbols ) != Reg{0} )
						throw std::runtime_error("JP indexed has to be from V0");

					return Instruction::make_jump_indexed( parse_addr( ast_inst.operands[1], symbols ));
				}

				require_operand_count( ast_inst, 1 );
				return Instruction::make_jump( parse_addr( ast_inst.operands[0], symbols ));
			} },

			{ "ADD", []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {

				require_operand_count( ast_inst, 2 );

				if( is_identifier( ast_inst.operands[0], "I" ) ) return Instruction::make_add_i( parse_reg( ast_inst.operands[1], symbols ) );

				return ( is_register( ast_inst.operands[1], symbols ) ) ?
					Instruction::make_add( parse_reg( ast_inst.operands[0], symbols ), parse_reg( ast_inst.operands[1], symbols ) ) :
					Instruction::make_add( parse_reg( ast_inst.operands[0], symbols ), parse_imm( ast_inst.operands[1], symbols ));
			} },
			{ "LD", []( const ASTInstruction &ast_inst, const ASMSymbols &symbols ) {

				require_operand_count( ast_inst, 2 );

				if( is_register( ast_inst.operands[0], symbols ) ) {

					if( is_identifier( ast_inst.operands[1], "K"   ) ) return Instruction::make_store_key( parse_reg( ast_inst.operands[0], symbols) );
					if( is_identifier( ast_inst.operands[1], "DT"  ) ) return Instruction::make_store_delay_timer( parse_reg( ast_inst.operands[0], symbols) );
					if( is_identifier( ast_inst.operands[1], "[I]" ) ) return Instruction::make_load_regs( parse_reg( ast_inst.operands[0], symbols) );

					return( is_register( ast_inst.operands[1], symbols ) ) ?
						Instruction::make_ld( parse_reg( ast_inst.operands[0], symbols ), parse_reg( ast_inst.operands[1], symbols ) ) :
						Instruction::make_ld( parse_reg( ast_inst.operands[0], symbols ), parse_imm( ast_inst.operands[1], symbols ) );
				}

				if( is_identifier( ast_inst.operands[0], "DT"  ) ) return Instruction::make_load_delay_timer( parse_reg( ast_inst.operands[1], symbols) );
				if( is_identifier( ast_inst.operands[0], "ST"  ) ) return Instruction::make_load_sound_timer( parse_reg( ast_inst.operands[1], symbols) );
				if( is_identifier( ast_inst.operands[0], "F"   ) ) return Instruction::make_sprite_for( parse_reg( ast_inst.operands[1], symbols) );
				if( is_identifier( ast_inst.operands[0], "B"   ) ) return Instruction::make_bcd( parse_reg( ast_inst.operands[1], symbols) );
				if( is_identifier( ast_inst.operands[0], "[I]" ) ) return Instruction::make_save_regs( parse_reg( ast_inst.operands[1], symbols ) );
				if( is_identifier( ast_inst.operands[0], "I"   ) ) return Instruction::make_ld_i( parse_addr( ast_inst.operands[1], symbols) );

				throw std::runtime_error("Invalid LD form");
			} },
		};

		return generators;
	}
} // namespace

Instruction translate( const ASTInstruction& instruction, const ASMSymbols& symbols )
{
    static const auto& generators = get_instruction_generators();

    if( auto entry = generators.find(instruction.mnemonic); entry != generators.end() )
	    return entry->second(instruction, symbols);

    throw std::runtime_error( "Unknown mnemonic: " + instruction.mnemonic );
}
