#include "compiler.h"
#include <cctype>
#include <cstring>
#include <stdexcept>
#include <stack>
#include <string>
#include <vector>
#include <stdint.h>
#include <utility>

enum class TokenType { 
    Number, Comma, OBracket, CBracket, Operator, Variable, Function 
};

struct Token {
    TokenType type;
    std::string txt;
    int cnt_args = 0;
    
    Token(TokenType type, const std::string& txt) : type(type), txt(txt) {}
    Token(TokenType type, std::string&& txt) : type(type), txt(std::move(txt)) {}
};


long long Num(const std::string& txt) {
    size_t j = 0;
    bool negative = false;
    if (txt.size() > 0 && txt[0] == '-') {
        negative = true;
        ++j;
    }
    long long n = 0;
    long long power = 1;
    for (size_t i = 0; i < txt.size() - j; ++i) {
        n += (txt[txt.size() - i - 1] - '0') * power;
        power *= 10;
    }
    if (negative) {
        n *= (-1);
    }
    return n;
}


std::string DeleteSpaces(const std::string& expression) {
    std::string ans;
    for (size_t i = 0; i < expression.size(); ++i) {
        if (!std::isspace(static_cast<unsigned char>(expression[i]))) {
            ans += expression[i];
        }
    }
    return ans;
}

std::vector<Token> tokenize(const std::string& expression) {
    std::vector<Token> ans;
    bool is_unary_context = true; 

    for (size_t i = 0; i < expression.size(); ) {
        char c = expression[i];

        if (std::isspace(static_cast<unsigned char>(c))) {
            ++i;
            continue;
        }

        if (std::isdigit(static_cast<unsigned char>(c))) {
            size_t j = i + 1;
            while (j < expression.size() && std::isdigit(static_cast<unsigned char>(expression[j]))) {
                ++j;
            }
            ans.emplace_back(TokenType::Number, expression.substr(i, j - i));
            i = j;
            is_unary_context = false;
        } 
        else if (std::isalpha(static_cast<unsigned char>(c)) || c == '_') {
            size_t j = i + 1;
            while (j < expression.size() && (std::isalnum(static_cast<unsigned char>(expression[j])) || expression[j] == '_')) {
                ++j;
            }
            std::string name = expression.substr(i, j - i);
            
            if (j < expression.size() && expression[j] == '(') {
                ans.emplace_back(TokenType::Function, name);
                is_unary_context = true;
            } else {
                ans.emplace_back(TokenType::Variable, name);
                is_unary_context = false;
            }
            i = j;
        } 
        else if (c == '(') {
            ans.emplace_back(TokenType::OBracket, "(");
            is_unary_context = true;
            ++i;
        } 
        else if (c == ')') {
            ans.emplace_back(TokenType::CBracket, ")");
            is_unary_context = false;
            ++i;
        } 
        else if (c == ',') {
            ans.emplace_back(TokenType::Comma, ",");
            is_unary_context = true;
            ++i;
        } 
        else if (c == '+' || c == '*' || c == '-') {
            if (c == '-' && is_unary_context) {
                ans.emplace_back(TokenType::Operator, "~"); 
            } else {
                ans.emplace_back(TokenType::Operator, std::string(1, c));
            }
            is_unary_context = true;
            ++i;
        } 
        else {
            throw std::invalid_argument(std::string("Unknown symbol: ") + c);
        }
    }
    return ans;
}

int GetOperatorPriority(const std::string& x) {
    if (x == "~") {
        return 3;
    }
    if (x == "*") {
        return 2;
    }
    return 1;              
}

std::vector<Token> ShuntingYard(const std::vector<Token>& tokens) {
    std::vector<Token> ans;
    std::stack<Token> st;
    std::stack<bool> has_content; 
    
    has_content.push(false);
    int cnt = 0;

    for (const auto& token : tokens) {
        if (token.type == TokenType::Number || token.type == TokenType::Variable) {
            ans.push_back(token);
            has_content.top() = true;
        } else if (token.type == TokenType::Function) {
            st.push(token);
            has_content.top() = true;
        } else if (token.type == TokenType::OBracket) {
            cnt = 0;
            st.push(token);
            has_content.push(false);
        } else if (token.type == TokenType::Comma) {
            ++cnt;
            while (!st.empty() && st.top().type != TokenType::OBracket) {
                ans.push_back(st.top());
                st.pop();
            }
        } else if (token.type == TokenType::Operator) {
            while (!st.empty() && st.top().type == TokenType::Operator && 
                   GetOperatorPriority(st.top().txt) >= GetOperatorPriority(token.txt)) {
                ans.push_back(st.top());
                st.pop();
            }
            st.push(token);
        } else if (token.type == TokenType::CBracket) {
            while (!st.empty() && st.top().type != TokenType::OBracket) {
                ans.push_back(st.top());
                st.pop();
            }
            st.pop(); 
            
            bool had_content = has_content.top();
            has_content.pop();
            
            if (!st.empty() && st.top().type == TokenType::Function) {
                Token func_token = st.top();
                st.pop();
                func_token.cnt_args = had_content ? (cnt + 1) : 0;
                ans.push_back(func_token);
            }
            
            if (had_content && !has_content.empty()) {
                has_content.top() = true;
            }
        }
    }
    
    while (!st.empty()) {
        ans.push_back(st.top());
        st.pop();
    }
    return ans;
}

