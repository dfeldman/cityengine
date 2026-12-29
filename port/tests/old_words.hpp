// old_words.hpp — the goldens were written when two looks still bore a city's name: their words, as the code says them now.
#pragma once
#include <string>
inline std::string oldWords(std::string text) {
  const std::string words[][2] = {{"\"paris\":", "\"haussmann\":"}, {"taxi-paris", "taxi-dark"}};
  for (const auto& w : words)
    for (size_t i = 0; (i = text.find(w[0], i)) != std::string::npos; i += w[1].size()) text.replace(i, w[0].size(), w[1]);
  return text;
}
