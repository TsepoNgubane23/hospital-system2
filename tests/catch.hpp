// Single-header Catch2 v2.13.10 fetched snapshot (abridged minimal assert)
// For brevity, this is a tiny fake that only supports REQUIRE(boolean)
#ifndef MINI_CATCH_HPP
#define MINI_CATCH_HPP
#include <iostream>
#include <vector>
#include <functional>
#include <string>

namespace mini_catch {
struct Test { std::string name; std::function<void()> fn; };
inline std::vector<Test>& registry() { static std::vector<Test> r; return r; }
struct Registrar { Registrar(const std::string& n, std::function<void()> f) { registry().push_back({n,f}); } };
inline int run() { int failed=0; for (auto& t: registry()) { try { t.fn(); std::cout << "[ OK ] " << t.name << "\n"; } catch (const std::exception& e) { ++failed; std::cout << "[FAIL] " << t.name << ": " << e.what() << "\n"; } catch (...) { ++failed; std::cout << "[FAIL] " << t.name << ": unknown\n"; } } return failed; }
struct RequireFail : std::runtime_error { using std::runtime_error::runtime_error; };
}

#define CATCH_CONFIG_MAIN int main(){ return mini_catch::run(); }
#define TEST_CASE(name) static void UNIQUE_FN(); static mini_catch::Registrar UNIQUE_REG(name, UNIQUE_FN); static void UNIQUE_FN()
#define REQUIRE(x) do{ if(!(x)) throw mini_catch::RequireFail("REQUIRE failed: " #x); }while(0)
#define REQUIRE_FALSE(x) do{ if((x)) throw mini_catch::RequireFail("REQUIRE_FALSE failed: " #x); }while(0)
#define UNIQUE_FN UNIQUE_FN_IMPL(__LINE__)
#define UNIQUE_FN_IMPL(line) UNIQUE_FN2(line)
#define UNIQUE_FN2(line) test_fn_##line

#endif