uint32_t FindAddress(const symbol_t** symbol_table, const char* name) {
    if (!symbol_table) {
        return 0;
    }
    for (const symbol_t** st = symbol_table; *st != nullptr; ++st) {
        if (std::strcmp((*st)->name, name) == 0) {
            return reinterpret_cast<uint32_t>((*st)->addr);
        }
    }

    return 0; 
}

void write(uint32_t*& out, uint32_t opcode) {
    *out = opcode;
    ++out;
}

namespace ARM {
    
    const uint32_t COND_AL = 0b1110;

    const int COND_SHIFT = 28;
    const int OPCODE_SHIFT = 21;
    const int FLAG_SHIFT = 20;
    const int RN_SHIFT = 16;
    const int RD_SHIFT = 12;
    const int RS_SHIFT = 8;

    enum Reg {
        R0 = 0, R1 = 1, R2 = 2, R3 = 3, 
        R4 = 4, R5 = 5, R12 = 12, 
        SP = 13, LR = 14, PC = 15
    };

    enum DataOpcode {
        OP_AND = 0, OP_EOR = 1, OP_SUB = 2, OP_RSB = 3,
        OP_ADD = 4, OP_ADC = 5, OP_SBC = 6, OP_RSC = 7,
        OP_TST = 8, OP_TEQ = 9, OP_CMP = 10, OP_CMN = 11,
        OP_ORR = 12, OP_MOV = 13, OP_BIC = 14, OP_MVN = 15
    };

    uint32_t DATA_PROC(DataOpcode opcode, int rd, int rn, int rm, bool set_flags = false) {
        return (COND_AL << COND_SHIFT) | (opcode << OPCODE_SHIFT) | 
               (static_cast<uint32_t>(set_flags) << FLAG_SHIFT) | 
               (rn << RN_SHIFT) | (rd << RD_SHIFT) | rm;
    }
}

uint32_t ADD(int rd, int rn, int rm) { 
    return ARM::DATA_PROC(ARM::OP_ADD, rd, rn, rm); 
}
uint32_t SUB(int rd, int rn, int rm) { 
    return ARM::DATA_PROC(ARM::OP_SUB, rd, rn, rm); 
}
uint32_t MOV(int rd, int rm)         { 
    return ARM::DATA_PROC(ARM::OP_MOV, rd, 0, rm); 
}

uint32_t MUL(int rd, int rm, int rs) {
    return (ARM::COND_AL << ARM::COND_SHIFT) | (rd << 16) | (rs << ARM::RS_SHIFT) | (0b1001 << 4) | rm;
}

uint32_t LDR(int rd, int rn) {
    return (ARM::COND_AL << ARM::COND_SHIFT) | (0b01u << 26) | (0b01u << 24) | 
           (0b01u << 23) | (0b00u << 22) | (0b00u << 21) | (0b01u << 20) | 
           (rn << ARM::RN_SHIFT) | (rd << ARM::RD_SHIFT);
}

uint32_t BLX(uint32_t rm) {
    return (ARM::COND_AL << 28) | (0b00010010 << 20) | (0b111111111111 << 8) | (0b0011 << 4) | rm;
}

uint32_t BLOCK_TRANSFER(bool load, bool pre, bool up, uint16_t reg_list) {
    return (ARM::COND_AL << ARM::COND_SHIFT) | (0b100u << 25) | 
           (uint32_t(pre) << 24) | (uint32_t(up) << 23) | (0u << 22) | 
           (1u << 21) | (uint32_t(load) << 20) | (13u << 16) | reg_list;
}

