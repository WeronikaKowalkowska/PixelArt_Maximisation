#include <math.h>

#include "func.h"
#include "global.h"
#include <vector>

//wyszukaj kropki jako pojedyńcze pixele


void find_dots_original(Image img,std::vector<Dot> &dots) {
    for (int x=1;x<img.width-1;x++) {
        for (int y=1;y<img.height-1;y++) {
            Pixel p = img.pixels[y*img.width+x];
            Pixel matrix[3][3];
            get_matrix(matrix, img, x, y);
            bool is_dot = true;
            for (int i = 0;i<3;i++) {
                for (int j = 0;j<3;j++) {
                    if (i==1&&j==1) continue;
                    else if (matrix[i][j].c==p.c)is_dot = false;
                }

            }
            if (is_dot) {
                Dot dot;
                dot.x = x;
                dot.y = y;
                dot.c = p.c;
                dot.size_x = 1;
                dot.size_y = 1;
                dots.push_back(dot);
            }
        }
    }
}

void find_dots_scaled(Image img,std::vector<Dot> &dots, int scale) {
for (int x=1;x<img.width-1;x++) {
    for (int y=1;y<img.height-1;y++) {
        Pixel p = img.pixels[y*img.width+x];
        bool is_dot = true;
        for (int dy = -1; dy <= scale && is_dot; dy++) {
            for (int dx = -1; dx <= scale; dx++) {
                bool inside = (dx >= 0 && dx < scale && dy >= 0 && dy < scale);
                bool same_color = (img.pixels[(y + dy) * img.width + (x + dx)].c == p.c);

                if (inside && !same_color) {
                    is_dot = false;
                    break;
                }
                if (!inside && same_color) {
                    is_dot = false;
                    break;
                }
            }
        }
        if (is_dot) {
            Dot dot;
            dot.x = x;
            dot.y = y;
            dot.c = p.c;
            dot.size_x = scale;
            dot.size_y = scale;
            dots.push_back(dot);
        }
    }
}
}

void count_line_thickness(Image img,std::vector<Line> &lines) {
    for (auto& l : lines) {
        int i = 0;
        l.thickness_x.clear();
        for ( auto& p : l.pixels ) {
            //l.thickness_x.push_back(1);
            int left =-1;
            int right =1;
            while (p.x + left >= 0&&img.pixels[p.y*img.width + p.x+left].c == p.c) {
                left--;
            }
            while (p.x + right < img.width&&img.pixels[p.y*img.width + p.x+right].c == p.c) {
                right++;
            }
            //l.thickness_x[i] = abs(left)+right;
            l.thickness_x.push_back(abs(left)+right);
            i++;
        }
    }
    }


float count_thickness_rate(Image original, Image scaled, int img_scales, AlgorithmResult& result) {

    count_line_thickness(original, result.original_lines);
    count_line_thickness(scaled, result.scaled_lines);

    //float ratio = (float)scaled_lines.size() / (float)(original_lines.size());
    float total_orig_pixels = 0, total_scaled_pixels = 0;

    //zliczam piksele w liniach
    for(const auto& l : result.original_lines) for (int i =0;i< l.thickness_x.size();i++) total_orig_pixels += l.thickness_x[i];
    for(const auto& l : result.scaled_lines) for (int i =0;i< l.thickness_x.size();i++) total_scaled_pixels += l.thickness_x[i];

    float expected_pixels = total_orig_pixels * img_scales*img_scales; //tyle pikseli w liniach oczekuje od skalowanego
    float pixel_score =  std::abs(expected_pixels - total_scaled_pixels) / expected_pixels; //wylicz stopien bledu na podstawie srednich dlugosci

    std::vector<Dot> original_dots;
    std::vector<Dot> scaled_dots;
    find_dots_original(original, original_dots);
    find_dots_scaled(scaled, scaled_dots,img_scales);
    float dots_score = 0.0f;
    if (!original_dots.empty()) {
        dots_score = std::abs(static_cast<float>(original_dots.size()) - static_cast<float>(scaled_dots.size()))
                     / static_cast<float>(original_dots.size());
    } else if (!scaled_dots.empty()) {
        std::cout<<"dots is zero"<<std::endl;
        dots_score = 1.0f;
    }
    pixel_score += dots_score;
    pixel_score/=2;


    return std::exp(-pixel_score);


 }