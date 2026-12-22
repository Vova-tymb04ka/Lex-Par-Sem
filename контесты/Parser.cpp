#define _CRT_SECURE_NO_WARNINGS
#include "Parser.h"

Parser::Parser(Lexer* lexer, HashTable* h, std::ofstream* o)
    : lex(lexer), ht(h), out(o), errors(0)
{
}

Parser::~Parser() {}

Token Parser::cur() {
    return lex->peekToken();
}

void Parser::advance() {
    lex->nextToken();
}

bool Parser::isEOF() {
    return cur().type == TokenType::EOF_T;
}

bool Parser::checkType(TokenType t) {
    return cur().type == t;
}

bool Parser::checkLex(const char* s) {
    Token t = cur();
    if (t.type == TokenType::EOF_T || t.lexeme == nullptr) return false;
    return std::strcmp(t.lexeme, s) == 0;
}

ParseNode* Parser::leaf(const Token& t) {
    std::string val = t.lexeme ? t.lexeme : "<EOF>";
    ParseNode* n = new ParseNode(ht->getTypeName(t.type), val);
    n->line = t.line;
    n->col = t.col;
    return n;
}

void Parser::error(const std::string& expected, const std::string& found) {
    Token t = cur();
    std::string text = t.lexeme ? t.lexeme : "<EOF>";
    *out << "Синтаксическая ошибка (строка " << t.line
        << ", поз. " << t.col
        << "): ожидалось " << expected
        << ", обнаружено '" << text
        << "' (" << ht->getTypeName(t.type) << ")\n";
    ++errors;
}

bool Parser::matchType(TokenType t, const char* what, ParseNode* parent) {
    if (checkType(t)) {
        Token tok = cur();
        if (parent) parent->addChild(leaf(tok));
        advance();
        return true;
    }
    error(what, cur().lexeme ? cur().lexeme : "<EOF>");
    if (!isEOF() && !checkLex("}") && !checkLex("int") && !checkLex("float") && !checkLex("return")) {
        advance();
    }
    return false;
}

bool Parser::matchLex(const char* s, const char* what, ParseNode* parent) {
    if (checkLex(s)) {
        Token tok = cur();
        if (parent) parent->addChild(leaf(tok));
        advance();
        return true;
    }
    error(what, cur().lexeme ? cur().lexeme : "<EOF>");
    if (!isEOF() && !checkLex("}") && !checkLex("int") && !checkLex("float") && !checkLex("return")) {
        advance();
    }
    return false;
}

void Parser::synchronize() {
    while (!isEOF()) {
        if (checkLex(";") || checkLex("}") || checkLex("return") || checkLex("int") || checkLex("float")) {
            return;
        }
        advance();
    }
}

ParseNode* Parser::parse() {
    ParseNode* root = new ParseNode("Function");
    root->addChild(parseBegin());

    ParseNode* descs = new ParseNode("Descriptions");
    while (checkLex("int") || checkLex("float")) {
        descs->addChild(parseDescr());
    }
    root->addChild(descs);

    ParseNode* ops = new ParseNode("Operators");
    while (checkType(TokenType::IDENTIFIER)) {
        Token before = cur();
        ops->addChild(parseOp());
        Token after = cur();
        // Защита от зацикливания: если токен не сдвинулся
        if (before.line == after.line && before.col == after.col) {
            if (!isEOF()) advance(); else break;
        }
    }
    root->addChild(ops);

    root->addChild(parseEnd());

    if (!isEOF() && errors == 0) {
        error("конец файла после '}'", cur().lexeme ? cur().lexeme : "<EOF>");
    }
    return root;
}

ParseNode* Parser::parseBegin() {
    ParseNode* n = new ParseNode("Begin");
    n->addChild(parseType());
    n->addChild(parseFunctionName());

    ParseNode* p1 = new ParseNode("Delimiter");
    matchLex("(", "'('", p1);
    n->addChild(p1);

    ParseNode* p2 = new ParseNode("Delimiter");
    matchLex(")", "')'", p2);
    n->addChild(p2);

    ParseNode* lb = new ParseNode("Delimiter");
    matchLex("{", "'{'", lb);
    n->addChild(lb);
    return n;
}

ParseNode* Parser::parseFunctionName() {
    ParseNode* n = new ParseNode("FunctionName");
    if (checkType(TokenType::IDENTIFIER)) {
        Token tok = cur();
        n->addChild(leaf(tok));
        advance();
    }
    else {
        error("идентификатор (имя функции)", cur().lexeme ? cur().lexeme : "<EOF>");
        if (!isEOF() && !checkLex("(") && !checkLex("{")) advance();
    }
    return n;
}

ParseNode* Parser::parseDescr() {
    ParseNode* n = new ParseNode("Descr");
    n->addChild(parseType());
    n->addChild(parseVarList());
    ParseNode* semi = new ParseNode("Delimiter");
    matchLex(";", "';'", semi);
    n->addChild(semi);
    return n;
}

