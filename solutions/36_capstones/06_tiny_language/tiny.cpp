// tiny_language: solution
#include "tiny.hpp"

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <map>
#include <unordered_map>
#include <utility>

namespace tiny {
namespace {

bool is_digit(char c) { return c >= '0' && c <= '9'; }
bool is_letter(char c) { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || c == '_'; }

const std::map<std::string, Kind, std::less<>> keywords{
    {"let", Kind::let_},     {"fn", Kind::fn_},     {"return", Kind::return_}, {"if", Kind::if_},   {"else", Kind::else_}, {"while", Kind::while_},
    {"print", Kind::print_}, {"true", Kind::true_}, {"false", Kind::false_},   {"nil", Kind::nil_}, {"and", Kind::and_},   {"or", Kind::or_},
};
// Two characters come first, so that "<=" isn't read as "<" and "=".
const std::vector<std::pair<std::string_view, Kind>> symbols{
    {"==", Kind::equal}, {"!=", Kind::not_equal}, {"<=", Kind::less_equal}, {">=", Kind::greater_equal},
    {"=", Kind::assign}, {"!", Kind::not_}, {"<", Kind::less}, {">", Kind::greater},
    {"(", Kind::left_paren}, {")", Kind::right_paren}, {"{", Kind::left_brace}, {"}", Kind::right_brace},
    {",", Kind::comma}, {";", Kind::semicolon}, {"+", Kind::plus}, {"-", Kind::minus}, {"*", Kind::star}, {"/", Kind::slash}, {"%", Kind::percent},
};

}  // namespace

std::vector<Token> tokenize(std::string_view source) {
    std::vector<Token> out;
    int line = 1;
    std::size_t i = 0;
    while (i < source.size()) {
        const char c = source[i];
        if (c == '\n') ++line;
        if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
            ++i;
        } else if (source.substr(i).starts_with("//")) {
            i = std::min(source.find('\n', i), source.size());
        } else if (is_digit(c)) {
            const std::size_t start = i;
            while (i < source.size() && is_digit(source[i])) ++i;
            if (i + 1 < source.size() && source[i] == '.' && is_digit(source[i + 1])) {
                ++i;
                while (i < source.size() && is_digit(source[i])) ++i;
            }
            out.push_back({Kind::number, std::string(source.substr(start, i - start)), line});
        } else if (is_letter(c)) {
            const std::size_t start = i;
            while (i < source.size() && (is_letter(source[i]) || is_digit(source[i]))) ++i;
            const auto word = source.substr(start, i - start);
            const auto keyword = keywords.find(word);
            out.push_back({keyword == keywords.end() ? Kind::name : keyword->second, std::string(word), line});
        } else if (c == '"') {
            const int start = line;
            std::string text;
            for (++i; i < source.size() && source[i] != '"'; ++i) {
                if (source[i] == '\n') ++line;
                if (source[i] != '\\') {
                    text += source[i];
                    continue;
                }
                const char e = ++i < source.size() ? source[i] : '\0';
                if (e != 'n' && e != '"' && e != '\\') throw CompileError(line, "unknown escape in a string");
                text += e == 'n' ? '\n' : e;
            }
            if (i >= source.size()) throw CompileError(start, "this string has no end");
            ++i;
            out.push_back({Kind::string, text, start});
        } else {
            const auto symbol = std::ranges::find_if(symbols, [&](const auto& s) { return source.substr(i).starts_with(s.first); });
            if (symbol == symbols.end()) throw CompileError(line, std::string("unexpected character '") + c + "'");
            out.push_back({symbol->second, std::string(symbol->first), line});
            i += symbol->first.size();
        }
    }
    out.push_back({Kind::end, "end of the program", line});
    return out;
}

namespace {

// Reads tokens and writes bytecode in one pass, without a syntax tree. That's
// fast and short. A tree pays off as soon as you want to optimise, check
// types, or show the program in an editor.
class Compiler {
public:
    Compiler(std::vector<Token> tokens, const Limits& limits) : tokens_(std::move(tokens)), limits_(limits) {}

