#define _CRT_SECURE_NO_WARNINGS
#include "Semantic.h"
#include <cstring>

Semantic::Semantic(ParseNode* tree, std::ofstream* o)
    : out(o), root(tree), vars(nullptr), varCount(0), varCap(0),
    funcType("int"), errors(0) {
}

Semantic::~Semantic() {
    delete[] vars;
}

ParseNode* Semantic::child(ParseNode* n, int idx) {
    if (!n || idx < 0 || idx >= n->childCount) return nullptr;
    return n->children[idx];
}

int Semantic::childCount(ParseNode* n) {
    return n ? n->childCount : 0;
}

std::string Semantic::nodeVal(ParseNode* n) {
    if (!n) return "";
    if (!n->value.empty()) return n->value;
    if (n->childCount > 0 && !n->children[0]->value.empty())
        return n->children[0]->value;
    return "";
}

void Semantic::error(int line, int col, const std::string& msg) {
    *out << "—емантическа€ ошибка (строка " << line
        << ", поз. " << col << "): " << msg << "\n";
    ++errors;
}

void Semantic::addVar(const std::string& name, const std::string& type,
    int line, int col) {
    if (findVar(name) != nullptr) {
        error(line, col, "повторное объ€вление переменной '" + name + "'");
        return;
    }
    if (varCount == varCap) {
        int newCap = varCap ? varCap * 2 : 8;
        VarInfo* nw = new VarInfo[newCap];
        for (int i = 0; i < varCount; ++i) nw[i] = vars[i];
        delete[] vars;
        vars = nw;
        varCap = newCap;
    }
    vars[varCount].name = name;
    vars[varCount].type = type;
    varCount++;
}

VarInfo* Semantic::findVar(const std::string& name) {
    for (int i = 0; i < varCount; ++i)
        if (vars[i].name == name) return &vars[i];
    return nullptr;
}

void Semantic::analyze() {
    if (!root) return;

    processBegin(child(root, 0));

    *out << "\n=== ѕостфиксна€ запись ===\n";
    processDescriptions(child(root, 1));
    processOperators(child(root, 2));
    processEnd(child(root, 3));
    *out << "\n";
}

void Semantic::processBegin(ParseNode* begin) {
    if (!begin) return;
    ParseNode* typeNode = child(begin, 0);
    if (typeNode && typeNode->childCount > 0)
        funcType = typeNode->children[0]->value;
}

void Semantic::processDescriptions(ParseNode* descs) {
    if (!descs) return;
    for (int i = 0; i < descs->childCount; ++i)
        processDescr(descs->children[i]);
}

void Semantic::processDescr(ParseNode* descr) {
    if (!descr) return;
    ParseNode* typeNode = child(descr, 0);
    std::string type;
    if (typeNode && typeNode->childCount > 0)
        type = typeNode->children[0]->value;

    ParseNode* vl = child(descr, 1);
    if (!vl) return;

    for (int i = 0; i < vl->childCount; ++i) {
        ParseNode* c = vl->children[i];
        if (c->label == "Id" && c->childCount > 0) {
            ParseNode* idLeaf = c->children[0];
            addVar(idLeaf->value, type, idLeaf->line, idLeaf->col);

            // им€ потом тип
            *out << "\n  " << idLeaf->value << " " << type << " ";
        }
    }
}

void Semantic::processOperators(ParseNode* ops) {
    if (!ops) return;
    for (int i = 0; i < ops->childCount; ++i)
        processOp(ops->children[i]);
}

void Semantic::processOp(ParseNode* op) {
    if (!op) return;
    ParseNode* idNode = child(op, 0);
    ParseNode* expr = child(op, 2);
    if (!idNode || !expr) return;

    std::string varName = nodeVal(idNode->children[0]);
    VarInfo* vi = findVar(varName);

    *out << "\n  ";                    
    std::string exprType = processExpr(expr, true);
    *out << varName << " = ";          

    if (!vi) {
        error(idNode->children[0]->line, idNode->children[0]->col,
            "переменна€ '" + varName + "' не объ€влена");
        return;
    }
    if (exprType != "error" && exprType != vi->type) {
        error(idNode->children[0]->line, idNode->children[0]->col,
            "несовместимость типов: '" + varName + "' имеет тип " +
            vi->type + ", а выражение Ч " + exprType);
    }
}

std::string Semantic::processExpr(ParseNode* expr, bool writePostfix) {
    if (!expr) return "error";

    ParseNode* se = child(expr, 0);
    std::string leftType = processSimpleExpr(se, writePostfix);

    if (expr->childCount >= 3) {
        ParseNode* opNode = child(expr, 1);
        std::string opSign = nodeVal(opNode);
        ParseNode* right = child(expr, 2);
        std::string rightType = processExpr(right, writePostfix);

        if (writePostfix) *out << opSign << " ";

        if (leftType == "error" || rightType == "error") return "error";
        if (leftType != rightType) return "error";
        return leftType;
    }
    return leftType;
}

std::string Semantic::processSimpleExpr(ParseNode* se, bool writePostfix) {
    if (!se) return "error";

    if (se->childCount == 1 && se->children[0]->label == "Identifier") {
        ParseNode* id = se->children[0];
        if (writePostfix) *out << id->value << " ";
        VarInfo* vi = findVar(id->value);
        if (!vi) {
            error(id->line, id->col,
                "переменна€ '" + std::string(id->value) + "' не объ€влена");
            return "error";
        }
        return vi->type;
    }

    if (se->childCount == 1 && se->children[0]->label == "Const") {
        ParseNode* cn = se->children[0];
        if (cn->childCount > 0) {
            ParseNode* leaf = cn->children[0];
            if (writePostfix) *out << leaf->value << " ";
            if (leaf->label == "IntNum")   return "int";
            if (leaf->label == "FloatNum") return "float";
        }
        return "error";
    }

    if (se->childCount >= 3 && nodeVal(se->children[0]) == "(") {
        ParseNode* inner = se->children[1];
        return processExpr(inner, writePostfix);
    }

    if (se->childCount >= 4) {
        std::string fn = nodeVal(se->children[0]);
        ParseNode* inner = se->children[2];
        std::string argType = processExpr(inner, writePostfix);

        if (writePostfix) *out << fn << " ";

        if (argType == "error") return "error";

        if (fn == "itof") {
            if (argType != "int") {
                error(se->children[0]->line, se->children[0]->col,
                    "itof ожидает аргумент типа int, получен " + argType);
                return "error";
            }
            return "float";
        }
        if (fn == "ftoi") {
            if (argType != "float") {
                error(se->children[0]->line, se->children[0]->col,
                    "ftoi ожидает аргумент типа float, получен " + argType);
                return "error";
            }
            return "int";
        }
    }

    return "error";
}

void Semantic::processEnd(ParseNode* end) {
    if (!end) return;
    ParseNode* idNode = child(end, 1);
    if (!idNode || idNode->childCount == 0) return;
    ParseNode* idLeaf = idNode->children[0];

    *out << "\n  " << idLeaf->value << " return ";  

    VarInfo* vi = findVar(idLeaf->value);
    if (!vi) {
        error(idLeaf->line, idLeaf->col,
            "переменна€ '" + std::string(idLeaf->value) +
            "' в return не объ€влена");
        return;
    }
    if (vi->type != funcType) {
        error(idLeaf->line, idLeaf->col,
            "тип возвращаемого значени€ (" + vi->type +
            ") не совпадает с типом функции (" + funcType + ")");
    }
}