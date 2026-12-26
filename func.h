#ifndef FUNC_H
#define FUNC_H

#include <numeric>
#include <vector>
#include <cmath>

#include "global.h"

//min-max
static float normalize(float n, float n_min, float n_max) {
    return (n - n_min) / (n_max - n_min);
}

inline void get_matrix(Pixel matrix[3][3], Image& img, int x, int y) {
    matrix[1][1] = img.pixels[y * img.width + x];
    matrix[0][0] = img.pixels[(y - 1) * img.width + x - 1];
    matrix[0][1] = img.pixels[(y) * img.width + x - 1];
    matrix[0][2] = img.pixels[(y + 1) * img.width + x - 1];
    matrix[1][0] = img.pixels[(y - 1) * img.width + x];
    matrix[1][2] = img.pixels[(y + 1) * img.width + x];
    matrix[2][0] = img.pixels[(y - 1) * img.width + x + 1];
    matrix[2][1] = img.pixels[(y) * img.width + x + 1];
    matrix[2][2] = img.pixels[(y + 1) * img.width + x + 1];
}

inline void get_scaled_matrix(Pixel matrix[6][6], Image& img, int x, int y) {
    for (int dx = 0; dx < 4; dx++) {
        for (int dy = 0; dy < 4; dy++)
        {
            if (y + dy >= img.height || x + dx >= img.width) continue;
            matrix[dy][dx] = img.pixels[(y + dy) * img.width + (x + dx)];
        }
    }
}

bool check_same_color(color c1, color c2) {
    if (c1.r == c2.r &&
    c1.g == c2.g &&
    c1.b == c2.b) {
        return true;
    }
    return false;
}

std::vector<color> getImagePalette(Image &img) {
    std::set<color> palette;
    for (const auto& p : img.pixels) {
        palette.insert(p.c);
    }
    return std::vector<color>(palette.begin(), palette.end());
}

static bool is_start(Image img, Pixel p, float dir_x, float dir_y) {
    if (p.x + dir_x < 0 || p.x + dir_x >= img.width || p.y + dir_y < 0 || p.y + dir_y >= img.height) return false;
    return p.c == img.pixels[(int(p.y + dir_y)) * img.width + int(p.x + dir_x)].c;
}

SDL_Color getPixelColor(SDL_Surface* surface, int x, int y) {
    Uint8 r, g, b,a;
    bool success = SDL_ReadSurfacePixel(surface, x, y, &r, &g, &b, &a);
    if (success) {
        SDL_Color c;
        c.r = r;
        c.g = g;
        c.b = b;
        c.a = a;

        return c;
    }
    else {
        //logFile<< "Could not get pixel color"<<std::endl;
        return SDL_Color();
    }
}

bool validate_color (SDL_Color c) {
    if (c.r < 0 || c.r > 255 || c.g < 0 || c.g > 255 ||c.b < 0 || c.b > 255) {
        return true;
    }
    return false;
}

//zapobieganie zbieraniu pixeli z tla
inline bool is_edge_pixel(const Image &img, int x, int y) {
    color c = img.pixels[y * img.width + x].c;
    int neighbors[4][2] = { {1,0}, {-1,0}, {0,1}, {0,-1} };

    for (int i = 0; i < 4; i++) {
        int nx = x + neighbors[i][0];
        int ny = y + neighbors[i][1];
        if (nx >= 0 && nx < img.width && ny >= 0 && ny < img.height) {
            if (!(img.pixels[ny * img.width + nx].c == c)) {
                return true;
            }
        }
    }
    return false;
}

bool is_too_close(const std::vector<Pixel>& list, int x, int y, int min_dist) {
    for (const auto& p : list) {
        if (std::abs(p.x - x) < min_dist && std::abs(p.y - y) < min_dist) {
            return true;
        }
    }
    return false;
}