uint32_t PUSH(uint16_t reg_list)       { 
    return BLOCK_TRANSFER(false, true, false, reg_list); 
}
uint32_t POP(uint16_t reg_list)        { 
    return BLOCK_TRANSFER(true, false, true, reg_list); 
}
uint32_t POP_RETURN(uint16_t reg_list) { 
    return POP(reg_list | (1 << ARM::PC)); 
}

uint32_t MOVW(int rd, uint16_t imm) {
    const uint32_t OPCODE = (0b0011u << 24);
    return (ARM::COND_AL << ARM::COND_SHIFT) | OPCODE | (((imm >> 12) & 0xF) << 16) | (rd << 12) | (imm & 0xFFF);
}

uint32_t MOVT(int rd, uint16_t imm) {
    const uint32_t OPCODE = (0b0011u << 24) | (1u << 22);
    return (ARM::COND_AL << ARM::COND_SHIFT) | OPCODE | (((imm >> 12) & 0xF) << 16) | (rd << 12) | (imm & 0xFFF);
}

void write_const(uint32_t*& out, int rd, uint32_t value) {
    uint16_t lo = value & 0xFFFF;
    uint16_t hi = value >> 16;
    write(out, MOVW(rd, lo));
    if (hi) {
        write(out, MOVT(rd, hi));
    }
}

void GenerateOpcodes(const symbol_t** symbol_table, uint32_t*& out, const std::vector<Token>& tokens) {
    int stack_shift = 0;

    write(out, PUSH((1 << ARM::R4) | (1 << ARM::R5) | (1 << ARM::LR)));
    stack_shift -= 12;

    for (const Token& token : tokens) {
        if (token.type == TokenType::Number) {
            write_const(out, ARM::R4, Num(token.txt));
            write(out, PUSH(1 << ARM::R4));
            stack_shift -= 4;
        } 
        else if (token.type == TokenType::Variable) {
            write_const(out, ARM::R5, FindAddress(symbol_table, token.txt.c_str()));
            write(out, LDR(ARM::R4, ARM::R5));
            write(out, PUSH(1 << ARM::R4));
            stack_shift -= 4;
        }
        else if (token.type == TokenType::Operator) {
            if (token.txt == "~") { 
                write(out, POP(1 << ARM::R4));
                write_const(out, ARM::R5, 0);
                write(out, SUB(ARM::R4, ARM::R5, ARM::R4)); 
                write(out, PUSH(1 << ARM::R4));
            } 
            else {
                write(out, POP(1 << ARM::R5)); 
                write(out, POP(1 << ARM::R4)); 

                if (token.txt == "+") {
                    write(out, ADD(ARM::R4, ARM::R4, ARM::R5));
                } else if (token.txt == "-") {
                    write(out, SUB(ARM::R4, ARM::R4, ARM::R5)); 
                } else if (token.txt == "*") {
                    write(out, MUL(ARM::R4, ARM::R5, ARM::R4));
                }
                
                write(out, PUSH(1 << ARM::R4));
                stack_shift += 4;
            }
        } 
        else if (token.type == TokenType::Function) {
            for (int i = 0; i < token.cnt_args; ++i) {
                write(out, POP(1 << (token.cnt_args - i - 1)));
                stack_shift += 4;
            }

            int padding = 0;
            while (stack_shift % 16 != 0) {
                write(out, PUSH(1 << ARM::R12));
                stack_shift -= 4;
                ++padding;
            }

            write_const(out, ARM::R12, FindAddress(symbol_table, token.txt.c_str()));
            write(out, BLX(ARM::R12));

            while (padding--) {
                write(out, POP(1 << ARM::R12));
                stack_shift += 4;
            }

            write(out, MOV(ARM::R4, ARM::R0)); 
            write(out, PUSH(1 << ARM::R4));
            stack_shift -= 4;
        }
    }

    write(out, POP(1 << ARM::R4));
    write(out, MOV(ARM::R0, ARM::R4)); 
    write(out, POP_RETURN((1 << ARM::R4) | (1 << ARM::R5)));
}

int compile(const char *expression, const symbol_t **symbol_table, void *opcodes_out) {

    if (!expression || !opcodes_out) {
        return -1;
    }
    
    std::string exp = DeleteSpaces(expression);
    std::vector<Token> tokens = tokenize(exp);
    std::vector<Token> rpn = ShuntingYard(tokens);
    uint32_t* out_ptr = static_cast<uint32_t*>(opcodes_out);
    
    GenerateOpcodes(symbol_table, out_ptr, rpn);
    return 0;
}