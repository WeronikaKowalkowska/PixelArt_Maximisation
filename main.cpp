#include <iostream>
#include <fstream>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_surface.h>

#include "thirdparty/imgui-1.93.0/imgui.h"
#include "thirdparty/imgui-filedialog/ImGuiFileDialog/ImGuiFileDialog.h"
//#include "thirdparty/imgui-1.93.0/imgui_impl_sdl3.h"

#include <future>

#include "func.h"
#include "palette.h"
#include "alphas.h"
#include "diagonals.h"
#include "intersections.h"
#include "thickness.h"
#include "corners.h"
#include "debug_overlay .h"
#include "global.h"
#include "imgui_impl_sdl3.h"
#include "imgui_impl_sdlrenderer3.h"

#include "mmpx.h"

std::string get_current_timestamp() {
    auto now = std::chrono::system_clock::now();
    std::time_t in_time_t = std::chrono::system_clock::to_time_t(now);

    std::stringstream ss;
    ss << std::put_time(std::localtime(&in_time_t), "%Y-%m-%d %H:%M:%S");
    return ss.str();
}

void write_output(std::string scale_mode, MetricsResult& res, bool first) {
    if (!first) { outputFile << ",\n"; }
    outputFile << "{\n";
    outputFile << "     \"scale_mode\": \"" << scale_mode << "\",\n";
    outputFile << "         \"metrics\": {\n";
    outputFile << "         \"palette\": " << res.palette << ",\n";
    outputFile << "         \"transparency\": " << res.alpha << ",\n";
    outputFile << "         \"diagonals\": " << res.diagonals << ",\n";
    outputFile << "         \"intersections\": " << res.intersections << ",\n";
    outputFile << "         \"thickness\": " << res.thickness << ",\n";
    outputFile << "         \"corners\": " << res.corners << ",\n";
    outputFile << "         \"average\": " << res.average << "\n";
    outputFile << "  }\n";
    outputFile << "}\n";
}

bool init_window() {
    float main_scale = SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay());
    if (main_scale <= 0.0f) main_scale = 1.0f;
    SDL_WindowFlags window_flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIDDEN | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (!SDL_CreateWindowAndRenderer("QualityAssesment", (int)(1280 * main_scale), (int)(800 * main_scale), window_flags, &window, &renderer)) {
        printf("Error: SDL_CreateWindowAndRenderer(): %s\n", SDL_GetError());
        return false;
    }
    SDL_SetRenderVSync(renderer, 1);
    SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
    SDL_ShowWindow(window);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    // Setup Dear ImGui style
    ImGuiStyle& style = ImGui::GetStyle();
    ImGui::StyleColorsDark();
    //ImGui::StyleColorsLight();
    //style.FontSizeBase = 16.0f;           // Default to 13.0f when unspecified, which allows crisp legacy font for non-4K screens.
    style.FrameRounding = 3.0f;
    style.GrabRounding = 3.0f;

    // Setup scaling
    style.ScaleAllSizes(main_scale);        // Bake a fixed style scale. (until we have a solution for dynamic style scaling, changing this requires resetting Style + calling this again)
    style.FontScaleDpi = main_scale;        // Set initial font scale. (in docking branch: using io.ConfigDpiScaleFonts=true automatically overrides this for every window depending on the current monitor)


    ImGui_ImplSDL3_InitForSDLRenderer(window, renderer);
    ImGui_ImplSDLRenderer3_Init(renderer);


    return true;
}

std::string filePath="";
static bool is_processing = false;
static std::vector<AlgorithmResult> completed_results;
static std::vector<std::future<AlgorithmResult>> futures;


MetricsResult calculate_metrics(Image original_img, Image& scaled_img, AlgorithmResult& result) {
    std::cout << "[" << result.name << "] palette: \n";
    result.metrics.palette = check_palette(original_img, scaled_img, img_scale, result);
    std::cout << "[" << result.name << "] alphas: \n";
    result.metrics.alpha = count_alphas(original_img, scaled_img, result);
    std::cout << "[" << result.name << "] diagonals: \n";
    result.metrics.diagonals = count_diagonals_rate(original_img, scaled_img, img_scale, result);
    std::cout << "[" << result.name << "] intersections: \n";
    result.metrics.intersections = count_intersections_rate(original_img, scaled_img, img_scale, result);
    std::cout << "[" << result.name << "] thickness: \n";
    result.metrics.thickness = count_thickness_rate(original_img, scaled_img, img_scale, result);
    std::cout << "[" << result.name << "] corners: \n";
    result.metrics.corners = count_corner_quality_rate(original_img, scaled_img, img_scale, result);
    result.metrics.average = (result.metrics.palette + result.metrics.alpha + result.metrics.diagonals + result.metrics.intersections + result.metrics.thickness + result.metrics.corners) / 6.0f;
    return result.metrics;
}

