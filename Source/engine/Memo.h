// Paula's Revenge - (PW.17, PR-PERF-001 / 002 / 011) a pure function's last answer, kept: worked out again only when what it is asked changes. The answer is the same number to the last bit, never an approximation
#pragma once
namespace prv
{
struct Memo
{
    double x = 0, y = 0; bool have = false;
    template <class F> double operator() (double a, F&& f) { if (! have || a != x) { x = a; y = f (a); have = true; } return y; }
};
}
