#include <format>
#include <vector>
#include "func.h"
#include "global.h"
///WSPÓŁCZYNNIK ZACHOWANIA NAROŻNIKÓW
///





// //wypukłe
// int count_convex(Image img, AlgorithmResult& result) {
//     int count = 0;
//     for (int x = 1; x < img.width-1; x++) {
//         for (int y = 1; y < img.height-1; y++) {
//             Pixel matrix[3][3];
//             get_matrix(matrix, img, x, y);
//             color c = matrix[1][1].c;
//             for (int i =0;i<4;i++) {
//                 if (matchMask(img, matrix[1][1], convexMasks[i], c)==1) {
//                     count++;
//                     ///debug only
//                     if (img == img_before_scaling) result.convex_original.push_back(img.pixels[y*img.width+(x)]);
//                     else result.convex_scaled.push_back(img.pixels[y*img.width+(x)]);
//                 }
//             }
//         }
//     }
//     return count;
// }

// int count_scaled_convex(Image img, AlgorithmResult& result) {
//     int count = 0;
//      for (int y = 0; y < img.height-6; y++){
//         for (int x = 0; x < img.width-6; x++)
//          {
//             Pixel matrix[6][6];
//             get_scaled_matrix(matrix, img, x, y);
//             // color c = img.pixels[(y + 2) * img.width + (x + 2)].c;
//             //color c;
//
//             for (int i =0;i<4;i++) {
//                 if (scaled_matchMask(img, matrix[0][0],x,y, scaled_convexMasks[i])==1) {
//                     count++;
//                     ///debug only
//                     if (img == img_before_scaling) result.convex_original.push_back(img.pixels[y*img.width+(x)]);
//                     else result.convex_scaled.push_back(img.pixels[y*img.width+(x)]);
//                 }
//             }
//         }
//     }
//     return count;
// }

//wklęsłe
// int count_concave(Image img, AlgorithmResult& result) {
//     int count = 0;
//     for (int x = 1; x < img.width-1; x++) {
//         for (int y = 1; y < img.height-1; y++) {
//             Pixel matrix[3][3];
//
//             get_matrix(matrix, img, x, y);
//
//             color c = matrix[1][1].c;
//             for (int i =0;i<4;i++) {
//                 if (matchMask(img, matrix[1][1], concaveMasks[i], c)==1) {
//                     count++;
//                     ///debug only
//                     if (img == img_before_scaling) result.concave_original.push_back(img.pixels[y*img.width+(x)]);
//                     else result.concave_scaled.push_back(img.pixels[y*img.width+(x)]);
//                 }
//             }
//         }
//     }
//     return count;
// }

// int count_scaled_concave(Image img, AlgorithmResult& result) {
//     int count = 0;
//     for (int y = 0; y < img.height-6; y++){
//         for (int x = 0; x < img.width-6; x++)
//         {
//             Pixel matrix[6][6];
//             get_scaled_matrix(matrix, img, x, y);
//             //color c = img.pixels[(y + 2) * img.width + (x + 2)].c;
//             for (int i =0;i<4;i++) {
//                 if (scaled_matchMask(img, matrix[0][0],x,y, scaled_concaveMasks[i])==1) {
//                     count++;
//                     ///debug only
//                     if (img == img_before_scaling) result.concave_original.push_back(img.pixels[y*img.width+(x)]);
//                     else result.concave_scaled.push_back(img.pixels[y*img.width+(x)]);
//                 }
//             }
//         }
//     }
//     return count;
// }

float count_corner_quality_rate(Image original, Image scaled,int scale, AlgorithmResult& result) {
    //Corners original_corners = count_corners(original, result);
    Corners scaled_corners = count_scaled_corners(scaled, result);
    int original_concave = result.original_corners.concave_count;
    int scaled_concave = scaled_corners.concave_count;
    logFile<<"\nCONCAVE original"<<original_concave<<" scaled "<<scaled_concave;
    int original_convex = result.original_corners.convex_count;
    int scaled_convex = scaled_corners.convex_count;
    logFile<<"\nCONVEX original"<<original_convex<<" scaled "<<scaled_convex;

    int all_original = original_concave+original_convex;
    //logFile<<"original corners: "<<original_corners<<std::endl;
    int all_scaled = scaled_concave+scaled_convex;
    //logFile<<"scaled corners: "<<scaled_corners<<std::endl;
    if (all_original == 0) return (all_scaled == 0) ? 1.0f : 0.0f;

    //int expected_corners = original_corners*scale*scale;
    //int expected_corners = all_original;
    //logFile<<"expected corners: "<<expected_corners<<std::endl;
    //blad wzgledny
    float diff = std::abs(all_original - (float)all_scaled) / all_original;
    //logFile<<"diff: "<<diff<<std::endl;
    float rate = std::min((float)all_original, (float)all_scaled) / std::max((float)all_original, (float)all_scaled);
    //float rate = 1.0f - diff ;
    //logFile<<"rate: "<<rate<<std::endl;
    return std::max(0.0f, std::min(1.0f, rate));
}