//all calls are unreachable
static Line count_line(Image &img, Pixel p1, int dir_x, int dir_y, std::vector<std::vector<bool> > &visited) {
    //int len = 2;
    Line l;
    l.startX = p1.x;
    l.startY = p1.y;
    l.c = p1.c;


    Pixel curr = p1;
    while (true) {
        l.pixels.push_back(curr);
        visited[curr.x][curr.y] = true;

        int next_x = curr.x + dir_x;
        int next_y = curr.y + dir_y;

        if (next_x >= 0 && next_x < img.width && next_y >= 0 && next_y < img.height) {
            Pixel next_p = img.pixels[next_y * img.width + next_x];
            next_p.x = next_x;
            next_p.y = next_y;

            if (!visited[next_x][next_y] && (next_p.c == curr.c) && is_edge_pixel(img, next_x, next_y)) {
                curr = next_p;
                continue;
            }
        }

        l.endX = curr.x;
        l.endY = curr.y;
        break;
    }
    int steps = 0;
    int prev_dx = 0, prev_dy = 0;
    bool has_prev = false;

    for (size_t i = 1; i < l.pixels.size(); ++i) {
        int step_x = l.pixels[i].x - l.pixels[i - 1].x;
        int step_y = l.pixels[i].y - l.pixels[i - 1].y;
        if (has_prev && (step_x != prev_dx || step_y != prev_dy)) {
            steps++;
        }
        prev_dx = step_x;
        prev_dy = step_y;
        has_prev = true;
    }
    l.stairs = steps;
                return l;
            }

//oblicz ilosc schodkow w zaleznosci od pozycji poczatkowej i koncowej
Image_lines count_diagonal_lines(Image img, std::vector<Line> &lines, std::vector<Pixel>&debug_intersections)
{

    lines.clear();

    std::vector<std::vector<bool>> visitedDownRight(img.width, std::vector<bool>(img.height, false));
    std::vector<std::vector<bool>> visitedDownLeft(img.width, std::vector<bool>(img.height, false));
    std::vector<std::vector<bool>> visitedHorizontal(img.width, std::vector<bool>(img.height, false));
    std::vector<std::vector<bool>> visitedVertical(img.width, std::vector<bool>(img.height, false));

    //std::vector<Line> all_lines;
    Image_lines img_lines;
    std::vector<Line> linesDown;
    std::vector<Line> linesUp;
    //int intersections_count =0;
    std::vector<Pixel> unique_intersections;


    for (int y = 0; y < img.height; y++) {
        for (int x = 0; x < img.width; x++) {

            // ignorowanie tla
            if (!is_edge_pixel(img, x, y)) continue;

            Pixel p = img.pixels[y * img.width + x];

            p.x = x;
            p.y = y;

            //dol prawo 1,1
            if (!visitedDownRight[x][y]) {
                Line l = count_line(img, p, 1, 1, visitedDownRight);
                if (l.pixels.size() >= MIN_LINE_LENGTH) {
                    lines.push_back(l);
                    linesDown.push_back(l);
                }
            }

            // dol lewo -1,1
            if (!visitedDownLeft[x][y]) {
                Line l = count_line(img, p, -1, 1, visitedDownLeft);
                if (l.pixels.size() >= MIN_LINE_LENGTH) {
                    lines.push_back(l);
                    linesUp.push_back(l);
                }
            }

            // prawo 1,0
            if (!visitedHorizontal[x][y]) {
                Line l = count_line(img, p, 1, 0, visitedHorizontal);
                if (l.pixels.size() >= MIN_LINE_LENGTH) {
                    lines.push_back(l);
                }
            }

            // dol, 0,1
            if (!visitedVertical[x][y]) {
                Line l = count_line(img, p, 0, 1, visitedVertical);
                if (l.pixels.size() >= MIN_LINE_LENGTH) {
                    lines.push_back(l);
                }
            }

            if (x!=0&&y!=0) {
                if (visitedDownRight[x][y]&&visitedDownLeft[x][y]) {
                   // if (!is_too_close(unique_intersections, x, y, img_scale)) {
                        Pixel p = img.pixels[y * img.width + x];
                        p.x = x;
                        p.y = y;
                        unique_intersections.push_back(p);
                        debug_intersections.push_back(p);
                        //intersections_count++;
                   // }
                }
            }
        }
    }

    //mamy liczbe lini w dol i w gore i ich czesc wspolna. jak policzyc ile jesli lini w dol i w gore bez czesci wspolnej
    int down_count = linesDown.size();
    int up_count = linesUp.size();
    //logFile<<"down: "<<down_count<<" up: "<<up_count<<" intersections: "<<intersections_count<<std::endl;
    return Image_lines(up_count,down_count, unique_intersections.size());

}

