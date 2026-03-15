// ============================================================
// Converter UI — ubridge calculator layout
// ------------------------------------------------------------
// Sidebar: conversion categories (Temperature, Distance, ...)
// Main: input field, from/to unit buttons, result display
// ============================================================

#include "../../clay.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdbool.h>

// Defined in src/ files, compiled together with main.c
int temperature_try_convert(double input, const char *from, const char *to, double *out);
int distance_try_convert(double input, const char *from, const char *to, double *out);

static const int FONT_BODY = 0;

// ── Categories & units ────────────────────────────────────────

#define CATEGORY_COUNT      2
#define MAX_UNITS_PER_CAT   4
#define CONVERTER_INPUT_MAX 32
#define HISTORY_MAX         50

typedef struct {
    const char *label;  // abbreviation used in code and results (C, F, m, ft)
    const char *name;   // full name shown in the swap row
} UnitDef;

typedef struct {
    const char *name;
    UnitDef     units[MAX_UNITS_PER_CAT];
    int         unitCount;
} CategoryDef;

static CategoryDef categories[CATEGORY_COUNT] = {
    { "Temperature", { {"C", "Celsius"}, {"F", "Fahrenheit"} }, 2 },
    { "Distance",    { {"m", "Meter"}, {"ft", "Feet"}, {"in", "Inch"}, {"cm", "Centimeter"} }, 4 },
};

// ── History ───────────────────────────────────────────────────

typedef struct {
    char line[96];  // e.g. "32 F -> 0 C"
} HistoryEntry;

// ── State ─────────────────────────────────────────────────────

typedef struct {
    char   inputBuf[CONVERTER_INPUT_MAX];
    int    inputLen;
    int    category;
    int    fromUnit;
    int    toUnit;
    double result;
    bool   hasResult;
    char   resultStr[64];   // formatted result string (lifetime = struct)
    // history
    HistoryEntry history[HISTORY_MAX];
    int          historyCount;
    // window ref for file dialog
    SDL_Window  *window;
    // per-frame scratch buffer for Clay callback data
    char   arena[512];
    int    arenaOffset;
} ConverterUI_Data;

// ── Arena alloc ───────────────────────────────────────────────

static void *ArenaAlloc(ConverterUI_Data *d, size_t size) {
    size_t aligned = (size + 7) & ~(size_t)7;
    void  *p = d->arena + d->arenaOffset;
    d->arenaOffset += (int)aligned;
    return p;
}

// ── Interaction callbacks ─────────────────────────────────────

typedef struct { int *from; int *to; } SwapData;
typedef struct { ConverterUI_Data *data; } ExportClickData;

// forward declaration
void ConverterUI_ExportPDF(ConverterUI_Data *d);

typedef struct {
    ConverterUI_Data *data;
    int               category;
} CategoryClickData;

static void OnSwap(Clay_ElementId id, Clay_PointerData ptr, void *ud) {
    (void)id;
    if (ptr.state == CLAY_POINTER_DATA_PRESSED_THIS_FRAME) {
        SwapData *d = (SwapData *)ud;
        int tmp = *d->from;
        *d->from = *d->to;
        *d->to   = tmp;
    }
}

static void OnExportClick(Clay_ElementId id, Clay_PointerData ptr, void *ud) {
    (void)id;
    if (ptr.state == CLAY_POINTER_DATA_PRESSED_THIS_FRAME)
        ConverterUI_ExportPDF(((ExportClickData *)ud)->data);
}

static void OnCategoryClick(Clay_ElementId id, Clay_PointerData ptr, void *ud) {
    (void)id;
    if (ptr.state == CLAY_POINTER_DATA_PRESSED_THIS_FRAME) {
        CategoryClickData *d = (CategoryClickData *)ud;
        d->data->category  = d->category;
        d->data->fromUnit  = 1;   // classic direction: F or ft
        d->data->toUnit    = 0;   // classic direction: C or cm
        d->data->hasResult = false;
    }
}

// ── Colors ────────────────────────────────────────────────────

static Clay_Color C_BG     = { 28,  27,  34,  255 };
static Clay_Color C_PANEL  = { 45,  43,  55,  255 };
static Clay_Color C_INPUT  = { 20,  19,  28,  255 };
static Clay_Color C_ACCENT = { 225, 138, 50,  255 };
static Clay_Color C_WHITE  = { 255, 255, 255, 255 };
static Clay_Color C_DIM    = { 140, 135, 155, 255 };
static Clay_Color C_BTN    = { 65,  63,  80,  255 };
static Clay_Color C_HOVER  = { 85,  83,  103, 255 };

// ── Helpers ───────────────────────────────────────────────────

static Clay_String CS(const char *s) {
    return (Clay_String){ .chars = s, .length = (int)strlen(s) };
}