AlgorithmResult process_algorithm(
    const std::string &algorithm_name,
    SDL_Surface* original_surface,
    const Image &original_img,
    int scale,
    std::vector<color> o_palette,
    std::vector<Line> o_lines,
    std::vector<Pixel> deb_intersections,
    Image_lines o_intersections,
    Corners o_corners
    ) {

    auto start_time = std::chrono::steady_clock::now();

    //std::cout << "[" << algorithm_name << "] Start skalowania..." << std::endl;

    AlgorithmResult out;
    out.name = algorithm_name;

    out.original_palette = o_palette;
    out.original_lines = o_lines;
    out.debug_intersections_original = deb_intersections;
    out.original_intersections = o_intersections;
    out.original_corners = o_corners;
    out.concave_original = o_corners.concave;
    out.convex_original = o_corners.convex;

    if (algorithm_name == "bilinear") {
        SDL_Surface* conv = SDL_ConvertSurface(original_surface, SDL_PIXELFORMAT_RGBA32);
        out.surface = SDL_ScaleSurface(conv, original_surface->w * scale, original_surface->h * scale, SDL_SCALEMODE_LINEAR);
        SDL_DestroySurface(conv);
        out.scaled_image = surface_to_image(out.surface);

    } else if (algorithm_name == "nearest") {
        SDL_Surface* conv = SDL_ConvertSurface(original_surface, SDL_PIXELFORMAT_RGBA32);
        out.surface = SDL_ScaleSurface(conv, original_surface->w * scale, original_surface->h * scale, SDL_SCALEMODE_NEAREST);
        SDL_DestroySurface(conv);
        out.scaled_image = surface_to_image(out.surface);
    } else if (algorithm_name == "mmpx") {

        if (scale==4) {
            SDL_Surface* tmp = scale_mmpx(2, original_img);
            Image tmp_img = surface_to_image(tmp);
            out.surface = scale_mmpx(2, tmp_img);
        }
        else {
            out.surface = scale_mmpx(scale, original_img);
        }
        if (out.surface != nullptr) {
            out.scaled_image = surface_to_image(out.surface);
        }
    }

    //std::cout << "[" << algorithm_name << "] Start setup_palette_and_lines..." << std::endl;
    setup_palette_and_lines(out);
    //std::cout << "[" << algorithm_name << "] Start calculate_metrics (paleta: " << out.new_palette.size() << " kolorow)..." << std::endl;
    out.metrics = calculate_metrics(original_img, out.scaled_image, out);
    //td::cout << "[" << algorithm_name << "] Zakonczono!" << std::endl;
    //write_output("bilinear", out.metrics,true);
    //SDL_SavePNG(out.surface, "bilinear.png");

    auto end_time = std::chrono::steady_clock::now();
    out.execution_time_ms = std::chrono::duration<double, std::milli>(end_time - start_time).count();

    return out;
}

