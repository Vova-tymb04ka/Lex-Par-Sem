#pragma once
#include <string>
#include <fstream>
#include <cstring>
#include "HashTable.h"
#include "Lexer.h"

struct ParseNode {
    std::string label;
    std::string value;
    int line;         
    int col;
    ParseNode** children;
    int childCount;
    int childCap;

    ParseNode(std::string l, std::string v = "")
        : label(l), value(v), line(0), col(0),
        children(nullptr), childCount(0), childCap(0) {
    }

    ~ParseNode() {
        for (int i = 0; i < childCount; ++i) delete children[i];
        delete[] children;
    }

    void addChild(ParseNode* c) {
        if (c == nullptr) return;
        if (childCount == childCap) {
            int newCap = (childCap == 0) ? 4 : (childCap * 2);
            ParseNode** newArr = new ParseNode * [newCap];
            for (int i = 0; i < childCount; ++i) newArr[i] = children[i];
            delete[] children;
            children = newArr;
            childCap = newCap;
        }
        children[childCount++] = c;
    }
};

class Parser {
public:
    Parser(Lexer* lexer, HashTable* h, std::ofstream* o);
    ~Parser();
    ParseNode* parse();
    bool hadErrors() const { return errors > 0; }
    static void dump(ParseNode* node, std::ofstream& out, int depth = 0);

private:
    Lexer* lex;
    HashTable* ht;
    std::ofstream* out;
    int errors;

    Token cur();
    void advance();
    bool isEOF();
    bool checkType(TokenType t);
    bool checkLex(const char* s);

    ParseNode* leaf(const Token& t);
    bool matchType(TokenType t, const char* what, ParseNode* parent);
    bool matchLex(const char* s, const char* what, ParseNode* parent);
    void error(const std::string& expected, const std::string& found);
    void synchronize();

    ParseNode* parseBegin();
    ParseNode* parseEnd();
    ParseNode* parseFunctionName();
    ParseNode* parseDescr();
    ParseNode* parseVarList();
    ParseNode* parseOp();
    ParseNode* parseType();
    ParseNode* parseExpr();
    ParseNode* parseSimpleExpr();
};