ParseNode* Parser::parseVarList() {
    ParseNode* n = new ParseNode("VarList");
    ParseNode* id1 = new ParseNode("Id");
    if (checkType(TokenType::IDENTIFIER)) {
        Token tok = cur();
        id1->addChild(leaf(tok));
        advance();
    }
    else {
        error("идентификатор (имя переменной)", cur().lexeme ? cur().lexeme : "<EOF>");
        if (!isEOF() && !checkLex(";") && !checkLex("}")) advance();
    }
    n->addChild(id1);

    while (checkLex(",")) {
        ParseNode* comma = new ParseNode("Delimiter");
        Token ctok = cur();
        comma->addChild(leaf(ctok));
        advance();
        n->addChild(comma);

        ParseNode* id = new ParseNode("Id");
        if (checkType(TokenType::IDENTIFIER)) {
            Token tok = cur();
            id->addChild(leaf(tok));
            advance();
        }
        else {
            error("идентификатор после ','", cur().lexeme ? cur().lexeme : "<EOF>");
            if (!isEOF() && !checkLex(";") && !checkLex("}")) advance();
            break;
        }
        n->addChild(id);
    }
    return n;
}

ParseNode* Parser::parseType() {
    ParseNode* n = new ParseNode("Type");
    if (checkLex("int") || checkLex("float")) {
        Token tok = cur();
        n->addChild(leaf(tok));
        advance();
    }
    else {
        error("'int' или 'float'", cur().lexeme ? cur().lexeme : "<EOF>");
        if (!isEOF() && !checkLex(";") && !checkLex("}")) advance();
    }
    return n;
}

ParseNode* Parser::parseOp() {
    ParseNode* n = new ParseNode("Op");
    ParseNode* id = new ParseNode("Id");
    if (checkType(TokenType::IDENTIFIER)) {
        Token tok = cur();
        id->addChild(leaf(tok));
        advance();
    }
    else {
        error("идентификатор", cur().lexeme ? cur().lexeme : "<EOF>");
        synchronize();
        return n;
    }
    n->addChild(id);

    ParseNode* eq = new ParseNode("Operator");
    if (!matchLex("=", "'='", eq)) {
        synchronize();
        return n;
    }
    n->addChild(eq);

    n->addChild(parseExpr());

    ParseNode* semi = new ParseNode("Delimiter");
    if (!matchLex(";", "';'", semi)) synchronize();
    n->addChild(semi);
    return n;
}

ParseNode* Parser::parseExpr() {
    ParseNode* n = new ParseNode("Expr");
    n->addChild(parseSimpleExpr());
    if (checkLex("+") || checkLex("-")) {
        ParseNode* op = new ParseNode("Operator");
        Token tok = cur();
        op->addChild(leaf(tok));
        advance();
        n->addChild(op);
        n->addChild(parseExpr());
    }
    return n;
}

ParseNode* Parser::parseSimpleExpr() {
    ParseNode* n = new ParseNode("SimpleExpr");

    if (checkType(TokenType::IDENTIFIER)) {
        Token tok = cur();
        n->addChild(leaf(tok));
        advance();
        return n;
    }

    if (checkType(TokenType::INT_NUM) || checkType(TokenType::FLOAT_NUM)) {
        ParseNode* c = new ParseNode("Const");
        Token tok = cur();
        c->addChild(leaf(tok));
        advance();
        n->addChild(c);
        return n;
    }

    if (checkLex("(")) {
        ParseNode* lp = new ParseNode("Delimiter");
        Token tok = cur();
        lp->addChild(leaf(tok)); advance();
        n->addChild(lp);
        n->addChild(parseExpr());
        ParseNode* rp = new ParseNode("Delimiter");
        matchLex(")", "')'", rp);
        n->addChild(rp);
        return n;
    }

    if (checkLex("itof") || checkLex("ftoi")) {
        ParseNode* fn = new ParseNode("Keyword");
        Token tok = cur();
        fn->addChild(leaf(tok)); advance();
        n->addChild(fn);
        ParseNode* lp = new ParseNode("Delimiter");
        matchLex("(", "'('", lp);
        n->addChild(lp);
        n->addChild(parseExpr());
        ParseNode* rp = new ParseNode("Delimiter");
        matchLex(")", "')'", rp);
        n->addChild(rp);
        return n;
    }

    error("выражение (Id, Const, '(', 'itof', 'ftoi')", cur().lexeme ? cur().lexeme : "<EOF>");
    if (!isEOF() && !checkLex(";") && !checkLex("}") && !checkLex("return")) advance();
    return n;
}

ParseNode* Parser::parseEnd() {
    ParseNode* n = new ParseNode("End");

    ParseNode* rk = new ParseNode("Keyword");
    matchLex("return", "'return'", rk);
    n->addChild(rk);

    ParseNode* id = new ParseNode("Id");
    if (checkType(TokenType::IDENTIFIER)) {
        Token tok = cur();
        id->addChild(leaf(tok));
        advance();
    }
    else {
        error("идентификатор после 'return'", cur().lexeme ? cur().lexeme : "<EOF>");
        if (!isEOF() && !checkLex(";") && !checkLex("}")) advance();
    }
    n->addChild(id);

    ParseNode* semi = new ParseNode("Delimiter");
    matchLex(";", "';'", semi);
    n->addChild(semi);

    ParseNode* rb = new ParseNode("Delimiter");
    matchLex("}", "'}'", rb);
    n->addChild(rb);

    return n;
}

void Parser::dump(ParseNode* node, std::ofstream& out, int depth) {
    if (node == nullptr) return;
    for (int i = 0; i < depth; ++i) out << "    ";
    out << "|-- " << node->label;
    if (!node->value.empty()) out << " : \"" << node->value << "\"";
    out << "\n";
    for (int i = 0; i < node->childCount; ++i)
        dump(node->children[i], out, depth + 1);
}