// ── Initialize ────────────────────────────────────────────────

ConverterUI_Data ConverterUI_Initialize(void) {
    ConverterUI_Data d = {0};
    d.category = 0;
    d.fromUnit = 1;   // F / ft  (classic "incoming" unit)
    d.toUnit   = 0;   // C / cm  (classic "output" unit)
    return d;
}

// ── Compute result ────────────────────────────────────────────

static void ComputeResult(ConverterUI_Data *d) {
    if (d->inputLen == 0) { d->hasResult = false; return; }

    double input = atof(d->inputBuf);
    CategoryDef *cat = &categories[d->category];
    const char  *from = cat->units[d->fromUnit].label;
    const char  *to   = cat->units[d->toUnit].label;
    double out = 0.0;
    bool   ok  = false;

    if (d->category == 0) ok = (bool)temperature_try_convert(input, from, to, &out);
    else                   ok = (bool)distance_try_convert(input, from, to, &out);

    d->hasResult = ok;
    d->result    = ok ? out : 0.0;

    if (ok)
        snprintf(d->resultStr, sizeof(d->resultStr), "%.6g %s", out, to);
}

// ── History functions ─────────────────────────────────────────

void ConverterUI_AddToHistory(ConverterUI_Data *d) {
    if (!d->hasResult || d->inputLen == 0) return;

    CategoryDef *cat = &categories[d->category];

    if (d->historyCount >= HISTORY_MAX) {
        memmove(&d->history[0], &d->history[1],
                (HISTORY_MAX - 1) * sizeof(HistoryEntry));
        d->historyCount--;
    }

    HistoryEntry *e = &d->history[d->historyCount++];
    snprintf(e->line, sizeof(e->line), "%s %s  ->  %s",
             d->inputBuf,
             cat->units[d->fromUnit].label,
             d->resultStr);
}

static void WritePDF(const char *path, ConverterUI_Data *d) {
    char content[8192];
    int  clen = 0;

    clen += snprintf(content + clen, sizeof(content) - clen,
        "BT\n/F1 16 Tf\n50 750 Td\n"
        "(ubridge - Conversion History) Tj\n"
        "/F1 11 Tf\n0 -35 Td\n");

    if (d->historyCount == 0) {
        clen += snprintf(content + clen, sizeof(content) - clen,
            "(No conversions recorded.) Tj\n");
    }

    for (int i = d->historyCount - 1; i >= 0; i--) {
        char safe[96];
        int  si = 0;
        for (int j = 0; d->history[i].line[j] && si < 90; j++) {
            unsigned char c = (unsigned char)d->history[i].line[j];
            if (c > 127) continue;
            if (c == '(' || c == ')' || c == '\\') safe[si++] = '\\';
            safe[si++] = (char)c;
        }
        safe[si] = '\0';
        clen += snprintf(content + clen, sizeof(content) - clen,
            "(%s) Tj\n0 -18 Td\n", safe);
    }

    clen += snprintf(content + clen, sizeof(content) - clen, "ET\n");

    FILE *f = fopen(path, "wb");
    if (!f) return;

    long offsets[5];
    fprintf(f, "%%PDF-1.4\n");

    offsets[0] = ftell(f);
    fprintf(f, "1 0 obj\n<< /Type /Catalog /Pages 2 0 R >>\nendobj\n\n");

    offsets[1] = ftell(f);
    fprintf(f, "2 0 obj\n<< /Type /Pages /Kids [3 0 R] /Count 1 >>\nendobj\n\n");

    offsets[2] = ftell(f);
    fprintf(f,
        "3 0 obj\n"
        "<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792]\n"
        "   /Contents 4 0 R /Resources << /Font << /F1 5 0 R >> >> >>\n"
        "endobj\n\n");

    offsets[3] = ftell(f);
    fprintf(f, "4 0 obj\n<< /Length %d >>\nstream\n%sendstream\nendobj\n\n",
            clen, content);

    offsets[4] = ftell(f);
    fprintf(f, "5 0 obj\n"
               "<< /Type /Font /Subtype /Type1 /BaseFont /Helvetica >>\n"
               "endobj\n\n");

    long xref = ftell(f);
    fprintf(f, "xref\n0 6\n");
    fprintf(f, "0000000000 65535 f \n");
    for (int i = 0; i < 5; i++)
        fprintf(f, "%010ld 00000 n \n", offsets[i]);

    fprintf(f, "trailer\n<< /Size 6 /Root 1 0 R >>\nstartxref\n%ld\n%%%%EOF\n", xref);
    fclose(f);
}

static void OnSaveDialogResult(void *userdata, const char * const *filelist, int filter) {
    (void)filter;
    if (!filelist || !filelist[0]) return;
    WritePDF(filelist[0], (ConverterUI_Data *)userdata);
}

