#define _CRT_SECURE_NO_WARNINGS
#include "Lexer.h"
#include <cctype>
#include <cstring>

char Lexer::advanceChar() {
    char c = src[pos++];
    if (c == '\n') { line++; col = 1; }
    else { col++; }
    return c;
}

Token Lexer::getNextToken() {
    // 1. Пропуск пробелов и комментариев
    while (src[pos]) {
        if (isspace((unsigned char)src[pos])) { advanceChar(); continue; }

        // Однострочный комментарий //
        if (src[pos] == '/' && peekChar(1) == '/') {
            while (src[pos] && src[pos] != '\n') advanceChar();
            continue;
        }

        // Многострочный комментарий
        if (src[pos] == '/' && peekChar(1) == '*') {
            advanceChar(); advanceChar();
            while (src[pos] && !(src[pos] == '*' && peekChar(1) == '/')) advanceChar();
            if (src[pos]) { advanceChar(); advanceChar(); }
            continue;
        }

        // Игнорируем BOM в начале файла
        if (pos == 0 && (unsigned char)src[pos] == 0xEF) {
            if ((unsigned char)peekChar(1) == 0xBB && (unsigned char)peekChar(2) == 0xBF) {
                advanceChar(); advanceChar(); advanceChar();
                continue;
            }
        }

        // Игнорируем русские буквы
        if ((unsigned char)src[pos] >= 0x80) {
            if ((unsigned char)src[pos] < 0xC0) advanceChar();
            else if ((unsigned char)src[pos] < 0xE0) { advanceChar(); if (src[pos]) advanceChar(); }
            else if ((unsigned char)src[pos] < 0xF0) { advanceChar(); if (src[pos]) advanceChar(); if (src[pos]) advanceChar(); }
            else { advanceChar(); if (src[pos]) advanceChar(); if (src[pos]) advanceChar(); if (src[pos]) advanceChar(); }
            continue;
        }

        break;
    }

    if (!src[pos]) return { TokenType::EOF_T, nullptr, line, col, 0 };

    int sl = line, sc = col;
    char c = peekChar(0);

    //Идентификаторы и ключевые слова
    if (isalpha((unsigned char)c) || c == '_') {
        int start = pos;
        while (isalnum((unsigned char)peekChar(0)) || peekChar(0) == '_') advanceChar();

        char* word = new char[pos - start + 1];
        strncpy(word, src + start, pos - start);
        word[pos - start] = '\0';

        TokenType t = TokenType::IDENTIFIER;
        const char* kws[] = { "Function", "Begin", "return", "int", "float", "itof", "ftoi" };
        for (int i = 0; i < 7; ++i)
            if (strcmp(word, kws[i]) == 0) { t = TokenType::KEYWORD; break; }

        return { t, word, sl, sc, ht->add(word, t) };
    }

    //Числа
    if (isdigit((unsigned char)c)) {
        int start = pos;

        // Запрет лид нуля
        if (c == '0' && isdigit((unsigned char)peekChar(1))) {
            while (isalnum((unsigned char)peekChar(0)) || peekChar(0) == '_') advanceChar();
            char* num = new char[pos - start + 1];
            strncpy(num, src + start, pos - start);
            num[pos - start] = '\0';
            *out << "Лексическая ошибка (строка " << sl << ", поз. " << sc
                << "): некорректный лидирующий ноль в числе '" << num << "'\n";
            return { TokenType::ERROR, num, sl, sc, 0 };
        }

        while (isdigit((unsigned char)peekChar(0))) advanceChar();

        bool isFloat = (peekChar(0) == '.' && isdigit((unsigned char)peekChar(1)));
        if (isFloat) {
            advanceChar();
            while (isdigit((unsigned char)peekChar(0))) advanceChar();
        }

        // Буква или '_' после числа — ошибка
        if (isalpha((unsigned char)peekChar(0)) || peekChar(0) == '_') {
            while (isalnum((unsigned char)peekChar(0)) || peekChar(0) == '_') advanceChar();
            char* badNum = new char[pos - start + 1];
            strncpy(badNum, src + start, pos - start);
            badNum[pos - start] = '\0';
            *out << "Лексическая ошибка (строка " << sl << ", поз. " << sc
                << "): некорректное число '" << badNum << "'\n";
            return { TokenType::ERROR, badNum, sl, sc, 0 };
        }

        char* num = new char[pos - start + 1];
        strncpy(num, src + start, pos - start);
        num[pos - start] = '\0';
        TokenType t = isFloat ? TokenType::FLOAT_NUM : TokenType::INT_NUM;
        return { t, num, sl, sc, ht->add(num, t) };
    }

    //Операторы и разделители
    advanceChar();
    char* sym = new char[2];
    sym[0] = c;
    sym[1] = '\0';

    TokenType t = TokenType::ERROR;
    if (strchr("(){};,", c))          t = TokenType::DELIMITER;
    else if (strchr("=+-", c))        t = TokenType::OPERATOR;
    else {
        *out << "Лексическая ошибка (строка " << sl << ", поз. " << sc
            << "): недопустимый символ '" << c << "'\n";
    }
    return { t, sym, sl, sc, ht->add(sym, t) };
}