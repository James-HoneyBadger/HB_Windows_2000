#ifndef TW_ENGINE_H
#define TW_ENGINE_H
#include <string>
#include <vector>

namespace tw {
enum Language { BASIC, PILOT, LOGO };
struct Line {
    double x1, y1, x2, y2;
    unsigned long color;
};
struct Host {
    virtual ~Host() {}
    virtual void print(const std::string &text) = 0;
    virtual bool input(const std::string &prompt, std::string &text) = 0;
    virtual bool stopped() = 0;
};
struct Result {
    bool ok;
    std::string error;
    std::vector<Line> drawing;
    Result() : ok(false) {}
};
Result run(Language language, const std::string &source, Host &host);
} // namespace tw
#endif