void ConverterUI_ExportPDF(ConverterUI_Data *d) {
    SDL_DialogFileFilter filters[] = {{ "PDF file", "pdf" }};
    SDL_ShowSaveFileDialog(OnSaveDialogResult, d, d->window, filters, 1, "ubridge_history.pdf");
}

// ── Layout ────────────────────────────────────────────────────

Clay_RenderCommandArray ConverterUI_CreateLayout(ConverterUI_Data *d) {
    d->arenaOffset = 0;
    ComputeResult(d);

    Clay_BeginLayout();

    Clay_Sizing grow = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0) };

    CLAY(CLAY_ID("Root"), {
        .backgroundColor = C_BG,
        .layout = { .sizing = grow, .layoutDirection = CLAY_LEFT_TO_RIGHT }
    }) {
        CategoryDef *cat = &categories[d->category];

        // ── Sidebar ───────────────────────────────────────────
        CLAY(CLAY_ID("Sidebar"), {
            .backgroundColor = C_PANEL,
            .layout = {
                .layoutDirection = CLAY_TOP_TO_BOTTOM,
                .sizing   = { .width = CLAY_SIZING_FIXED(180), .height = CLAY_SIZING_GROW(0) },
                .padding  = CLAY_PADDING_ALL(20),
                .childGap = 10
            }
        }) {
            CLAY_TEXT(CLAY_STRING("ubridge"), CLAY_TEXT_CONFIG({
                .fontId = FONT_BODY, .fontSize = 20, .textColor = C_ACCENT
            }));

            // Spacer
            CLAY(CLAY_ID("SbSpacer"), {
                .layout = { .sizing = { .height = CLAY_SIZING_FIXED(8) }}
            }) {}

            for (int i = 0; i < CATEGORY_COUNT; i++) {

                bool sel = (i == d->category);
                CategoryClickData *cd = ArenaAlloc(d, sizeof(CategoryClickData));
                *cd = (CategoryClickData){ .data = d, .category = i };

                CLAY(CLAY_IDI("CatBtn", i), {
                    .backgroundColor = sel ? C_ACCENT : (Clay_Hovered() ? C_HOVER : C_BTN),
                    .cornerRadius    = CLAY_CORNER_RADIUS(6),
                    .layout = {
                        .sizing  = { .width = CLAY_SIZING_GROW(0) },
                        .padding = CLAY_PADDING_ALL(12)
                    }
                }) {
                    Clay_OnHover(OnCategoryClick, cd);
                    CLAY_TEXT(CS(categories[i].name), CLAY_TEXT_CONFIG({
                        .fontId = FONT_BODY, .fontSize = 15,
                        .textColor = sel ? C_BG : C_WHITE
                    }));
                }
            }

            // Push export button to the bottom
            CLAY(CLAY_ID("SbGrow"), {
                .layout = { .sizing = { .height = CLAY_SIZING_GROW(0) }}
            }) {}

            // Export PDF button
            ExportClickData *ed = ArenaAlloc(d, sizeof(ExportClickData));
            *ed = (ExportClickData){ .data = d };
            CLAY(CLAY_ID("ExportBtn"), {
                .backgroundColor = Clay_Hovered() ? C_HOVER : C_BTN,
                .cornerRadius    = CLAY_CORNER_RADIUS(6),
                .layout = {
                    .sizing  = { .width = CLAY_SIZING_GROW(0) },
                    .padding = CLAY_PADDING_ALL(12)
                }
            }) {
                Clay_OnHover(OnExportClick, ed);
                CLAY_TEXT(CLAY_STRING("Export PDF"), CLAY_TEXT_CONFIG({
                    .fontId = FONT_BODY, .fontSize = 14, .textColor = C_WHITE
                }));
            }
        }

        // ── Main area ─────────────────────────────────────────
        CLAY(CLAY_ID("Main"), {
            .backgroundColor = C_BG,
            .layout = {
                .layoutDirection = CLAY_TOP_TO_BOTTOM,
                .sizing   = grow,
                .padding  = CLAY_PADDING_ALL(32),
                .childGap = 20
            }
        }) {
            // Category title
            CLAY_TEXT(CS(cat->name), CLAY_TEXT_CONFIG({
                .fontId = FONT_BODY, .fontSize = 26, .textColor = C_WHITE
            }));

            // Input field
            CLAY(CLAY_ID("InputBox"), {
                .backgroundColor = C_INPUT,
                .cornerRadius    = CLAY_CORNER_RADIUS(8),
                .layout = {
                    .sizing         = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_FIXED(60) },
                    .padding        = { 20, 20, 0, 0 },
                    .childAlignment = { .y = CLAY_ALIGN_Y_CENTER }
                }
            }) {
                Clay_String inputStr = d->inputLen > 0
                    ? (Clay_String){ .chars = d->inputBuf, .length = d->inputLen }
                    : CLAY_STRING("0");
                CLAY_TEXT(inputStr, CLAY_TEXT_CONFIG({
                    .fontId = FONT_BODY, .fontSize = 34, .textColor = C_WHITE
                }));
            }

            // Swap row: [from] ↔ [to]  — click to invert
            SwapData *sd = ArenaAlloc(d, sizeof(SwapData));
            *sd = (SwapData){ .from = &d->fromUnit, .to = &d->toUnit };

            CLAY(CLAY_ID("SwapRow"), {
                .backgroundColor = Clay_Hovered() ? C_HOVER : C_BTN,
                .cornerRadius    = CLAY_CORNER_RADIUS(8),
                .layout = {
                    .childGap       = 12,
                    .padding        = { 20, 20, 14, 14 },
                    .childAlignment = { .y = CLAY_ALIGN_Y_CENTER }
                }
            }) {
                Clay_OnHover(OnSwap, sd);

                // Left arrow hint: press LEFT to cycle the source unit
                CLAY_TEXT(CLAY_STRING("<"), CLAY_TEXT_CONFIG({
                    .fontId = FONT_BODY, .fontSize = 18, .textColor = C_DIM
                }));
                CLAY_TEXT(CS(cat->units[d->fromUnit].name), CLAY_TEXT_CONFIG({
                    .fontId = FONT_BODY, .fontSize = 22, .textColor = C_ACCENT
                }));
                CLAY_TEXT(CLAY_STRING(">"), CLAY_TEXT_CONFIG({
                    .fontId = FONT_BODY, .fontSize = 18, .textColor = C_DIM
                }));

                CLAY_TEXT(CLAY_STRING("->"), CLAY_TEXT_CONFIG({
                    .fontId = FONT_BODY, .fontSize = 18, .textColor = C_DIM
                }));

                // Right arrow hint: press RIGHT to cycle the target unit
                CLAY_TEXT(CLAY_STRING("<"), CLAY_TEXT_CONFIG({
                    .fontId = FONT_BODY, .fontSize = 18, .textColor = C_DIM
                }));
                CLAY_TEXT(CS(cat->units[d->toUnit].name), CLAY_TEXT_CONFIG({
                    .fontId = FONT_BODY, .fontSize = 22, .textColor = C_WHITE
                }));
                CLAY_TEXT(CLAY_STRING(">"), CLAY_TEXT_CONFIG({
                    .fontId = FONT_BODY, .fontSize = 18, .textColor = C_DIM
                }));
            }

            // Result
            if (d->hasResult) {
                CLAY(CLAY_ID("ResultBox"), {
                    .backgroundColor = C_PANEL,
                    .cornerRadius    = CLAY_CORNER_RADIUS(8),
                    .layout = {
                        .sizing         = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_FIXED(80) },
                        .padding        = { 20, 20, 0, 0 },
                        .childAlignment = { .y = CLAY_ALIGN_Y_CENTER }
                    }
                }) {
                    CLAY_TEXT(CS(d->resultStr), CLAY_TEXT_CONFIG({
                        .fontId = FONT_BODY, .fontSize = 40, .textColor = C_ACCENT
                    }));
                }
            }

            // History list
            if (d->historyCount > 0) {
                CLAY_TEXT(CLAY_STRING("History"), CLAY_TEXT_CONFIG({
                    .fontId = FONT_BODY, .fontSize = 13, .textColor = C_DIM
                }));

                CLAY(CLAY_ID("HistoryList"), {
                    .clip = { .vertical = true, .childOffset = Clay_GetScrollOffset() },
                    .layout = {
                        .layoutDirection = CLAY_TOP_TO_BOTTOM,
                        .sizing  = { .width = CLAY_SIZING_GROW(0), .height = CLAY_SIZING_GROW(0) },
                        .childGap = 4
                    }
                }) {
                    for (int i = d->historyCount - 1; i >= 0; i--) {
                        CLAY(CLAY_IDI("HEntry", i), {
                            .backgroundColor = C_PANEL,
                            .cornerRadius    = CLAY_CORNER_RADIUS(4),
                            .layout = {
                                .sizing  = { .width = CLAY_SIZING_GROW(0) },
                                .padding = { 14, 14, 8, 8 }
                            }
                        }) {
                            Clay_String hs = { .chars = d->history[i].line, .length = (int)strlen(d->history[i].line) };
                            CLAY_TEXT(hs, CLAY_TEXT_CONFIG({ .fontId = FONT_BODY, .fontSize = 13, .textColor = C_WHITE }));
                        }
                    }
                }
            }
        }
    }

    return Clay_EndLayout();
}
