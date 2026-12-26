#include<vector>
#include <cmath>
#include "func.h"
#include "global.h"

///WSPOLCZYNNIK PIKSELI NIEPRZEZROCZYSTYCH

float count_alphas(Image original_image,Image scaled_image, AlgorithmResult& result) {
    if (result.new_palette.empty()) {
        return result.original_palette.empty() ? 1.0f : 0.0f;
    }

    int orig_semi = 0;
    for (const auto& c : result.original_palette) {
        if (c.a > 0.0f && c.a < 255.0f) {
            orig_semi++;
        }
    }

    int new_semi = 0;
    for (const auto& c : result.new_palette) {
        if (c.a > 0.0f && c.a < 255.0f) {
            new_semi++;
        }
    }
    const float orig_size = static_cast<float>(std::max<size_t>(1, result.original_palette.size()));
    const float new_size  = static_cast<float>(result.new_palette.size());

    // Udział półprzezroczystych kolorów w nowej palecie
    const float semi_ratio = static_cast<float>(new_semi) / new_size;

    // Przyrost rozmiaru palety (0 dla identycznej lub mniejszej, >0 gdy przybyło kolorów)
    const float palette_growth = std::max(0.0f, new_size - orig_size) / orig_size;

    if (orig_semi == 0) {
        if (new_semi == 0) {
            return 1.0f; // Nearest / MMPX przy binarnej przezroczystości
        }
        // Łączymy udział półprzezroczystości z wagą zależną od rozrostu palety
        const float weight = 1.0f + std::log1p(palette_growth);
        const float penalty = semi_ratio * weight;
        return std::clamp(std::exp(-penalty), 0.0f, 1.0f);
    }

    // Gdy oryginał też miał półprzezroczystość: porównujemy gęstość alfa względem rozmiaru palety
    const float orig_density = static_cast<float>(orig_semi) / orig_size;
    const float diff = std::abs(semi_ratio - orig_density) + 0.25f * std::min(1.0f, palette_growth);
    return std::clamp(std::exp(-diff), 0.0f, 1.0f);
}