#include <math.h>
#include <numeric>

#include "func.h"
#include <vector>

///WSPÓŁCZYNNIK LINI SKOŚNYCH

float count_diagonals_rate(Image original, Image scaled, int img_scales, AlgorithmResult& result) {
    // float rate =1;
    // int mistakes=0;

    if (result.original_lines.empty() || result.scaled_lines.empty()) {std::cout<<"diagonals lines count 0"<<std::endl;return 0.0f;};

    //sprawdz czy ilosc lini sie zgadza
    //float ratio = (float)result.scaled_lines.size() / (float)(result.original_lines.size());
    float total_orig_pixels = 0, total_scaled_pixels = 0;
    int total_orig_steps = 0, total_scaled_steps = 0;

    //zliczam piksele w liniach
    for (const auto& l : result.original_lines) {
        total_orig_pixels += static_cast<float>(l.pixels.size());
        total_orig_steps  += l.stairs;
    }
    for (const auto& l : result.scaled_lines) {
        total_scaled_pixels += static_cast<float>(l.pixels.size());
        total_scaled_steps  += l.stairs;
    }

    if (total_orig_pixels <= 0.0f) return 0.0f;

    float expected_pixels = total_orig_pixels * static_cast<float>(img_scales); //tyle pikseli w liniach oczekuje od skalowanego
    float pixel_score =  std::abs(expected_pixels - total_scaled_pixels) / expected_pixels; //wylicz stopien bledu na podstawie srednich dlugosci

    const float length_score = std::exp(-pixel_score);

    float stair_score = 1.0f;
    if (total_orig_steps > 0) {
        const float stair_ratio = static_cast<float>(total_scaled_steps) / static_cast<float>(total_orig_steps);
        // Jeśli schodków ubyło (utrata detalu/schodków), kara; jeśli przybyło (wygładzenie), łagodne nasycenie do 1.0
        stair_score = (stair_ratio >= 1.0f)
            ? (1.0f - 0.15f * std::exp(-stair_ratio)) // blisko 1.0 dla MMPX
            : std::clamp(stair_ratio, 0.0f, 1.0f);
    } else if (total_scaled_steps > 0) {
        stair_score = 0.8f;
    }

    // 3. Spójność liczby wykrytych linii (ochrona przed rozbiciem na dziesiątki fragmentów)
    const float count_ratio = static_cast<float>(result.scaled_lines.size()) /
                              static_cast<float>(result.original_lines.size());
    const float count_score = std::exp(-std::abs(1.0f - count_ratio));

    return std::clamp(0.5f * length_score + 0.3f * stair_score + 0.2f * count_score, 0.0f, 1.0f);

}




