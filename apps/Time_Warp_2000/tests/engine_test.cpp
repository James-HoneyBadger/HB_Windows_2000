#include "../src/engine.h"
#include <iostream>
#include <math.h>
#include <stdlib.h>
struct TestHost : tw::Host {
    std::string output, answer;
    bool cancel;
    TestHost() : cancel(false) {}
    void print(const std::string &s) { output += s + "\n"; }
    bool input(const std::string &, std::string &s) {
        s = answer;
        return true;
    }
    bool stopped() { return cancel; }
};
void check(bool b, const char *s) {
    if (!b) {
        std::cerr << "FAIL: " << s << "\n";
        ::exit(1);
    }
}
int main() {
    TestHost h;
    tw::Result r;
    r = tw::run(tw::BASIC, "10 LET X = 2+3\n20 PRINT X\n30 END", h);
    check(r.ok && h.output == "5\n", "arithmetic");
    h.output = "";
    r = tw::run(tw::BASIC, "FOR I = 1 TO 3\nPRINT I\nNEXT I\nEND", h);
    check(r.ok && h.output == "1\n2\n3\n", "FOR");
    h.output = "";
    r = tw::run(tw::BASIC, "10 GOSUB 100\n20 END\n100 PRINT \"sub\"\n110 RETURN", h);
    check(r.ok && h.output == "sub\n", "GOSUB");
    h.output = "";
    r = tw::run(tw::BASIC, "FOR I=3 TO 1\nPRINT I\nNEXT I\nPRINT 7", h);
    check(r.ok && h.output == "7\n", "empty loop");
    h.output = "";
    h.answer = "6";
    r = tw::run(tw::BASIC, "INPUT \"Number\"; X\nIF X = 6 THEN PRINT X*2", h);
    check(r.ok && h.output == "12\n", "INPUT/IF");
    r = tw::run(tw::BASIC, "PRINT 1/0", h);
    check(!r.ok && r.error.find("Division by zero") != std::string::npos, "division error");
    r = tw::run(tw::BASIC, "BOGUS 123", h);
    check(!r.ok, "unknown BASIC");
    h.output = "";
    r = tw::run(tw::PILOT, "U:NAME=Alice\nT:Hello *NAME*\nEND", h);
    check(r.ok && h.output == "Hello Alice\n", "PILOT");
    h.output = "";
    r = tw::run(tw::PILOT, "U:A=2\nC:B=*A*+3\nJ(B=5):OK\nT:Wrong\nL:OK\nT:*B*\nEND", h);
    check(r.ok && h.output == "5\n", "PILOT conditional jump");
    r = tw::run(tw::LOGO, "REPEAT 4 [\n FD 40 RT 90\n]", h);
    check(r.ok && r.drawing.size() == 4 && ::fabs(r.drawing.back().x2) < 1e-8 &&
              ::fabs(r.drawing.back().y2) < 1e-8,
          "Logo square");
    r = tw::run(tw::LOGO, "PU FD 10 PD REPEAT 2 [REPEAT 2 [FD 10 RT 90]]", h);
    check(r.ok && r.drawing.size() == 4, "nested Logo and pen");
    r = tw::run(tw::LOGO, "REPEAT 2 [ FD 1", h);
    check(!r.ok, "malformed Logo");
    h.cancel = true;
    r = tw::run(tw::BASIC, "10 GOTO 10", h);
    check(!r.ok && r.error == "Stopped", "cancel");
    h.cancel = false;
    r = tw::run(tw::BASIC, "10 GOTO 10", h);
    check(!r.ok && r.error.find("Instruction limit") != std::string::npos, "runaway guard");
    std::cout << "14 engine checks passed\n";
    return 0;
}
