#include "engine.h"
#include <map>
#include <sstream>
#include <stdexcept>
#include <stdlib.h>
#include <math.h>
#include <ctype.h>
#include <algorithm>

namespace tw {
namespace {
typedef std::string S;
typedef std::vector<S> Strings;
S trim(const S &s) {
    S::size_type a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == S::npos ? S() : s.substr(a, b - a + 1);
}
S upper(S s) {
    for (size_t i = 0; i < s.size(); ++i)
        s[i] = char(::toupper((unsigned char)s[i]));
    return s;
}
S number(double n) {
    std::ostringstream o;
    o.precision(12);
    o << n;
    return o.str();
}
void fail(const S &s) { throw std::runtime_error(s); }
bool starts(const S &s, const S &word) {
    S u = upper(s);
    return u == word || (u.size() > word.size() && u.compare(0, word.size(), word) == 0 &&
                         ::isspace((unsigned char)u[word.size()]));
}
S rest(const S &s) {
    size_t p = s.find_first_of(" \t");
    return p == S::npos ? S() : trim(s.substr(p));
}
bool name(const S &s) {
    if (s.empty() || !(::isalpha((unsigned char)s[0]) || s[0] == '_'))
        return false;
    for (size_t i = 1; i < s.size(); ++i)
        if (!::isalnum((unsigned char)s[i]) && s[i] != '_' &&
            !(s[i] == '$' && i + 1 == s.size()))
            return false;
    return true;
}
struct Value {
    bool text;
    double n;
    S s;
    Value(double v = 0) : text(false), n(v) {}
    Value(const S &v) : text(true), n(0), s(v) {}
    S str() const { return text ? s : number(n); }
    double num() const {
        if (text)
            fail("Number required");
        return n;
    }
    bool truth() const { return text ? !s.empty() : n != 0; }
};
typedef std::map<S, Value> Vars;
struct Expr {
    S s;
    size_t p;
    Vars &v;
    unsigned depth;
    Expr(const S &t, Vars &vars) : s(t), p(0), v(vars), depth(0) {}
    void ws() {
        while (p < s.size() && ::isspace((unsigned char)s[p]))
            ++p;
    }
    bool take(const S &t) {
        ws();
        if (s.compare(p, t.size(), t) == 0) {
            p += t.size();
            return true;
        }
        return false;
    }
    Value atom() {
        ws();
        if (++depth > 64)
            fail("Expression too deep");
        Value r;
        if (take("(")) {
            r = compare();
            if (!take(")"))
                fail("Expected )");
        } else if (take("-"))
            r = Value(-atom().num());
        else if (take("+"))
            r = Value(atom().num());
        else if (take("\"")) {
            size_t q = s.find('"', p);
            if (q == S::npos)
                fail("Unclosed string");
            r = Value(s.substr(p, q - p));
            p = q + 1;
        } else if (p < s.size() && (::isdigit((unsigned char)s[p]) || s[p] == '.')) {
            char *end = 0;
            const char *b = s.c_str() + p;
            double d = ::strtod(b, &end);
            if (end == b)
                fail("Bad number");
            p += end - b;
            r = Value(d);
        } else {
            bool marked = take("*");
            ws();
            size_t a = p;
            while (p < s.size() &&
                   (::isalnum((unsigned char)s[p]) || s[p] == '_' || s[p] == '$'))
                ++p;
            S id = upper(s.substr(a, p - a));
            if (!name(id))
                fail("Expected expression");
            if (marked && !take("*"))
                fail("Expected closing *");
            if (!marked && take("(")) {
                Value arg = compare();
                if (!take(")"))
                    fail("Expected )");
                if (id == "INT")
                    r = Value(::floor(arg.num()));
                else if (id == "ABS")
                    r = Value(::fabs(arg.num()));
                else if (id == "RND")
                    r = Value(double(::rand()) / (double(RAND_MAX) + 1.0));
                else if (id == "LEN")
                    r = Value(double(arg.str().size()));
                else
                    fail("Unknown function: " + id);
            } else {
                Vars::const_iterator it = v.find(id);
                if (it == v.end())
                    fail("Undefined variable: " + id);
                r = it->second;
            }
        }
        --depth;
        return r;
    }
    Value mul() {
        Value a = atom();
        for (;;) {
            if (take("*"))
                a = Value(a.num() * atom().num());
            else if (take("/")) {
                double b = atom().num();
                if (b == 0)
                    fail("Division by zero");
                a = Value(a.num() / b);
            } else
                return a;
        }
    }
    Value add() {
        Value a = mul();
        for (;;) {
            if (take("+")) {
                Value b = mul();
                a = (a.text || b.text) ? Value(a.str() + b.str()) : Value(a.n + b.n);
            } else if (take("-"))
                a = Value(a.num() - mul().num());
            else
                return a;
        }
    }
    Value compare() {
        Value a = add();
        S op;
        const char *ops[] = {"<=", ">=", "<>", "!=", "==", "=", "<", ">"};
        for (size_t i = 0; i < 8; ++i)
            if (take(ops[i])) {
                op = ops[i];
                break;
            }
        if (op.empty())
            return a;
        Value b = add();
        int c;
        if (a.text || b.text)
            c = a.str().compare(b.str());
        else
            c = a.n < b.n ? -1 : (a.n > b.n ? 1 : 0);
        return Value(double(op == "="                  ? c == 0
                            : op == "=="               ? c == 0
                            : op == "<>" || op == "!=" ? c != 0
                            : op == "<"                ? c < 0
                            : op == ">"                ? c > 0
                            : op == "<="               ? c <= 0
                                                       : c >= 0));
    }
    Value eval() {
        Value r = compare();
        ws();
        if (p != s.size())
            fail("Unexpected expression text: " + s.substr(p));
        return r;
    }
};
struct Row {
    S code;
    int physical;
};
struct Loop {
    S var;
    double end, step;
    size_t pc;
};
struct VM {
    Host &host;
    Result result;
    Vars vars;
    std::vector<Row> rows;
    std::map<S, size_t> labels;
    std::vector<size_t> calls;
    std::vector<Loop> loops;
    size_t pc;
    unsigned steps;
    bool done, match, pending;
    double x, y, heading;
    bool pen;
    unsigned long color;
    int line;
    VM(Host &h)
        : host(h), pc(0), steps(0), done(false), match(false), pending(false), x(0), y(0),
          heading(0), pen(true), color(0x000000), line(0) {}
    void tick() {
        if (host.stopped())
            fail("Stopped");
        if (++steps > 100000)
            fail("Instruction limit reached");
    }
    Value eval(const S &s) {
        if (s.size() > 4096)
            fail("Expression too long");
        return Expr(s, vars).eval();
    }
    S interpolate(const S &s) {
        S out;
        for (size_t i = 0; i < s.size();) {
            if (s[i] == '*') {
                size_t j = s.find('*', i + 1);
                if (j != S::npos) {
                    S id = upper(s.substr(i + 1, j - i - 1));
                    Vars::iterator v = vars.find(id);
                    if (v != vars.end()) {
                        out += v->second.str();
                        i = j + 1;
                        continue;
                    }
                }
            }
            out += s[i++];
        }
        return out;
    }
    void jump(const S &label) {
        std::map<S, size_t>::iterator it = labels.find(upper(trim(label)));
        if (it == labels.end())
            fail("Unknown label: " + label);
        pc = it->second;
    }
    void load(const S &source, Language lang) {
        std::istringstream in(source);
        S s;
        int n = 0;
        while (std::getline(in, s)) {
            ++n;
            s = trim(s);
            if (s.empty())
                continue;
            S label;
            if (lang == BASIC) {
                size_t k = s.find_first_not_of("0123456789");
                if (k != S::npos && k > 0 && ::isspace((unsigned char)s[k])) {
                    label = s.substr(0, k);
                    s = trim(s.substr(k));
                }
            }
            if (lang == PILOT && upper(s).compare(0, 2, "L:") == 0)
                label = trim(s.substr(2));
            if (!label.empty()) {
                label = upper(label);
                if (labels.count(label))
                    fail("Duplicate label: " + label);
                labels[label] = rows.size();
            }
            Row row;
            row.code = s;
            row.physical = n;
            rows.push_back(row);
        }
    }
    void assign(const S &s, bool literal) {
        size_t p = s.find('=');
        if (p == S::npos)
            fail("Expected assignment");
        S id = upper(trim(s.substr(0, p))), rhs = trim(s.substr(p + 1));
        if (!name(id))
            fail("Bad variable: " + id);
        if (literal && name(rhs) && !vars.count(upper(rhs)))
            vars[id] = Value(rhs);
        else
            vars[id] = eval(rhs);
    }
    void accept(const S &id, const S &prompt) {
        S key = upper(trim(id));
        if (!name(key))
            fail("Bad variable: " + id);
        S answer;
        if (!host.input(prompt, answer))
            fail("Input cancelled");
        char *e = 0;
        double d = ::strtod(answer.c_str(), &e);
        vars[key] =
            (!answer.empty() && e != answer.c_str() && *e == 0 && key[key.size() - 1] != '$')
                ? Value(d)
                : Value(answer);
    }
    size_t separator(const S &s, size_t from, const S &chars) {
        bool q = false;
        int nest = 0;
        for (size_t i = from; i < s.size(); ++i) {
            if (s[i] == '"')
                q = !q;
            if (!q) {
                if (s[i] == '(')
                    ++nest;
                else if (s[i] == ')')
                    --nest;
                else if (!nest && chars.find(s[i]) != S::npos)
                    return i;
            }
        }
        return S::npos;
    }
    void print(const S &s) {
        S out;
        size_t a = 0;
        while (a < s.size()) {
            size_t b = separator(s, a, ",;");
            S part = trim(s.substr(a, b == S::npos ? b : b - a));
            if (!part.empty()) {
                if (!out.empty())
                    out += " ";
                out += eval(part).str();
            }
            if (b == S::npos)
                break;
            a = b + 1;
        }
        host.print(out);
    }
    void basic(const S &s, unsigned depth = 0) {
        if (depth > 32)
            fail("Nested IF limit");
        S u = upper(s), arg = rest(s);
        if (s.empty() || starts(s, "REM") || s[0] == '\'')
            return;
        if (u == "END" || u == "STOP") {
            done = true;
            return;
        }
        if (starts(s, "PRINT")) {
            print(arg);
            return;
        }
        if (starts(s, "LET")) {
            assign(arg, false);
            return;
        }
        if (starts(s, "INPUT")) {
            size_t p = separator(arg, 0, ";,");
            if (p == S::npos)
                accept(arg, arg + "?");
            else
                accept(arg.substr(p + 1), eval(trim(arg.substr(0, p))).str());
            return;
        }
        if (starts(s, "GOTO")) {
            jump(arg);
            return;
        }
        if (starts(s, "GOSUB")) {
            calls.push_back(pc);
            jump(arg);
            return;
        }
        if (u == "RETURN") {
            if (calls.empty())
                fail("RETURN without GOSUB");
            pc = calls.back();
            calls.pop_back();
            return;
        }
        if (starts(s, "IF")) {
            size_t p = upper(arg).find(" THEN ");
            if (p == S::npos)
                fail("Expected THEN");
            if (eval(arg.substr(0, p)).truth()) {
                S tail = trim(arg.substr(p + 6));
                if (tail.find_first_not_of("0123456789") == S::npos)
                    jump(tail);
                else
                    basic(tail, depth + 1);
            }
            return;
        }
        if (starts(s, "FOR")) {
            size_t eq = arg.find('='), to = upper(arg).find(" TO ");
            if (eq == S::npos || to == S::npos || to < eq)
                fail("Bad FOR");
            S id = upper(trim(arg.substr(0, eq)));
            if (!name(id))
                fail("Bad loop variable");
            size_t st = upper(arg).find(" STEP ", to + 4);
            double begin = eval(arg.substr(eq + 1, to - eq - 1)).num(),
                   end = eval(arg.substr(to + 4, st == S::npos ? st : st - to - 4)).num(),
                   step = st == S::npos ? 1 : eval(arg.substr(st + 6)).num();
            if (step == 0)
                fail("Zero STEP");
            vars[id] = Value(begin);
            if ((step > 0 && begin > end) || (step < 0 && begin < end)) {
                unsigned nest = 1;
                while (pc < rows.size() && nest) {
                    if (starts(rows[pc].code, "FOR"))
                        ++nest;
                    else if (starts(rows[pc].code, "NEXT"))
                        --nest;
                    ++pc;
                }
                if (nest)
                    fail("FOR without NEXT");
                return;
            }
            Loop l;
            l.var = id;
            l.end = end;
            l.step = step;
            l.pc = pc;
            loops.push_back(l);
            return;
        }
        if (starts(s, "NEXT")) {
            if (loops.empty())
                fail("NEXT without FOR");
            Loop l = loops.back();
            if (!arg.empty() && upper(arg) != l.var)
                fail("Mismatched NEXT");
            double n = vars[l.var].num() + l.step;
            vars[l.var] = Value(n);
            if ((l.step > 0 && n <= l.end) || (l.step < 0 && n >= l.end))
                pc = l.pc;
            else
                loops.pop_back();
            return;
        }
        size_t eq = s.find('=');
        if (eq != S::npos && name(trim(s.substr(0, eq)))) {
            assign(s, false);
            return;
        }
        fail("Unknown BASIC command: " + s);
    }
    void pilot(const S &s) {
        S u = upper(s);
        if (u == "END" || u == "E:") {
            done = true;
            return;
        }
        size_t p = s.find(':');
        if (p == S::npos)
            fail("Expected PILOT command:");
        S op = upper(trim(s.substr(0, p))), arg = trim(s.substr(p + 1));
        if (op == "L" || op == "R")
            return;
        if (op == "U" || op == "C") {
            assign(arg, op == "U");
            return;
        }
        if (op == "A") {
            accept(arg, arg + "?");
            return;
        }
        if (op == "Y" || op == "N") {
            match = eval(arg).truth();
            pending = true;
            return;
        }
        if (op == "T" || op == "J") {
            bool yes = !pending || match;
            pending = false;
            if (yes) {
                if (op == "T")
                    host.print(interpolate(arg));
                else
                    jump(arg);
            }
            return;
        }
        if (op == "MT") {
            if (match)
                host.print(interpolate(arg));
            return;
        }
        if (op == "M") {
            if (match)
                jump(arg);
            return;
        }
        if (op.size() > 3 && op.substr(0, 2) == "J(" && op[op.size() - 1] == ')') {
            if (eval(s.substr(2, p - 3)).truth())
                jump(arg);
            return;
        }
        fail("Unknown PILOT command: " + op);
    }
    void move(double nx, double ny) {
        if (::fabs(nx) > 1000000 || ::fabs(ny) > 1000000)
            fail("Turtle out of range");
        if (pen) {
            Line l = {x, y, nx, ny, color};
            result.drawing.push_back(l);
        }
        x = nx;
        y = ny;
    }
    Strings tokens(const S &s) {
        Strings t;
        S word;
        bool comment = false;
        for (size_t i = 0; i < s.size(); ++i) {
            char c = s[i];
            if (comment) {
                if (c == '\n')
                    comment = false;
                else
                    continue;
            }
            if (c == ';') {
                comment = true;
                c = ' ';
            }
            if (::isspace((unsigned char)c) || c == '[' || c == ']') {
                if (!word.empty()) {
                    t.push_back(word);
                    word.erase();
                }
                if (c == '[' || c == ']')
                    t.push_back(S(1, c));
            } else
                word += c;
        }
        if (!word.empty())
            t.push_back(word);
        return t;
    }
    double arg(const Strings &t, size_t &i, size_t end) {
        if (i >= end)
            fail("Missing Logo argument");
        return eval(t[i++]).num();
    }
    void logo(const Strings &t, size_t a, size_t end, unsigned depth) {
        if (depth > 32)
            fail("Logo nesting limit");
        for (size_t i = a; i < end;) {
            tick();
            S op = upper(t[i++]);
            if (op == "REPEAT") {
                double n = arg(t, i, end);
                if (n < 0 || n > 10000 || n != ::floor(n))
                    fail("Bad REPEAT count");
                if (i >= end || t[i++] != "[")
                    fail("Expected [");
                size_t begin = i;
                unsigned nest = 1;
                while (i < end && nest) {
                    if (t[i] == "[")
                        ++nest;
                    else if (t[i] == "]")
                        --nest;
                    ++i;
                }
                if (nest)
                    fail("Expected ]");
                for (int k = 0; k < int(n); ++k) {
                    tick();
                    logo(t, begin, i - 1, depth + 1);
                }
            } else if (op == "FD" || op == "FORWARD" || op == "BK" || op == "BACK" ||
                       op == "BACKWARD") {
                double d = arg(t, i, end);
                if (op == "BK" || op == "BACK" || op == "BACKWARD")
                    d = -d;
                double radians = heading * 3.141592653589793 / 180;
                move(x + d * ::cos(radians), y - d * ::sin(radians));
            } else if (op == "RT" || op == "RIGHT" || op == "LT" || op == "LEFT") {
                double d = arg(t, i, end);
                heading = ::fmod(heading + (op == "RT" || op == "RIGHT" ? d : -d), 360.0);
            } else if (op == "PU" || op == "PENUP")
                pen = false;
            else if (op == "PD" || op == "PENDOWN")
                pen = true;
            else if (op == "CS" || op == "CLEARSCREEN") {
                result.drawing.clear();
                x = y = heading = 0;
            } else if (op == "HOME") {
                move(0, 0);
                heading = 0;
            } else if (op == "SETXY") {
                double nx = arg(t, i, end), ny = arg(t, i, end);
                move(nx, -ny);
            } else if (op == "HEADING")
                host.print(number(heading));
            else if (op == "POSITION")
                host.print(number(x) + ", " + number(-y));
            else if (op == "SETCOLOR" || op == "COLOR" || op == "SETCOLOUR") {
                if (i >= end)
                    fail("Missing color");
                S c = upper(t[i++]);
                if (c == "RED" || c == "\"RED\"")
                    color = 0xff0000;
                else if (c == "BLUE" || c == "\"BLUE\"")
                    color = 0x0000ff;
                else if (c == "GREEN" || c == "\"GREEN\"")
                    color = 0x008000;
                else if (c == "BLACK" || c == "\"BLACK\"")
                    color = 0;
                else
                    fail("Unknown color");
            } else
                fail("Unknown Logo command: " + op);
        }
    }
    Result run(Language lang, const S &source) {
        try {
            if (source.size() > 262144)
                fail("Program too large");
            if (lang == LOGO) {
                Strings t = tokens(source);
                logo(t, 0, t.size(), 0);
            } else {
                load(source, lang);
                while (pc < rows.size() && !done) {
                    tick();
                    Row row = rows[pc++];
                    line = row.physical;
                    if (lang == BASIC)
                        basic(row.code);
                    else
                        pilot(row.code);
                }
                if (!loops.empty() && !done)
                    fail("FOR without NEXT");
            }
            result.ok = true;
        } catch (const std::exception &e) {
            result.error = (line ? "Line " + number(line) + ": " : "") + e.what();
        }
        return result;
    }
};
} // namespace
Result run(Language lang, const std::string &source, Host &host) {
    VM vm(host);
    return vm.run(lang, source);
}
} // namespace tw
