#pragma once
#include <fstream>
#include <string>
#include "Parser.h"

struct VarInfo {
    std::string name;
    std::string type; // int/float
};

class Semantic {
    std::ofstream* out;
    ParseNode* root;

    VarInfo* vars;
    int varCount;
    int varCap;

    std::string funcType;
    int errors;

    ParseNode* child(ParseNode* n, int idx);
    int        childCount(ParseNode* n);
    std::string nodeVal(ParseNode* n);

    void addVar(const std::string& name, const std::string& type, int line, int col);
    VarInfo* findVar(const std::string& name);
    void error(int line, int col, const std::string& msg);

    void processBegin(ParseNode* begin);
    void processDescriptions(ParseNode* descs);
    void processDescr(ParseNode* descr);
    void processOperators(ParseNode* ops);
    void processOp(ParseNode* op);
    void processEnd(ParseNode* end);
    std::string processExpr(ParseNode* expr, bool writePostfix);
    std::string processSimpleExpr(ParseNode* se, bool writePostfix);

public:
    Semantic(ParseNode* tree, std::ofstream* o);
    ~Semantic();

    void analyze();
    bool hadErrors() const { return errors > 0; }
};
