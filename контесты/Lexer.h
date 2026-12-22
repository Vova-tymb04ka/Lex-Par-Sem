#pragma once
#include <fstream>
#include "HashTable.h"

struct Token {
    TokenType type;
    char* lexeme;
    int line, col;
    int hash_id;
};

class Lexer {
    const char* src;
    int pos, line, col;
    std::ofstream* out;
    HashTable* ht;

    // Буфер для одного текущего токена (для peek/next)
    Token currentToken;
    bool hasCurrent;

    char peekChar(int off = 0) const { return src[pos + off]; }
    char advanceChar();
    Token getNextToken();

public:
    Lexer(const char* source, std::ofstream* o, HashTable* h)
        : src(source), pos(0), line(1), col(1), out(o), ht(h),
        hasCurrent(false) {
        currentToken.type = TokenType::EOF_T;
        currentToken.lexeme = nullptr;
        currentToken.line = 0;
        currentToken.col = 0;
        currentToken.hash_id = 0;
    }

    //посмотреть текущий токен, не съедая его
    Token peekToken() {
        if (!hasCurrent) {
            currentToken = getNextToken();
            hasCurrent = true;
        }
        return currentToken;
    }

    //взять текущий токен и перейти к следующему
    Token nextToken() {
        if (!hasCurrent) {
            currentToken = getNextToken();
        }
        hasCurrent = false;
        return currentToken;
    }
};