    std::shared_ptr<const Function> program() {
        current_.function = std::make_shared<Function>();
        current_.locals.push_back({"", 0});  // slot 0 is the function itself
        while (peek().kind != Kind::end) statement();
        finish(peek().line);
        return current_.function;
    }

private:
    struct Local {
        std::string name;
        int depth;
    };
    // What belongs to the function that is being compiled.
    struct Scope {
        std::shared_ptr<Function> function;
        std::vector<Local> locals;  // the index is the slot on the stack
        int depth = 0;              // 0: outside of all blocks
        bool is_program = true;
    };
    // Counts how deep the parser's own recursion is.
    struct Nesting {
        Compiler& c;
        explicit Nesting(Compiler& compiler) : c(compiler) {
            if (++c.nesting_ > c.limits_.nesting) {
                --c.nesting_;  // no destructor runs if the constructor throws
                throw CompileError(c.peek().line, "too deeply nested");
            }
        }
        ~Nesting() { --c.nesting_; }
        Nesting(const Nesting&) = delete;
        Nesting& operator=(const Nesting&) = delete;
    };

    std::vector<Token> tokens_;
    Limits limits_;
    std::size_t pos_ = 0;
    int nesting_ = 0;
    Scope current_;

    // ---- tokens
    const Token& peek() const { return tokens_[pos_]; }
    Token take() { return tokens_[pos_ + 1 < tokens_.size() ? pos_++ : pos_]; }  // never moves past the end token
    bool match(Kind kind) {
        if (peek().kind != kind) return false;
        take();
        return true;
    }
    Token expect(Kind kind, const std::string& what) {
        if (peek().kind != kind) throw CompileError(peek().line, "expected " + what + " but found '" + peek().text + "'");
        return take();
    }

    // ---- output
    std::vector<Instruction>& code() { return current_.function->code; }
    void emit(Op op, int line, int arg = 0) { code().push_back({op, arg, line}); }
    int constant(Value value) {
        current_.function->constants.push_back(std::move(value));
        return static_cast<int>(current_.function->constants.size()) - 1;
    }
    int here() { return static_cast<int>(code().size()); }
    // Jumps forward don't know their target yet. They are written with a gap,
    // and the gap is filled when the target is reached.
    int emit_jump(Op op, int line) {
        emit(op, line, -1);
        return here() - 1;
    }
    void land(int jump) { code()[static_cast<std::size_t>(jump)].arg = here(); }
    void finish(int line) {
        emit(Op::nil, line);
        emit(Op::return_, line);
    }

    // ---- statements
    void statement() {
        const Nesting guard(*this);
        const Token t = peek();
        switch (t.kind) {
            case Kind::let_: return let();
            case Kind::fn_: return function();
            case Kind::if_: return if_statement();
            case Kind::while_: return while_statement();
            case Kind::left_brace:
                take();
                return block();
            case Kind::print_:
                take();
                expression();
                expect(Kind::semicolon, "';'");
                return emit(Op::print, t.line);
            case Kind::return_:
                take();
                if (current_.is_program) throw CompileError(t.line, "return outside of a function");
                if (peek().kind == Kind::semicolon)
                    emit(Op::nil, t.line);
                else
                    expression();
                expect(Kind::semicolon, "';'");
                return emit(Op::return_, t.line);
            default:
                expression();
                expect(Kind::semicolon, "';'");
                return emit(Op::pop, t.line);  // every statement leaves the stack as it was
        }
    }

    void block() {
        ++current_.depth;
        while (peek().kind != Kind::right_brace && peek().kind != Kind::end) statement();
        const int line = expect(Kind::right_brace, "'}'").line;
        --current_.depth;
        while (current_.locals.back().depth > current_.depth) {
            emit(Op::pop, line);
            current_.locals.pop_back();
        }
    }

    void add_local(const Token& name) {
        for (const auto& local : current_.locals)
            if (local.name == name.text && local.depth == current_.depth) throw CompileError(name.line, "'" + name.text + "' exists already in this block");
        current_.locals.push_back({name.text, current_.depth});
    }

