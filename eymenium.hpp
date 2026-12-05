#pragma once
#include <string>
#include <vector>
#include <memory>
#include <variant>
#include <unordered_map>
#include <unordered_set>
#include <functional>
#include <stdexcept>


enum class TokKind { Ident, Number, String, Op, Newline, Indent, Dedent, End };

struct Token {
    TokKind kind;
    std::string text;      
    bool isFloat = false;  
    long long ival = 0;
    double fval = 0.0;
    int line = 0;
};

std::vector<Token> lex(const std::string& source, const std::string& filename);


enum class NodeKind {
    Program, Block,
    NumLit, StrLit, BoolLit, NullLit, Ident,
    ListLit, DictLit,
    BinOp, UnaryOp,
    Assign,
    Index, Attr, Call,
    If, While, For,
    FuncDef, Lambda, Return, Break, Continue, Pass,
    ClassDef,
    Try, Throw,
    Import, Global, Nonlocal, Del, Assert,
    ListComp,
    ExprStmt
};

struct Node;
using NodePtr = std::unique_ptr<Node>;

struct CatchClause {
    bool hasType = false;
    std::string typeName;
    bool hasBind = false;
    std::string bindName;
    NodePtr body;
};

struct Node {
    NodeKind kind;
    int line = 0;

    std::string str;                       
    bool isFloat = false;
    long long ival = 0;
    double fval = 0.0;
    bool bval = false;

    std::vector<NodePtr> children;         
    std::vector<std::string> names;        
    std::vector<std::string> paramNames;   
    std::vector<NodePtr> paramDefaults;    
    std::vector<CatchClause> catches;      
    NodePtr finallyBlock;                  

    Node(NodeKind k, int ln) : kind(k), line(ln) {}
};

NodePtr parseProgram(std::vector<Token>& tokens, const std::string& filename);



struct Environment;
struct FunctionValue;
struct ClassValue;
struct InstanceValue;
struct Value;

using EnvPtr = std::shared_ptr<Environment>;
using ListVal = std::shared_ptr<std::vector<Value>>;
using DictVal = std::shared_ptr<std::unordered_map<std::string, Value>>; 
using FuncVal = std::shared_ptr<FunctionValue>;
using ClassVal = std::shared_ptr<ClassValue>;
using InstVal = std::shared_ptr<InstanceValue>;
using NativeFn = std::function<Value(std::vector<Value>&)>;

struct RangeVal {
    long long start, stop, step;
};

struct Value {
    std::variant<
        std::monostate,   
        bool,
        long long,
        double,
        std::string,
        ListVal,
        DictVal,
        FuncVal,
        ClassVal,
        InstVal,
        std::shared_ptr<NativeFn>,
        RangeVal
    > v;

    Value() : v(std::monostate{}) {}
    Value(std::monostate) : v(std::monostate{}) {}
    Value(bool b) : v(b) {}
    Value(long long i) : v(i) {}
    Value(double d) : v(d) {}
    Value(const std::string& s) : v(s) {}
    Value(ListVal l) : v(l) {}
    Value(DictVal d) : v(d) {}
    Value(FuncVal f) : v(f) {}
    Value(ClassVal c) : v(c) {}
    Value(InstVal i) : v(i) {}
    Value(std::shared_ptr<NativeFn> n) : v(n) {}
    Value(RangeVal r) : v(r) {}
};

struct Environment : std::enable_shared_from_this<Environment> {
    std::unordered_map<std::string, Value> vars;
    EnvPtr parent;
  
    std::unordered_set<std::string> globalDecls;
    std::unordered_set<std::string> nonlocalDecls;
    explicit Environment(EnvPtr p = nullptr) : parent(p) {}

    bool getLocal(const std::string& name, Value& out) {
        auto it = vars.find(name);
        if (it == vars.end()) return false;
        out = it->second;
        return true;
    }
    bool get(const std::string& name, Value& out) {
        Environment* e = this;
        while (e) {
            auto it = e->vars.find(name);
            if (it != e->vars.end()) { out = it->second; return true; }
            e = e->parent.get();
        }
        return false;
    }
    void define(const std::string& name, const Value& val) { vars[name] = val; }
    void assign(const std::string& name, const Value& val) {
        Environment* e = this;
        while (e) {
            auto it = e->vars.find(name);
            if (it != e->vars.end()) { it->second = val; return; }
            e = e->parent.get();
        }
        vars[name] = val;
    }
};

struct FunctionValue {
    std::string name;
    std::vector<std::string> paramNames;
    std::vector<Node*> paramDefaults;  
    Node* body = nullptr;              
    bool isLambda = false;
    EnvPtr closure;
};

struct ClassValue {
    std::string name;
    ClassVal parent;  
    std::unordered_map<std::string, FuncVal> methods;
    std::unordered_map<std::string, Value> classVars;

    bool findMethod(const std::string& n, FuncVal& out) {
        ClassValue* c = this;
        while (c) {
            auto it = c->methods.find(n);
            if (it != c->methods.end()) { out = it->second; return true; }
            c = c->parent.get();
        }
        return false;
    }
    bool isOrInherits(const std::string& n) {
        ClassValue* c = this;
        while (c) {
            if (c->name == n) return true;
            c = c->parent.get();
        }
        return false;
    }
};

struct InstanceValue {
    ClassVal cls;
    std::unordered_map<std::string, Value> fields;
};


struct EymeniumThrow { Value payload; };

struct ReturnSignal { Value value; };
struct BreakSignal {};
struct ContinueSignal {};

struct EymeniumFatal : std::runtime_error {
    explicit EymeniumFatal(const std::string& msg) : std::runtime_error(msg) {}
};

class Interpreter {
public:
    Interpreter();
    void run(Node* program, const std::string& filename);
    void runRepl();

private:
    EnvPtr globals;
    ClassVal errType(const std::string& name);
    std::unordered_map<std::string, ClassVal> builtinErrorClasses;

    Value eval(Node* n, EnvPtr env);
    void exec(Node* n, EnvPtr env);
    void execBlock(Node* block, EnvPtr env);

    Value callFunction(FuncVal fn, std::vector<Value>& args, InstVal boundSelf);
    Value callValue(Value callee, std::vector<Value>& args, int line);

    Value getAttr(Value obj, const std::string& name, int line);
    void setAttr(Value obj, const std::string& name, const Value& val, int line);
    Value indexGet(Value obj, Value idx, int line);
    void indexSet(Value obj, Value idx, const Value& val, int line);
    Value binaryOpDispatch(const std::string& op, Value l, Value r, int line);

    void assignTo(Node* target, const Value& val, EnvPtr env);

    [[noreturn]] void throwError(const std::string& type, const std::string& msg, int line);

    void registerBuiltins();
    void loadModule(const std::string& moduleName, EnvPtr env, int line);
    std::vector<std::string> loadedModules;
    std::string baseDir;

    friend std::string valueToString(const Value& v, bool repr);
};

std::string valueToString(const Value& v, bool repr = false);
std::string valueKind(const Value& v);
bool valuesEqual(const Value& a, const Value& b);
bool isTruthy(const Value& v);