void render() {
    float clear_color[4] = { 0.980f, 0.823f, 0.972f, 1.00f };

    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls

    static double longest_thread_time_ms = 0.0;
    static std::string slowest_algo = "-";

    while (!window_done) {
        SDL_Event event;

        while (SDL_PollEvent(&event)) {
            ImGui_ImplSDL3_ProcessEvent(&event); // Przekazanie zdarzeń myszy/klawiatury do ImGui
            if (event.type == SDL_EVENT_QUIT) {
                window_done = true;
            }
            if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(window)) {
                window_done = true;
            }
        }
        ImGui_ImplSDLRenderer3_NewFrame();
        ImGui_ImplSDL3_NewFrame();
        ImGui::NewFrame();

        static float maxFrameTime = 0.0f;
        if (ImGui::GetFrameCount() > 1) {
            if (io.DeltaTime > maxFrameTime) {
                maxFrameTime = io.DeltaTime;
            }
        }

        ImGui::Begin("Controls");
        if (ImGui::Button("Choose Image")) {
            IGFD::FileDialogConfig config;
            config.path = ".";
            ImGuiFileDialog::Instance()->openDialog(
                "PickImage", "Select Image", ".png,.jpg,.bmp,.tga", config);
        }
        if (ImGuiFileDialog::Instance()->display("PickImage")) {
            if (ImGuiFileDialog::Instance()->isOk()) {
                filePath = ImGuiFileDialog::Instance()->getCurrentPath()+ "/"+ ImGuiFileDialog::Instance()->getCurrentFileName();;
            }
            ImGuiFileDialog::Instance()->close();
        }

        static const char* items[] = {"2", "4"};
        static int current = 0;
        ImGui::Combo("Choose Scale", &current, items, IM_ARRAYSIZE(items));
        switch (current) {
            case 0:
                img_scale = 2;
                break;
                case 1:
                img_scale = 4;
                break;
        }

        if (ImGui::Button("Process image" )&&!is_processing&&!filePath.empty()) {

            longest_thread_time_ms = 0.0;
            slowest_algo = "-";

            for (auto& r : completed_results) if (r.surface) SDL_DestroySurface(r.surface);
                completed_results.clear();
            if (surface_before_scaling) SDL_DestroySurface(surface_before_scaling);
            surface_before_scaling = SDL_LoadPNG(filePath.c_str());

                if( surface_before_scaling == NULL )
                {
                    logFile << "Unable to load image! SDL Error: " << SDL_GetError() << "\n";
                    window_done = false;
                    break;
                }

                if (input_img_texture != nullptr) {
                    SDL_DestroyTexture(input_img_texture);
                    input_img_texture = nullptr;
                }
                if (surface_before_scaling != nullptr) {
                    input_img_texture = SDL_CreateTextureFromSurface(renderer, surface_before_scaling);
                    //if (input_img_texture) SDL_SetTextureScaleMode(input_img_texture, SDL_SCALEMODE_NEAREST);

                    img_before_scaling = surface_to_image(surface_before_scaling);

                    int tmp = img_scale;
                    img_scale = 1;

                    std::vector<color> original_palette = getImagePalette(img_before_scaling);
                    std::vector<Line> original_lines;
                    std::vector<Pixel> debug_intersections;
                    Image_lines original_intersections = count_diagonal_lines(img_before_scaling, original_lines, debug_intersections);
                    Corners o_corners = count_corners(img_before_scaling);

                    //std::cout<<"original setup\n";
                    img_scale = tmp;

                    futures.clear();
                    futures.push_back(std::async(std::launch::async, process_algorithm, "bilinear", surface_before_scaling, img_before_scaling, img_scale, original_palette, original_lines, debug_intersections, original_intersections, o_corners));
                    futures.push_back(std::async(std::launch::async, process_algorithm, "nearest",  surface_before_scaling, img_before_scaling, img_scale, original_palette, original_lines, debug_intersections, original_intersections, o_corners));
                    futures.push_back(std::async(std::launch::async, process_algorithm, "mmpx",     surface_before_scaling, img_before_scaling, img_scale, original_palette, original_lines, debug_intersections, original_intersections, o_corners));
                    is_processing = true;
                    has_results = false;
                }

        }
        if (is_processing||has_results)ImGui::Image((ImTextureID)(intptr_t)input_img_texture, ImVec2(input_img_texture->w, input_img_texture->h));

        if (is_processing) {

            int finished_count = 0;
            for (auto& f : futures) {
                if (f.wait_for(std::chrono::milliseconds(0)) == std::future_status::ready) {
                    finished_count++;
                }
            }

            float progress = static_cast<float>(finished_count) / static_cast<float>(futures.size());
            ImGui::Text("Przetwarzanie obrazów (%d/%zu)...", finished_count, futures.size());

            char overlay[32];
            snprintf(overlay, sizeof(overlay), "%.0f%%", progress * 100.0f);
            ImGui::ProgressBar(progress, ImVec2(-1.0f, 0.0f), overlay);

            const char* spinner_frames[] = { "|", "/", "-", "\\" };
            int frame_idx = static_cast<int>(ImGui::GetTime() * 10.0) % 4;
            ImGui::Text("Obliczanie metryk %s", spinner_frames[frame_idx]);

            if (finished_count == static_cast<int>(futures.size())) {
                for (size_t i = 0; i < futures.size(); ++i) {
                    AlgorithmResult res_item = futures[i].get();

                    if (res_item.execution_time_ms > longest_thread_time_ms) {
                        longest_thread_time_ms = res_item.execution_time_ms;
                        slowest_algo = res_item.name;
                    }

                    write_output(res_item.name, res_item.metrics, i == 0);

                    SDL_Texture* tex = nullptr;
                    if (res_item.surface) {
                        tex = SDL_CreateTextureFromSurface(renderer, res_item.surface);
                        if (tex && res_item.name != "bilinear") {
                            SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
                        }
                    }
                    res_item.texture = tex;
                    completed_results.push_back(std::move(res_item));
                }
                futures.clear();
                is_processing = false;
                has_results = true;
            }

        }
        static bool enabled = false;
        ImGui::Checkbox("Generate debug graphics for MMPX?", &enabled);
        ImGui::Separator();
        if (is_processing) {
            ImGui::Text("Najdluzszy czas watku: obliczanie...");
        } else {
            ImGui::Text("Najdluzszy czas watku: %.2f ms (%s)", longest_thread_time_ms, slowest_algo.c_str());
        }

        ImGui::End();
        if (has_results) {
            ImGui::Begin("Results");
            float child_width = (ImGui::GetContentRegionAvail().x - ImGui::GetStyle().ItemSpacing.x * 2.0f) / completed_results.size();


            for (auto& res_item : completed_results) {
                ImGui::SameLine();
                ImGui::BeginChild(res_item.name.c_str(), ImVec2(child_width, 0), ImGuiChildFlags_Borders);
                if (res_item.texture!=nullptr) {
                    ImGui::Image((ImTextureID)(intptr_t)res_item.texture, ImVec2(res_item.texture->w, res_item.texture->h));
                }
                if (ImGui::TreeNode(res_item.name.c_str())) {
                    ImGui::Text("Palette: %.6f", res_item.metrics.palette);
                    ImGui::Text("Transparency: %.6f", res_item.metrics.alpha);
                    ImGui::Text("Diagonals: %.6f", res_item.metrics.diagonals);
                    ImGui::Text("Intersections: %.6f", res_item.metrics.intersections);
                    ImGui::Text("Thickness: %.6f", res_item.metrics.thickness);
                    ImGui::Text("Corners: %.6f", res_item.metrics.corners);
                    ImGui::Text("Average: %.6f", res_item.metrics.average);
                    ImGui::TreePop();
                }
                ImGui::EndChild();

            }

            if (enabled) {

                for (auto& res_item : completed_results) {
                    if (res_item.name == "mmpx") {
                        debug_lines(img_before_scaling, res_item.original_lines,"lines_original.png");
                        debug_lines(res_item.scaled_image, res_item.scaled_lines,"lines_resized.png");
                        debug_corners(img_before_scaling, res_item.convex_original, res_item.concave_original, "corners_original.png");
                        debug_corners(res_item.scaled_image, res_item.convex_scaled, res_item.concave_scaled, "corners_resized.png");
                        debug_intersections(img_before_scaling, res_item.debug_intersections_original, "intersections_original.png");
                        debug_intersections(res_item.scaled_image, res_item.debug_intersections_scaled, "intersections_scaled.png");
                        break;
                    }
                }
            }

           // ImGui::EndChild();
            ImGui::End();
        }

        // Rendering
        ImGui::Render();
        SDL_SetRenderDrawColorFloat(renderer, clear_color[0], clear_color[1], clear_color[2], clear_color[3]);
        SDL_RenderClear(renderer);
        ImGui_ImplSDLRenderer3_RenderDrawData(ImGui::GetDrawData(), renderer);
        SDL_RenderPresent(renderer);
    }
}

void close_window() {
    // if (mmpx_texture) {
    //     SDL_DestroyTexture(mmpx_texture);
    //     mmpx_texture = nullptr;
    // }
    ImGui_ImplSDLRenderer3_Shutdown();
    ImGui_ImplSDL3_Shutdown();
    ImGui::DestroyContext();
    if (renderer) {
        SDL_DestroyRenderer(renderer);
        renderer = nullptr;
    }
    if (window) {
        SDL_DestroyWindow(window);
        window = nullptr;
    }
}

int main(int argc, char* argv[]) {

    SDL_Init(SDL_INIT_VIDEO);

    logFile.open("../../log.json");
    outputFile.open("../../output.json");

    outputFile << "{\n"; outputFile << " \"timestamp\": \"" << get_current_timestamp() << "\",\n"; outputFile << " \"comparisons\": [\n";


    init_window();
    render();
    close_window();

    logFile.close();
    outputFile.close();

    SDL_DestroyWindow(window);

    window = NULL;

    SDL_Quit();
    return 0;
}