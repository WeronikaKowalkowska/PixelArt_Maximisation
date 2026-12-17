//
// Created by mochi on 8.10.2026.
//

#ifndef MMPX_GLOBAL_H
#define MMPX_GLOBAL_H

#include <iosfwd>

#include "func.h"

// Minimalna długość linii w pikselach, aby odrzucić szum (np. min. 3 piksele)
const int MIN_LINE_LENGTH = 3;

struct color {
    int r, g, b;
    float a;

    bool operator==(const color &other) {
        return r == other.r && g == other.g && b == other.b&&a==other.a;
    }

    bool operator<(const color &other) const {
        if (r != other.r) return r < other.r;
        if (g != other.g) return g < other.g;
        return b < other.b;
    }

    bool operator==(const color & other) const = default;
};

struct Pixel {
    int x;
    int y;
    color c;

    bool operator==(const Pixel &other) {
        return x == other.x && y == other.y&&c==other.c;
    }

    bool operator==(long i) const;
};

struct Image {
    int width;
    int height;
    std::vector<Pixel> pixels;

    bool operator==(const Image &other) {
    return width == other.width&&height == other.height&&pixels.size()==other.pixels.size();
    }
};

struct Line {
    color c;

    //int pixels = 0;
    int stairs;

    std::vector<int>thickness_x ;
    std::vector<Pixel> pixels;

    int startX;
    int startY;

    int endX;
    int endY;
};

struct Image_lines {
    int up;
    int down;
    int intersecting;
};

struct Dot {
    int x;
    int y;
    color c;
    int size_x;
    int size_y;
};

struct Corners {
    std::vector<Pixel>concave;
    std::vector<Pixel>convex;
    int concave_count;
    int convex_count;
};

struct MetricsResult {
    float palette;
    float alpha;
    float diagonals;
    float intersections;
    float thickness;
    float corners;
    float average;
};

struct AlgorithmResult {
    std::string name;
    SDL_Texture *texture = nullptr;
    SDL_Surface *surface = nullptr;
    Image original_image;
    Image scaled_image;
    MetricsResult metrics;

    std::vector<color> original_palette;
    std::vector<color> new_palette;
    float p_rate = 1;
    int p_difference = 0;

    std::vector<float> original_alphas;
    std::vector<float> new_alphas;

    std::vector<Line> original_lines;
    std::vector<Line> scaled_lines;

    std::vector<Dot> original_dots;
    std::vector<Dot> scaled_dots;

    std::vector<Pixel> concave_original;
    std::vector<Pixel> convex_original;
    std::vector<Pixel> concave_scaled;
    std::vector<Pixel> convex_scaled;
    Image_lines original_intersections;
    Image_lines scaled_intersections;
    Corners original_corners;
    std::vector<Pixel> debug_intersections_original;
    std::vector<Pixel> debug_intersections_scaled;

    double execution_time_ms = 0.0;
};

extern std::ofstream logFile;
extern std::ofstream outputFile;


std::ofstream logFile;
std::ofstream outputFile;
SDL_Renderer* renderer = nullptr;
int img_scale = 2;
bool has_results = false;
SDL_Texture* input_img_texture = nullptr;
// SDL_Texture* bilinear_texture = nullptr;
// MetricsResult bilinear_res;
// SDL_Texture* nearest_texture = nullptr;
// MetricsResult nearest_res;
// SDL_Texture* mmpx_texture = nullptr;
// MetricsResult mmpx_res;


// AlgorithmResult bilinear_result;
// AlgorithmResult nearest_result;
// AlgorithmResult mmpx_result;


SDL_Surface* surface_before_scaling = NULL;
// SDL_Surface* surface_resized = NULL;
SDL_Surface* mmpx_surface = NULL;

bool window_done = false;
SDL_Window *window;

Image img_before_scaling;
// Image img_resized;
Image mmpx_img;




//od gornego lewego rogu w dol
static float directions_down[3][2] =
{
    {1, 0},
    {0, 1},
    {1, 1}
};