int matchMask(Image& img, Pixel p, const int mask[3][3], color c)
{
    bool match = true;
    for(int dy=-1; dy<=1; dy++)
    {
        for(int dx=-1; dx<=1; dx++)
        {
            // +1 -> przesuniecie na indeksy tablicy [0,2]
            //if (mask[dx+1][dy+1]==-1) continue;

            //if (p.x+dx<0||p.x+dx>=img.width||p.y+dy<0||p.y+dy>=img.height) return 0;

            //if (img.pixels[(p.y+dy)*img.width + (p.x+dx)].c==c &&mask[dx+1][dy+1]==0) match=false;
            //if (img.pixels[(p.y+dy)*img.width + (p.x+dx)].c==c &&mask[dx+1][dy+1]!=1) continue;
            bool is_same_color = (img.pixels[(p.y + dy) * img.width + (p.x + dx)].c == c);
            int m_val = mask[dy + 1][dx + 1]; // [y][x]
            if (m_val == -1) continue;

            int nx = p.x + dx;
            int ny = p.y + dy;
            if (nx < 0 || nx >= img.width || ny < 0 || ny >= img.height) return 0;

            bool same = (img.pixels[ny * img.width + nx].c == c);
            if (m_val == 1 && !same) return 0; // musi być ten sam kolor
            if (m_val == 0 && same)  return 0;}
    }
    if (match) return 1;
    else{ return 0;}
}

int scaled_matchMask(Image& img, Pixel p, int startX, int startY, const int mask[6][6]) {
    bool match = true;
    color c;
    bool has_color = false;
    for(int dy=-0; dy<6; dy++)
    {
        for(int dx=0; dx<6; dx++)
        {


            // +1 -> przesuniecie na indeksy tablicy [0,2]
            //if (mask[dx][dy]==-1) continue;

            //if (p.x+dx<0||p.x+dx>=img.width||p.y+dy<0||p.y+dy>=img.height) return 0;

            //if (img.pixels[(p.y+dy)*img.width + (p.x+dx)].c==c &&mask[dx+1][dy+1]==0) match=false;
            //if (img.pixels[(p.y+dy)*img.width + (p.x+dx)].c==c &&mask[dx+1][dy+1]!=1) continue;
            int m_val = mask[dy][dx]; // [y][x], bez +1!
            if (m_val == -1) continue;

            // if (match && m_val ==1) c = img.pixels[(startY+dy) * img.width + startX+dx].c;

            int nx = startX + dx;
            int ny = startY + dy;
            if (nx < 0 || nx >= img.width || ny < 0 || ny >= img.height) return 0;

            color px_c = img.pixels[ny * img.width + nx].c;
            if (!has_color && m_val == 1) {
                c = px_c;
                has_color = true;
            }
            if (has_color) {
                bool same = (px_c == c);
                if (m_val == 1 && !same) return 0; // musi być ten sam kolor
                if (m_val == 0 && same)  return 0; // musi być inny kolor
            }


        }
    }
    if (match) return 1;
    else{ return 0;}
}

Corners count_corners(Image img) {
    // int concave = 0;
    // int convex = 0;
    std::vector<Pixel>concave;
    std::vector<Pixel>convex;
    for (int x = 1; x < img.width-1; x++) {
        for (int y = 1; y < img.height-1; y++) {
            Pixel matrix[3][3];
            get_matrix(matrix, img, x, y);
            color c = matrix[1][1].c;
            for (int i =0;i<4;i++) {
                if (matchMask(img, matrix[1][1], convexMasks[i], c)==1) {
                    convex.push_back(img.pixels[y*img.width+(x)]);
                    ///debug only
                    //if (img == img_before_scaling) result.convex_original.push_back(img.pixels[y*img.width+(x)]);
                    //else result.convex_scaled.push_back(img.pixels[y*img.width+(x)]);

                }
                if (matchMask(img, matrix[1][1], concaveMasks[i], c)==1) {
                    concave.push_back(img.pixels[y*img.width+(x)]);
                    ///debug only
                    //if (img == img_before_scaling) result.concave_original.push_back(img.pixels[y*img.width+(x)]);
                    //else result.concave_scaled.push_back(img.pixels[y*img.width+(x)]);
                }
            }
        }
    }
    return Corners(concave,convex, concave.size(), convex.size());
}