    void let() {
        take();
        const Token name = expect(Kind::name, "a name");
        expect(Kind::assign, "'='");
        expression();
        expect(Kind::semicolon, "';'");
        // A local needs no instruction at all: its value is already on the
        // stack, exactly in the slot where the compiler will look for it. And
        // because it is added only now, `let x = x;` still finds the outer x.
        if (current_.depth > 0)
            add_local(name);
        else
            emit(Op::define_global, name.line, constant(name.text));
    }

    void function() {
        const Token keyword = take();
        if (current_.depth > 0) throw CompileError(keyword.line, "functions can't be defined inside a block");
        const Token name = expect(Kind::name, "the name of the function");

        Scope inner;
        inner.function = std::make_shared<Function>();
        inner.function->name = name.text;
        inner.locals.push_back({"", 0});
        inner.depth = 1;
        inner.is_program = false;
        Scope outer = std::exchange(current_, std::move(inner));

        expect(Kind::left_paren, "'('");
        if (peek().kind != Kind::right_paren) do {
                add_local(expect(Kind::name, "a parameter"));
                ++current_.function->parameters;
            } while (match(Kind::comma));
        expect(Kind::right_paren, "')'");
        expect(Kind::left_brace, "'{'");
        while (peek().kind != Kind::right_brace && peek().kind != Kind::end) statement();
        finish(expect(Kind::right_brace, "'}'").line);  // return_ clears the locals

        std::shared_ptr<const Function> done = current_.function;
        current_ = std::move(outer);
        emit(Op::constant, name.line, constant(done));
        emit(Op::define_global, name.line, constant(name.text));
    }

    int condition() {
        expect(Kind::left_paren, "'('");
        expression();
        const int line = expect(Kind::right_paren, "')'").line;
        return emit_jump(Op::jump_if_false, line);
    }

    // `let` as the only statement of an if would leave a value behind in only
    // one of two cases, so the body always gets a scope of its own.
    void body() {
        ++current_.depth;
        statement();
        --current_.depth;
        while (current_.locals.back().depth > current_.depth) {
            emit(Op::pop, peek().line);
            current_.locals.pop_back();
        }
    }

    void if_statement() {
        const int line = take().line;
        const int to_else = condition();
        emit(Op::pop, line);  // jump_if_false leaves the condition, so both ways drop it
        body();
        const int to_end = emit_jump(Op::jump, line);
        land(to_else);
        emit(Op::pop, line);
        if (match(Kind::else_)) body();
        land(to_end);
    }

    void while_statement() {
        const int line = take().line;
        const int start = here();
        const int to_end = condition();
        emit(Op::pop, line);
        body();
        emit(Op::jump, line, start);
        land(to_end);
        emit(Op::pop, line);
    }

    // ---- expressions
    static int level_of(Kind kind) {
        switch (kind) {
            case Kind::or_: return 1;
            case Kind::and_: return 2;
            case Kind::equal: case Kind::not_equal: return 3;
            case Kind::less: case Kind::less_equal: case Kind::greater: case Kind::greater_equal: return 4;
            case Kind::plus: case Kind::minus: return 5;
            case Kind::star: case Kind::slash: case Kind::percent: return 6;
            default: return -1;  // not an operator between two operands
        }
    }
    static Op op_of(Kind kind) {
        switch (kind) {
            case Kind::equal: return Op::equal;
            case Kind::not_equal: return Op::not_equal;
            case Kind::less: return Op::less;
            case Kind::less_equal: return Op::less_equal;
            case Kind::greater: return Op::greater;
            case Kind::greater_equal: return Op::greater_equal;
            case Kind::plus: return Op::add;
            case Kind::minus: return Op::subtract;
            case Kind::star: return Op::multiply;
            case Kind::slash: return Op::divide;
            default: return Op::modulo;
        }
    }

    void expression() { binary(0); }

