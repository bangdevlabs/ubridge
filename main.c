// ============================================================
// ubridge — SDL3 + Clay unit converter
// BangDev Edition
// ------------------------------------------------------------
// Responsibilities:
//  - Initialize SDL3 window + renderer + TTF
//  - Wire Clay UI to SDL3 backend
//  - Handle text input (digits, dot, minus, backspace)
//  - Render ConverterUI each frame
// ============================================================

#define SDL_MAIN_USE_CALLBACKS

#include <SDL3/SDL_main.h>
#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#define CLAY_IMPLEMENTATION
#include "clay.h"

#include <stdio.h>
#include <string.h>
#include <stdbool.h>

#include "renderers/SDL3/clay_renderer_SDL3.c"

// Conversion logic — compiled as part of this TU
#include "src/conv.c"
#include "src/temp.c"
#include "src/distance.c"

#include "examples/shared-layouts/carbonite_template.c"

// ── Constants ─────────────────────────────────────────────────

static const Uint32 FONT_ID         = 0;
static const Uint32 CLAY_FONT_COUNT = 1;

static const int   INITIAL_WINDOW_WIDTH  = 720;
static const int   INITIAL_WINDOW_HEIGHT = 480;
static const char *WINDOW_TITLE          = "ubridge — Unit Converter";

// ── Application state ─────────────────────────────────────────

typedef struct app_state {
    SDL_Window            *window;
    Clay_SDL3RendererData  rendererData;
    ConverterUI_Data       converter;
} AppState;

// ── Clay text measurement ──────────────────────────────────────

static inline Clay_Dimensions SDL_MeasureText(Clay_StringSlice text,
                                              Clay_TextElementConfig *config,
                                              void *userData)
{
    TTF_Font **fonts = (TTF_Font **)userData;
    TTF_Font  *font  = fonts[config->fontId];
    int width = 0, height = 0;

    TTF_SetFontSize(font, config->fontSize);
    if (!TTF_GetStringSize(font, text.chars, text.length, &width, &height))
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "MeasureText: %s", SDL_GetError());

    return (Clay_Dimensions){ (float)width, (float)height };
}

// ── Clay error handler ────────────────────────────────────────

static void HandleClayErrors(Clay_ErrorData errorData) {
    printf("%s", errorData.errorText.chars);
}

// ── SDL_AppInit ───────────────────────────────────────────────

SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    (void)argc; (void)argv;

    if (!TTF_Init()) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "TTF_Init: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    AppState *state = SDL_calloc(1, sizeof(AppState));
    if (!state) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Failed to alloc AppState");
        return SDL_APP_FAILURE;
    }
    *appstate = state;

    if (!SDL_CreateWindowAndRenderer(
            WINDOW_TITLE,
            INITIAL_WINDOW_WIDTH, INITIAL_WINDOW_HEIGHT,
            0,
            &state->window,
            &state->rendererData.renderer))
    {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_SetWindowResizable(state->window, true);

    state->rendererData.textEngine =
        TTF_CreateRendererTextEngine(state->rendererData.renderer);
    if (!state->rendererData.textEngine) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "TextEngine: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    state->rendererData.fonts = SDL_calloc(CLAY_FONT_COUNT, sizeof(TTF_Font *));
    if (!state->rendererData.fonts) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Font array alloc failed");
        return SDL_APP_FAILURE;
    }

    TTF_Font *font = TTF_OpenFont("resources/Roboto-Regular.ttf", 24);
    if (!font) {
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Font load: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    state->rendererData.fonts[FONT_ID] = font;

    // Initialize Clay
    uint64_t   totalMem  = Clay_MinMemorySize();
    Clay_Arena clayMem   = { .memory = SDL_malloc(totalMem), .capacity = totalMem };
    int w = 0, h = 0;
    SDL_GetWindowSize(state->window, &w, &h);
    Clay_Initialize(clayMem,
                    (Clay_Dimensions){ (float)w, (float)h },
                    (Clay_ErrorHandler){ HandleClayErrors });
    Clay_SetMeasureTextFunction(SDL_MeasureText, state->rendererData.fonts);

    state->converter = ConverterUI_Initialize();
    state->converter.window = state->window;

    return SDL_APP_CONTINUE;
}

// ── SDL_AppEvent ──────────────────────────────────────────────

SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    AppState        *state = (AppState *)appstate;
    ConverterUI_Data *conv  = &state->converter;

    switch (event->type) {
    case SDL_EVENT_QUIT:
        return SDL_APP_SUCCESS;

    case SDL_EVENT_KEY_DOWN: {
        SDL_Keycode key = event->key.key;

        if (key == SDLK_RETURN || key == SDLK_KP_ENTER) {
            ConverterUI_AddToHistory(conv);
            break;
        }
        if (key == SDLK_P) {
            ConverterUI_ExportPDF(conv);
            break;
        }
        if (key == SDLK_SPACE) {
            conv->inputLen    = 0;
            conv->inputBuf[0] = '\0';
            conv->hasResult   = false;
            break;
        }
        if (key == SDLK_TAB) {
            int tmp = conv->fromUnit;
            conv->fromUnit = conv->toUnit;
            conv->toUnit   = tmp;
            break;
        }
        if (key == SDLK_UP) {
            conv->category = (conv->category - 1 + CATEGORY_COUNT) % CATEGORY_COUNT;
            conv->fromUnit = 1;
            conv->toUnit   = 0;
            conv->hasResult = false;
            break;
        }
        if (key == SDLK_DOWN) {
            conv->category = (conv->category + 1) % CATEGORY_COUNT;
            conv->fromUnit = 1;
            conv->toUnit   = 0;
            conv->hasResult = false;
            break;
        }
        if (key == SDLK_LEFT) {
            int count = categories[conv->category].unitCount;
            conv->fromUnit = (conv->fromUnit - 1 + count) % count;
            if (conv->fromUnit == conv->toUnit)
                conv->fromUnit = (conv->fromUnit - 1 + count) % count;
            conv->hasResult = false;
            break;
        }
        if (key == SDLK_RIGHT) {
            int count = categories[conv->category].unitCount;
            conv->toUnit = (conv->toUnit + 1) % count;
            if (conv->toUnit == conv->fromUnit)
                conv->toUnit = (conv->toUnit + 1) % count;
            conv->hasResult = false;
            break;
        }
        SDL_Scancode sc = event->key.scancode;
        char digit = 0;

        if (key >= SDLK_0 && key <= SDLK_9)
            digit = '0' + (char)(key - SDLK_0);
        else if (sc >= SDL_SCANCODE_KP_1 && sc <= SDL_SCANCODE_KP_9)
            digit = '1' + (char)(sc - SDL_SCANCODE_KP_1);
        else if (sc == SDL_SCANCODE_KP_0)
            digit = '0';

        if (digit && conv->inputLen < CONVERTER_INPUT_MAX - 1) {
            conv->inputBuf[conv->inputLen++] = digit;
            conv->inputBuf[conv->inputLen]   = '\0';
        } else if ((key == SDLK_PERIOD || sc == SDL_SCANCODE_KP_PERIOD)
                   && !memchr(conv->inputBuf, '.', conv->inputLen)
                   && conv->inputLen < CONVERTER_INPUT_MAX - 1) {
            conv->inputBuf[conv->inputLen++] = '.';
            conv->inputBuf[conv->inputLen]   = '\0';
        } else if (key == SDLK_MINUS && conv->inputLen == 0) {
            conv->inputBuf[conv->inputLen++] = '-';
            conv->inputBuf[conv->inputLen]   = '\0';
        } else if ((key == SDLK_BACKSPACE || sc == SDL_SCANCODE_KP_BACKSPACE)
                   && conv->inputLen > 0) {
            conv->inputBuf[--conv->inputLen] = '\0';
        }
        break;
    }

    case SDL_EVENT_WINDOW_RESIZED:
        Clay_SetLayoutDimensions((Clay_Dimensions){
            (float)event->window.data1, (float)event->window.data2
        });
        break;

    case SDL_EVENT_MOUSE_MOTION:
        Clay_SetPointerState(
            (Clay_Vector2){ event->motion.x, event->motion.y },
            (event->motion.state & SDL_BUTTON_LMASK) != 0
        );
        break;

    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        Clay_SetPointerState(
            (Clay_Vector2){ event->button.x, event->button.y },
            event->button.button == SDL_BUTTON_LEFT
        );
        break;

    case SDL_EVENT_MOUSE_WHEEL:
        Clay_UpdateScrollContainers(true,
            (Clay_Vector2){ event->wheel.x, event->wheel.y }, 0.01f);
        break;

    default:
        break;
    }

    return SDL_APP_CONTINUE;
}

// ── SDL_AppIterate ────────────────────────────────────────────

SDL_AppResult SDL_AppIterate(void *appstate)
{
    AppState *state = (AppState *)appstate;

    Clay_RenderCommandArray cmds = ConverterUI_CreateLayout(&state->converter);

    SDL_SetRenderDrawColor(state->rendererData.renderer, 0, 0, 0, 255);
    SDL_RenderClear(state->rendererData.renderer);
    SDL_Clay_RenderClayCommands(&state->rendererData, &cmds);
    SDL_RenderPresent(state->rendererData.renderer);

    return SDL_APP_CONTINUE;
}

// ── SDL_AppQuit ───────────────────────────────────────────────

void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    if (result != SDL_APP_SUCCESS)
        SDL_LogError(SDL_LOG_CATEGORY_ERROR, "Application exited with error");

    AppState *state = (AppState *)appstate;
    if (!state) return;

    if (state->rendererData.renderer)
        SDL_DestroyRenderer(state->rendererData.renderer);

    if (state->window)
        SDL_DestroyWindow(state->window);

    if (state->rendererData.fonts) {
        for (Uint32 i = 0; i < CLAY_FONT_COUNT; i++)
            if (state->rendererData.fonts[i])
                TTF_CloseFont(state->rendererData.fonts[i]);
        SDL_free(state->rendererData.fonts);
    }

    if (state->rendererData.textEngine)
        TTF_DestroyRendererTextEngine(state->rendererData.textEngine);

    SDL_free(state);
    TTF_Quit();
}
