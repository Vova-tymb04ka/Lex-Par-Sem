#define _CRT_SECURE_NO_WARNINGS
#include <fstream>
#include <iostream>
#include "HashTable.h"
#include "Lexer.h"
#include "Parser.h"
#include "Semantic.h"

int main() {
    //Читаем исходный файл один раз в память
    std::ifstream in("input.txt");
    if (!in) {
        std::cerr << "Не удалось открыть input.txt\n";
        return 1;
    }
    in.seekg(0, std::ios::end);
    size_t sz = (size_t)in.tellg();
    in.seekg(0);
    char* src = new char[sz + 1];
    in.read(src, sz);
    src[sz] = '\0';
    in.close();

    //Открываем выходной файл
    std::ofstream out("output.txt");
    if (!out) {
        std::cerr << "Не удалось открыть output.txt\n";
        delete[] src;
        return 1;
    }

   // Создаём хеш-таблицу и лексер
    HashTable ht;
    Lexer lex(src, &out, &ht);

   // Синтаксический анализ (потоковый — без массива токенов)
    Parser parser(&lex, &ht, &out);
    ParseNode* tree = parser.parse();

    out << "\n=== Дерево разбора ===\n";
    Parser::dump(tree, out);

    if (parser.hadErrors())
        out << "\nОбнаружены синтаксические ошибки.\n";
    else
        out << "\nСинтаксических ошибок не обнаружено.\n";

     //Вывод хеш-таблицы
    out << "\n";

    Semantic sem(tree, &out);
    sem.analyze();

    if (sem.hadErrors())
        out << "\nОбнаружены семантические ошибки.\n";
    else
        out << "\nСемантических ошибок не обнаружено.\n";

    ht.print(out);

    delete tree;
    delete[] src;
    out.close();

    return 0;
}