    void binary(int level) {
        const Nesting guard(*this);
        operand(level == 0);
        while (level_of(peek().kind) >= std::max(level, 1)) {
            const Token op = take();
            const int next = level_of(op.kind) + 1;
            if (op.kind == Kind::and_ || op.kind == Kind::or_) {
                // The left value is the result, unless we need the right one.
                int to_end = 0;
                if (op.kind == Kind::and_) {
                    to_end = emit_jump(Op::jump_if_false, op.line);
                } else {
                    const int to_right = emit_jump(Op::jump_if_false, op.line);
                    to_end = emit_jump(Op::jump, op.line);
                    land(to_right);
                }
                emit(Op::pop, op.line);
                binary(next);
                land(to_end);
            } else {
                binary(next);
                emit(op_of(op.kind), op.line);
            }
        }
        if (peek().kind == Kind::assign) throw CompileError(peek().line, "only a name can be assigned to");
    }

    void operand(bool may_assign) {
        const Nesting guard(*this);
        const Token t = take();
        switch (t.kind) {
            case Kind::number: {
                const double n = std::strtod(t.text.c_str(), nullptr);  // never throws, unlike std::stod
                emit(Op::constant, t.line, constant(n));
                break;
            }
            case Kind::string: emit(Op::constant, t.line, constant(t.text)); break;
            case Kind::true_: emit(Op::constant, t.line, constant(true)); break;
            case Kind::false_: emit(Op::constant, t.line, constant(false)); break;
            case Kind::nil_: emit(Op::nil, t.line); break;
            case Kind::name: variable(t, may_assign); break;
            case Kind::left_paren:
                expression();
                expect(Kind::right_paren, "')'");
                break;
            case Kind::minus:
            case Kind::not_:
                operand(false);  // binds more strongly than any operator between two operands
                emit(t.kind == Kind::minus ? Op::negate : Op::not_, t.line);
                return;  // the calls behind it were already read with the operand
            default: throw CompileError(t.line, "expected a value but found '" + t.text + "'");
        }
        while (peek().kind == Kind::left_paren) {
            const int line = take().line;
            int arguments = 0;
            if (peek().kind != Kind::right_paren) do {
                    expression();
                    ++arguments;
                } while (match(Kind::comma));
            expect(Kind::right_paren, "')'");
            emit(Op::call, line, arguments);
        }
    }

    void variable(const Token& name, bool may_assign) {
        int slot = static_cast<int>(current_.locals.size()) - 1;
        while (slot > 0 && current_.locals[static_cast<std::size_t>(slot)].name != name.text) --slot;  // the innermost first
        const bool local = slot > 0;
        const int arg = local ? slot : constant(name.text);
        if (may_assign && match(Kind::assign)) {
            expression();
            emit(local ? Op::set_local : Op::set_global, name.line, arg);
        } else {
            emit(local ? Op::get_local : Op::get_global, name.line, arg);
        }
    }
};
// One gap: the compiler counts slots as if the stack held only locals. In
// `1 + { let x ... }` that would be wrong, but blocks aren't expressions here.

class Machine {
public:
    Machine(std::string& output, const Limits& limits) : output_(output), limits_(limits) {}

