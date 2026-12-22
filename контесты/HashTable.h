#pragma once
#include <fstream>

enum class TokenType {
    KEYWORD, IDENTIFIER, INT_NUM, FLOAT_NUM,
    OPERATOR, DELIMITER, ERROR, EOF_T
};

struct HashEntry {
    char* lexeme;
    TokenType type;
    int id;
    HashEntry* next;
};

class HashTable {
    static const int SIZE = 1024;
    HashEntry* table[SIZE];
    int next_id = 1;
    int hashFunc(const char* s);
public:
    HashTable();
    ~HashTable();
    int add(const char* lexeme, TokenType type);
    void print(std::ofstream& out);
    const char* getTypeName(TokenType type);
};