//od dolnego lewego rogu w gore
static float directions_up[3][2] =
{
    {0, 1},
    {-1, 0},
    {-1, 1}
};

const int convexMasks[4][3][3] =
{
    {
        {-1,-1,1},
        {-1,1,0},
        {1,0,-1}
    },
    {
                {1,-1,-1},
                {0,1,-1},
                {-1,0,1}
    },
    {
                {-1,0,1},
                {0,1,-1},
                {1,-1,-1}
    },
    {
                {1,0,-1},
                {-1,1,0},
                {-1,-1,1}
    }
};

const int concaveMasks[4][3][3] =
{
    {
        {-1,1,0},
        {1,1,0},
        {0,0,-1}
    },
    {
                {0,1,-1},
                {0,1,1},
                {-1,0,0}
    },
    {
                {-1,0,0},
                {0,1,1},
                {0,1,-1}
    },
    {
                {0,0,-1},
                {1,1,0},
                {-1,1,0}
    }
};


const int scaled_convexMasks[4][6][6] = {
    {
        {-1, -1, -1, -1, -1, -1},
        {-1, -1, -1,  1,  0, -1},
        {-1, -1,  1,  1,  0, -1},
        {-1,  1,  1,  1,  0, -1},
        {-1,  0,  0,  0,  0, -1},
        {-1, -1, -1, -1, -1, -1}
    },
    {
            {-1, -1, -1, -1, -1, -1},
            {-1,  0,  1, -1, -1, -1},
            {-1,  0,  1,  1, -1, -1},
            {-1,  0,  1,  1,  1, -1},
            {-1,  0,  0,  0,  0, -1},
            {-1, -1, -1, -1, -1, -1}
    },
    {
            {-1, -1, -1, -1, -1, -1},
            {-1,  0,  0,  0,  0, -1},
            {-1,  0,  1,  1,  1, -1},
            {-1,  0,  1,  1, -1, -1},
            {-1,  0,  1, -1, -1, -1},
            {-1, -1, -1, -1, -1, -1}
    },
    {
            {-1, -1, -1, -1, -1, -1},
            {-1,  0,  0,  0,  0, -1},
            {-1,  1,  1,  1,  0, -1},
            {-1, -1,  1,  1,  0, -1},
            {-1, -1, -1,  1,  0, -1},
            {-1, -1, -1, -1, -1, -1}
    }
};

const int scaled_concaveMasks[4][6][6] = {
    {
        {-1, -1, -1, -1, -1, -1},
        {-1,  -1,  1,  1,  1, -1},
        {-1,  1,  -1,  0,  0, -1},
        {-1,  1,  0,  -1, -1, -1},
        {-1,  1,  0, -1, -1, -1},
        {-1, -1, -1, -1, -1, -1}
    },
    {
            {-1, -1, -1, -1, -1, -1},
            {-1,  1,  1,  1,  -1, -1},
            {-1,  0,  0,  -1,  1, -1},
            {-1, -1,  -1,  0,  1, -1},
            {-1, -1, -1,  0,  1, -1},
            {-1, -1, -1, -1, -1, -1}
    },
    {
            {-1, -1, -1, -1, -1, -1},
            {-1, -1, -1,  0,  1, -1},
            {-1, -1,  -1,  0,  1, -1},
            {-1,  0,  0,  -1,  1, -1},
            {-1,  1,  1,  1,  -1, -1},
            {-1, -1, -1, -1, -1, -1}
    },
    {
            {-1, -1, -1, -1, -1, -1},
            {-1,  1,  0, -1, -1, -1},
            {-1,  1,  0,  -1, -1, -1},
            {-1,  1,  -1,  0,  0, -1},
            {-1,  -1,  1,  1,  1, -1},
            {-1, -1, -1, -1, -1, -1}
    }
};


//MetricsResult res;



#endif //MMPX_GLOBAL_H