    void run(std::shared_ptr<const Function> program) {
        stack_.push_back(program);
        frames_.push_back({program.get(), 0, 0});
        while (true) {
            Frame& frame = frames_.back();
            const Instruction in = frame.function->code[frame.next++];
            line_ = in.line;
            if (++steps_ > limits_.steps) fail("too many steps");
            switch (in.op) {
                case Op::constant: push(frame.function->constants[static_cast<std::size_t>(in.arg)]); break;
                case Op::nil: push({}); break;
                case Op::pop: stack_.pop_back(); break;
                case Op::get_local: push(Value(stack_[frame.base + static_cast<std::size_t>(in.arg)])); break;
                case Op::set_local: stack_[frame.base + static_cast<std::size_t>(in.arg)] = stack_.back(); break;
                case Op::define_global: globals_[name(frame, in)] = pop(); break;
                case Op::get_global: push(global(name(frame, in))); break;
                case Op::set_global: global(name(frame, in)) = stack_.back(); break;
                case Op::equal: case Op::not_equal: {
                    const Value b = pop(), a = pop();
                    push((a == b) == (in.op == Op::equal));  // std::variant compares type and value
                    break;
                }
                case Op::add:
                    if (std::holds_alternative<std::string>(stack_.back()) && std::holds_alternative<std::string>(stack_[stack_.size() - 2])) {
                        const std::string b = std::get<std::string>(pop());
                        std::get<std::string>(stack_.back()) += b;
                        break;
                    }
                    [[fallthrough]];
                case Op::subtract: case Op::multiply: case Op::divide: case Op::modulo:
                case Op::less: case Op::less_equal: case Op::greater: case Op::greater_equal: arithmetic(in.op); break;
                case Op::negate: push(-number(pop())); break;
                case Op::not_: push(!truthy(pop())); break;
                case Op::jump: frame.next = static_cast<std::size_t>(in.arg); break;
                case Op::jump_if_false:
                    if (!truthy(stack_.back())) frame.next = static_cast<std::size_t>(in.arg);
                    break;
                case Op::call: call(static_cast<std::size_t>(in.arg)); break;  // `frame` is invalid after this
                case Op::return_: {
                    Value result = pop();
                    stack_.resize(frame.base);
                    frames_.pop_back();
                    if (frames_.empty()) return;
                    push(std::move(result));
                    break;
                }
                case Op::print: output_ += show(pop()) + "\n"; break;
            }
        }
    }

private:
    struct Frame {
        const Function* function;  // kept alive by the stack: slot 0 holds it
        std::size_t next;          // instruction
        std::size_t base;          // where its slots begin on the stack
    };
    std::string& output_;
    Limits limits_;
    std::vector<Value> stack_;
    // Tiny's calls don't use the stack of C++. So deep recursion in a program
    // is an ordinary error, not a crash of the host.
    std::vector<Frame> frames_;
    std::unordered_map<std::string, Value> globals_;
    long long steps_ = 0;
    int line_ = 0;

    [[noreturn]] void fail(const std::string& what) const { throw RuntimeError(line_, what); }

    void push(Value v) { stack_.push_back(std::move(v)); }
    Value pop() {
        Value v = std::move(stack_.back());
        stack_.pop_back();
        return v;
    }
    static bool truthy(const Value& v) {
        if (auto* b = std::get_if<bool>(&v)) return *b;
        return !std::holds_alternative<std::monostate>(v);
    }
    double number(const Value& v) const {
        if (auto* n = std::get_if<double>(&v)) return *n;
        fail("expected a number, not " + show(v));
    }
    static const std::string& name(const Frame& frame, const Instruction& in) {
        return std::get<std::string>(frame.function->constants[static_cast<std::size_t>(in.arg)]);
    }
    // Looking up a name costs a hash each time. Lua and Python avoid most of
    // that by remembering where they found it (inline caching).
    Value& global(const std::string& name) {
        const auto it = globals_.find(name);
        if (it == globals_.end()) fail("unknown variable '" + name + "'");
        return it->second;
    }

    void arithmetic(Op op) {
        const double b = number(pop()), a = number(pop());
        if ((op == Op::divide || op == Op::modulo) && b == 0) fail("division by zero");
        switch (op) {
            case Op::add: return push(a + b);
            case Op::subtract: return push(a - b);
            case Op::multiply: return push(a * b);
            case Op::divide: return push(a / b);
            case Op::modulo: return push(std::fmod(a, b));
            case Op::less: return push(a < b);
            case Op::less_equal: return push(a <= b);
            case Op::greater: return push(a > b);
            default: return push(a >= b);
        }
    }

    void call(std::size_t arguments) {
        const std::size_t base = stack_.size() - arguments - 1;
        const auto* function = std::get_if<std::shared_ptr<const Function>>(&stack_[base]);
        if (!function) fail(show(stack_[base]) + " is not a function");
        if (static_cast<std::size_t>((*function)->parameters) != arguments)
            fail((*function)->name + " takes " + std::to_string((*function)->parameters) + " arguments, not " + std::to_string(arguments));
        if (frames_.size() >= limits_.calls) fail("too many calls inside each other");
        frames_.push_back({function->get(), 0, base});  // the arguments are already in slots 1, 2, ...
    }
};

}  // namespace

std::shared_ptr<const Function> compile(std::string_view source, const Limits& limits) {
    return Compiler(tokenize(source), limits).program();
}

void run(std::string_view source, std::string& output, const Limits& limits) {
    Machine(output, limits).run(compile(source, limits));
}

}  // namespace tiny
