// fuzz.h: encuentra un fallo escondido, lo recorta a lo minimo y sale siempre igual
#include "fuzz.h"
#include <algorithm>

TEST(fuzz, recorta_hasta_lo_minimo_que_falla) {
  FuzzRun run = [](const FuzzSteps &s) -> std::string {  // falla si hay un multiplo de 7 y, despues, uno de 5
    auto a = std::find_if(s.begin(), s.end(), [](uint32_t x) { return x % 7 == 0; });
    return a != s.end() && std::any_of(a + 1, s.end(), [](uint32_t x) { return x % 5 == 0; }) ? "mal" : "";
  };
  FuzzSteps s;
  for (uint32_t i = 1; i <= 300; i++) s.push_back(i);
  FuzzSteps t = fuzzShrink(run, s);
  CHECK_EQ(t.size(), (size_t)2);
  CHECK(t[0] % 7 == 0 && t[1] % 5 == 0);
}
