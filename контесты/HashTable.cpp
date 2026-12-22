#define _CRT_SECURE_NO_WARNINGS
#include "HashTable.h"
#include <cstring>

HashTable::HashTable() {
    for (int i = 0; i < SIZE; ++i) table[i] = nullptr;
}

HashTable::~HashTable() {
    for (int i = 0; i < SIZE; ++i) {
        HashEntry* cur = table[i];
        while (cur) {
            HashEntry* tmp = cur;
            cur = cur->next;
            delete[] tmp->lexeme;
            delete tmp;
        }
    }
}

int HashTable::hashFunc(const char* s) {
    unsigned long h = 5381;
    int c;
    while ((c = *s++)) h = ((h << 5) + h) + c;
    return (int)(h % SIZE);
}

int HashTable::add(const char* lexeme, TokenType type) {
    int idx = hashFunc(lexeme);
    for (HashEntry* cur = table[idx]; cur; cur = cur->next)
        if (strcmp(cur->lexeme, lexeme) == 0) return cur->id;

    HashEntry* e = new HashEntry;
    e->lexeme = new char[strlen(lexeme) + 1];
    strcpy(e->lexeme, lexeme);
    e->type = type;
    e->id = next_id++;
    e->next = table[idx];
    table[idx] = e;
    return e->id;
}

void HashTable::print(std::ofstream& out) {
    out << "=== Хеш-таблица ===\nТип | Лексема | Индекс\n";
    for (int i = 0; i < SIZE; ++i)
        for (HashEntry* cur = table[i]; cur; cur = cur->next)
            out << getTypeName(cur->type) << " | "
            << cur->lexeme << " | " << cur->id << "\n";
}

const char* HashTable::getTypeName(TokenType t) {
    const char* names[] = {
        "Keyword", "Identifier", "IntNum", "FloatNum",
        "Operator", "Delimiter", "Error", "EOF"
    };
    return names[(int)t];
}