Corners count_scaled_corners(Image img, AlgorithmResult& result) {
    std::vector<Pixel>concave;
    std::vector<Pixel>convex;
    int min_dist = img_scale;
    for (int x = 0; x < img.width-6; x++) {
        for (int y = 0; y < img.height-6; y++) {
            Pixel matrix[6][6];
            get_scaled_matrix(matrix, img, x, y);
            color c = matrix[1][1].c;
            for (int i =0;i<4;i++) {
                if (scaled_matchMask(img, matrix[0][0],x,y, scaled_convexMasks[i])==1) {
                    if (!is_too_close(convex, x, y, min_dist)) {
                        convex.push_back(img.pixels[y * img.width + x]);
                        result.convex_scaled.push_back(img.pixels[y * img.width + x]);
                    }
                }
                if (scaled_matchMask(img, matrix[0][0],x,y, scaled_concaveMasks[i])==1) {
                    if (!is_too_close(concave, x, y, min_dist)) {
                        concave.push_back(img.pixels[y * img.width + x]);
                        result.concave_scaled.push_back(img.pixels[y * img.width + x]);
                    }
                }
            }
        }
    }
    return Corners(concave,convex, concave.size(), convex.size());
}

SDL_Surface* image_to_surface(Image &img) {
    SDL_Surface* surface = SDL_CreateSurface(img.width, img.height, SDL_PIXELFORMAT_ABGR8888);
    if (!surface) {
        SDL_Log("Błąd tworzenia powierzchni SDL: %s", SDL_GetError());
        return nullptr;
    }

    Uint32* dst_pixels = (Uint32*)surface->pixels; //wskaznik do bufora pixeli sdl_surface, uint32 bo pixel w strukturze sdl jest tego typu
    int pitch_pixels = surface->pitch / 4; // szerokosc wiersza w bajtach - dzielimy przez 4, bo Uint32 ma 4 bajty

    for (int y = 0; y < img.height; ++y) {
        for (int x = 0; x < img.width; ++x) {
            int idx = y * img.width + x;
            if (idx >= img.pixels.size()) continue;
            const Pixel& p = img.pixels[idx];
            Uint8 alpha = (p.c.a <= 1.0f && p.c.a > 0.0f) ? (Uint8)(p.c.a * 255.0f) : (Uint8)p.c.a;
            if (p.c.a == 0.0f) alpha = 0;

            dst_pixels[y * pitch_pixels + x] = SDL_MapSurfaceRGBA(
                surface,
                (Uint8)p.c.r,
                (Uint8)p.c.g,
                (Uint8)p.c.b,
                alpha
            );
        }
    }

    return surface;
}


Image surface_to_image(SDL_Surface *surf) {
    Image img;
    img.width = surf->w;
    img.height = surf->h;

    img.pixels.resize(img.width * img.height); //zapewnienie rozmiaru na korzystanie z mmpx

    SDL_LockSurface(surf);

    for(int y = 0; y < img.height; y++) {
        for(int x = 0; x < img.width; x++) {
            const SDL_Color c = getPixelColor(surf, x, y);
            const color p_color = {+c.r, +c.g, +c.b, (float)c.a};
            Pixel p = {x, y, p_color};
            img.pixels[y * img.width + x] = p;
        }
    }

    SDL_UnlockSurface(surf);

    return img;
}

// void setup_surface(SDL_ScaleMode scale_mode, AlgorithmResult result) {
//     logFile<<scale_mode<<"\n";
//     // if (surface_resized != NULL) {
//     //     SDL_DestroySurface(surface_resized);
//     // }
//
//     SDL_Surface *surface_resized = SDL_ScaleSurface(
//         SDL_ConvertSurface(surface_before_scaling, SDL_PIXELFORMAT_RGBA32), //zapewnia zeby nie ignorowac flagi linear
//         surface_before_scaling->w * img_scale,
//         surface_before_scaling->h * img_scale,
//         scale_mode
//     );
//
//     //Image img_bilinear = surface_to_image(surface_resized);
// }

void setup_palette_and_lines(AlgorithmResult &result) {
    // original_lines.clear();
    // scaled_lines.clear();
    // original_palette.clear();
    // new_palette.clear();
    // concave_original.clear();
    // convex_original.clear();
    // concave_scaled.clear();
    // convex_scaled.clear();
    // p_rate = 1;
    // p_difference = 0;

    //result.original_palette = getImagePalette(img_before_scaling);
    result.new_palette = getImagePalette(result.scaled_image);

    //count_diagonal_lines(img_before_scaling, result.original_lines);
    result.scaled_intersections = count_diagonal_lines(result.scaled_image, result.scaled_lines, result.debug_intersections_scaled);
}



#endif
