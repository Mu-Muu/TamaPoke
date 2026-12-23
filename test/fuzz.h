// Pruebas al azar: cada tanda es una lista de numeros (los pasos) que la prueba traduce a acciones. Si una falla, se
// recorta hasta lo minimo que aun falla y se imprime para repetirla.
// FUZZ_N: cuantas tandas (si no, las que pida la prueba); FUZZ_SEED: por cual se empieza; FUZZ_STEPS=1,2,3: solo esa
#pragma once
#include <stdlib.h>
#include <functional>
#include <random>
#include <sstream>
#include <string>
#include <vector>
#include "framework.h"

typedef std::vector<uint32_t> FuzzSteps;
// corre una tanda desde cero; "" si todo se cumple, o que regla se ha roto
typedef std::function<std::string(const FuzzSteps &)> FuzzRun;

static inline uint32_t fuzzEnv(const char *k, uint32_t def) {
  const char *v = getenv(k);
  return v && *v ? (uint32_t)strtoul(v, nullptr, 10) : def;
}

// quita trozos cada vez mas pequeños mientras siga fallando
static inline FuzzSteps fuzzShrink(const FuzzRun &run, FuzzSteps s) {
  int left = 2000;  // intentos
  for (size_t n = s.size() / 2; n; n /= 2)
    for (size_t i = 0; i + n <= s.size() && left > 0;) {
      FuzzSteps t = s;
      t.erase(t.begin() + i, t.begin() + i + n);
      left--;
      if (run(t).empty()) i += n;
      else s = t;
    }
  return s;
}

static inline void fuzz(const char *name, uint32_t times, size_t steps, const FuzzRun &run) {
  auto fail = [&](const FuzzSteps &s, const std::string &seed) {
    std::ostringstream os;
    os << name << seed << ": " << run(s) << "\n        FUZZ_STEPS=";
    for (size_t i = 0; i < s.size(); i++) os << (i ? "," : "") << s[i];
    testFail(__FILE__, __LINE__, os.str());
  };
  if (const char *v = getenv("FUZZ_STEPS")) {
    FuzzSteps s;
    std::istringstream is(v);
    for (std::string x; std::getline(is, x, ',');) s.push_back((uint32_t)strtoul(x.c_str(), nullptr, 10));
    if (!run(s).empty()) fail(s, "");
    return;
  }
  uint32_t n = fuzzEnv("FUZZ_N", times), seed = fuzzEnv("FUZZ_SEED", 1);
  for (uint32_t k = 0; k < n; k++) {
    std::mt19937 g(seed + k);  // igual en todas las maquinas
    FuzzSteps s(1 + g() % steps);
    for (uint32_t &x : s) x = g();
    gAssertCount++;
    if (!run(s).empty()) return fail(fuzzShrink(run, s), " (FUZZ_SEED=" + std::to_string(seed + k) + ")");
  }
}
