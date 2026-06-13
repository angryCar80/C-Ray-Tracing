#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_keyboard.h>
#include <SDL3/SDL_keycode.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_surface.h>
#include <SDL3/SDL_video.h>
#include <SDL3/SDL_render.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdint.h>
#include <omp.h>

typedef struct {
    float x,y,z;
} Vec3;
// Vector3 Methods
Vec3 add(Vec3 a, Vec3 b) { return (Vec3){a.x+b.x, a.y+b.y, a.z+b.z}; }
Vec3 sub(Vec3 a, Vec3 b) { return (Vec3){a.x-b.x, a.y-b.y, a.z-b.z}; }
Vec3 mul(Vec3 v, float t) { return (Vec3){v.x*t, v.y*t, v.z*t}; }
float dot(Vec3 a, Vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
Vec3 norm(Vec3 v) { float s = 1.0f / sqrtf(dot(v,v)); return mul(v, s); }
Vec3 cross(Vec3 a, Vec3 b) { return (Vec3){a.y*b.z - a.z*b.y, a.z*b.x - a.x*b.z, a.x*b.y - a.y*b.x}; }

typedef struct {
    Vec3 origin, dir;
} Ray ;

typedef struct {
    Vec3 center;
    float radius;
} Sphere;

typedef struct {
    Vec3 position;
    Vec3 color;
    float intensity;
} Light;


float hit_plane(Ray r, float y){
    if (r.dir.y == 0){
        return -1;
    }
    return (y - r.origin.y) / r.dir.y;
}

float hit_sphere(Sphere s, Ray r) {
    Vec3 oc = sub(r.origin, s.center);
    float a = dot(r.dir, r.dir);
    float b = 2.0f * dot(oc, r.dir);
    float c = dot(oc, oc) - s.radius * s.radius;
    float d = b*b - 4*a*c;
    if (d < 0) return -1.0f;
    return (-b - sqrtf(d)) / (2.0f * a);
}

Vec3 ray_color(Ray r, Sphere s, Light l){
    float t_s = hit_sphere(s, r);
    float t_p = hit_plane(r, -0.5f);

    int is_plane = 0;
    float t = -1;
    if (t_p > 0 && (t_s < 0 || t_p < t_s)) { t = t_p; is_plane = 1; }
    else if (t_s > 0) { t = t_s; }
    if (t < 0) {
        return (Vec3){0.1, 0.2, 0.3};
    }

    Vec3 hit = add(r.origin, mul(r.dir, t));
    Vec3 n, albedo;

    if (is_plane){
        n = (Vec3){0, 1, 0};
        float c = ((int)floor(hit.x) + (int)floorf(hit.z)) & 1;
        float v = c ? 0.9f : 0.1f;
        albedo = (Vec3){v, v, v};
    } else {
        n = norm(sub(hit, s.center));
        albedo = (Vec3){0.9f, 0.2f, 0.2f};
    }
    Vec3 ld = norm(sub(l.position, hit));
    Vec3 vd = norm(sub(r.origin, hit));
    Vec3 h = norm(add(ld, vd));

    float  ambient = 0.05f;
    float diff = fmaxf(dot(n, ld), 0.0f);
    float spec = powf(fmaxf(dot(n, h), 0.0f ), 64.0f);

    // Shadow: check if sphere block light on ground
    float shadow = 1.0f;
    if (is_plane){
        Vec3 eps = add(hit, mul(ld, 0.001f));
        float st = hit_sphere(s, (Ray){ eps, ld });
        float ld2 = dot(sub(l.position, hit), sub(l.position, hit));
        if(st > 0 && st*st < ld2){ shadow = 0.0f; }
    }

    return add(mul(albedo, ambient + diff * l.intensity * shadow), mul((Vec3){1,1,1}, spec * 0.8f));
}

void move_sphere(Sphere* sphere, SDL_Event event){
    if (event.type == SDL_EVENT_KEY_DOWN){
        if (event.key.key == SDLK_LEFT){
            sphere->center.x -= 0.1;
        }
        if (event.key.key == SDLK_RIGHT){
            sphere->center.x += 0.1;
        }
        if (event.key.key == SDLK_UP){
            sphere->center.y += 0.1;
        }
        if (event.key.key == SDLK_DOWN){
            sphere->center.y -= 0.1;
        }
        if (event.key.key == SDLK_SPACE){
            sphere->center.z += 0.1;
        }
        if (event.key.key == SDLK_LSHIFT){
            sphere->center.z -= 0.1;
        }
    }
}


int main(){
    Sphere sphere = {{0, 0.5f, -5}, 1.0f};
    Light light = {{2, 5, -3}, {1, 1, 1}, 1.0f};
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        printf("SDL_Init failed: %s\n", SDL_GetError());
        return 1;
    }

    int w = 900, h = 900;
    SDL_Window* window = SDL_CreateWindow("Hello World", w, h, 0);
    if (!window) {
        printf("SDL_CreateWindow failed: %s\n", SDL_GetError());
        SDL_Quit();
        return 1;
    }

    printf("Window created successfully!\n");

    SDL_Renderer* renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) {
        printf("SDL_CreateRenderer failed: %s\n", SDL_GetError());
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    printf("Renderer created successfully!\n");

    SDL_Texture *tex = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA8888, SDL_TEXTUREACCESS_STREAMING, w, h);
    if (!tex) {
        printf("SDL_CreateTexture failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    if (!TTF_Init()) {
        printf("TTF_Init failed: %s\n", SDL_GetError());
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }
    TTF_Font *font = TTF_OpenFont("/usr/share/fonts/Adwaita/AdwaitaMono-Bold.ttf", 24);
    if (!font) {
        printf("TTF_OpenFont failed: %s\n", SDL_GetError());
        TTF_Quit();
        SDL_DestroyRenderer(renderer);
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_Event event;
    bool running = true;
    int fps = 0, frame_count = 0;
    Uint64 fps_timer = SDL_GetTicks(), last_frame = SDL_GetTicks();
    float orbit_angle = 0.0f;
    bool dirty = true;
    int last_fps = -1;
    SDL_Texture *fps_tex = NULL;
    SDL_FRect fps_dst = {10, 10, 0, 0};
    uint8_t gamma_lut[256];
    for (int i = 0; i < 256; i++)
        gamma_lut[i] = (uint8_t)(powf(i / 255.0f, 1.0f / 2.2f) * 255.0f);

    while(running){
        while(SDL_PollEvent(&event)){
            if (event.type == SDL_EVENT_QUIT){
                running = false;
            }
            if (event.type == SDL_EVENT_KEY_DOWN ) {
                move_sphere(&sphere, event);
                dirty = true;
                // Rotating
                if (event.key.key == SDLK_A) orbit_angle -= 0.05f;
                if (event.key.key == SDLK_D) orbit_angle += 0.05f;
                // For Exit
                if ( event.key.key == SDLK_ESCAPE ) { 
                    running = false;
                }
            }
        }

        if (dirty)
        { 
            void *pixels;
            int pitch;
            SDL_LockTexture(tex, NULL, &pixels, &pitch);
            Vec3 eye = {sphere.center.x + 6*cosf(orbit_angle), sphere.center.y + 2, sphere.center.z + 6*sinf(orbit_angle)};
            Vec3 fwd = norm(sub(sphere.center, eye));
            Vec3 right = norm(cross(fwd, (Vec3){0,1,0}));
            Vec3 up = cross(right, fwd);
            float us[w];
            for (int x = 0; x < w; x++)
                us[x] = (2.0f * (x + 0.5f) / w - 1.0f) * (float)w / h;

            #pragma omp parallel for
            for (int y = 0; y < h; y++){
                Uint32 *row = (Uint32 *)((Uint8 *)pixels + y * pitch);
                float v = -(2.0f * (y + 0.5f) / h - 1.0f);
                #pragma omp simd
                for (int x = 0; x < w; x++){
                    Vec3 dir = add(add(fwd, mul(right, us[x])), mul(up, v));
                    Ray r = {eye, dir};
                    Vec3 col = ray_color(r, sphere, light);
                    row[x] = (gamma_lut[(int)(fminf(col.x, 1.0f) * 255)] << 24) |
                            (gamma_lut[(int)(fminf(col.y, 1.0f) * 255)] << 16) |
                            (gamma_lut[(int)(fminf(col.z, 1.0f) * 255)] << 8) |
                            0xFF;
                }
            }
            SDL_UnlockTexture(tex);
            dirty = false;
        }
        SDL_RenderTexture(renderer, tex, NULL, NULL);

        frame_count++;
        if (SDL_GetTicks() - fps_timer >= 1000) {
            fps = frame_count;
            frame_count = 0;
            fps_timer = SDL_GetTicks();
        }

        if (fps != last_fps) {
            if (fps_tex) SDL_DestroyTexture(fps_tex);
            char buf[32];
            snprintf(buf, sizeof(buf), "FPS: %d", fps);
            SDL_Surface *surf = TTF_RenderText_Blended(font, buf, strlen(buf), (SDL_Color){255, 255, 255, 255});
            fps_tex = SDL_CreateTextureFromSurface(renderer, surf);
            fps_dst.w = (float)surf->w;
            fps_dst.h = (float)surf->h;
            SDL_DestroySurface(surf);
            last_fps = fps;
        }
        SDL_RenderTexture(renderer, fps_tex, NULL, &fps_dst);

        SDL_RenderPresent(renderer);

        Uint64 elapsed = SDL_GetTicks() - last_frame;
        if (elapsed < 16) SDL_Delay(16 - elapsed);
        last_frame = SDL_GetTicks();
    }
    if (fps_tex) SDL_DestroyTexture(fps_tex);
    SDL_DestroyTexture(tex);
    TTF_CloseFont(font);
    TTF_Quit();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
}
