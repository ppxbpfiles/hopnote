#include "math_render.h"
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <wctype.h>

/* -------------------------------------------------------------------------
 * Lightweight built-in LaTeX math parser & Win32 GDI renderer
 * Supports: fractions, roots, sub/superscripts, big operators (\sum, \int),
 * accents (\hat, \bar, \vec, \overline), \left..\right delimiters,
 * matrices (pmatrix/bmatrix/vmatrix/matrix/cases), Greek & math symbols,
 * \text / \mathrm / \mathbf / \mathbb.
 * ------------------------------------------------------------------------- */

#define MATH_MAX_NODES   512
#define MATH_MAX_TEXT    64
#define MATH_MAX_CHILD   64

typedef enum {
    MN_TEXT = 0,
    MN_SEQ,
    MN_FRAC,
    MN_SQRT,
    MN_SCRIPT,
    MN_ACCENT,
    MN_DELIM,
    MN_MATRIX
} MathNodeKind;

typedef struct MathNode {
    MathNodeKind kind;
    int          style;      /* 0=italic(var), 1=roman(op/num/text), 2=bold, 3=bigop */
    wchar_t      text[MATH_MAX_TEXT];
    wchar_t      ldelim;
    wchar_t      rdelim;
    int          accent_kind;/* 1=hat, 2=bar/overline, 3=vec, 4=tilde, 5=dot */
    int          a;          /* child index or num/base/body */
    int          b;          /* child index or den/sup/root_deg */
    int          c;          /* child index or sub */
    int          kids[MATH_MAX_CHILD];
    int          kid_cnt;
    int          rows;
    int          cols;
    /* Measured layout metrics */
    int          w;
    int          asc;
    int          desc;
    int          font_px;
} MathNode;

typedef struct MathPool {
    MathNode nodes[MATH_MAX_NODES];
    int      count;
} MathPool;

#define MATH_FONT_CACHE_MAX 24
typedef struct MathFontSlot {
    int   px;
    int   style; /* 0=italic, 1=roman, 2=bold */
    HFONT hfont;
} MathFontSlot;

static MathFontSlot g_mfonts[MATH_FONT_CACHE_MAX];
static int g_mfont_cnt = 0;

static HFONT math_get_font(int px, int style)
{
    int i;
    if (px < 9) px = 9;
    if (px > 48) px = 48;
    for (i = 0; i < g_mfont_cnt; i++) {
        if (g_mfonts[i].px == px && g_mfonts[i].style == style)
            return g_mfonts[i].hfont;
    }
    {
        int weight = (style == 2) ? FW_BOLD : FW_NORMAL;
        DWORD italic = (style == 0) ? TRUE : FALSE;
        HFONT hf = CreateFontW(-px, 0, 0, 0, weight, italic, FALSE, FALSE,
                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                               CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_ROMAN, L"Cambria Math");
        if (g_mfont_cnt < MATH_FONT_CACHE_MAX) {
            g_mfonts[g_mfont_cnt].px = px;
            g_mfonts[g_mfont_cnt].style = style;
            g_mfonts[g_mfont_cnt].hfont = hf;
            g_mfont_cnt++;
        }
        return hf;
    }
}

void math_render_cleanup(void)
{
    int i;
    for (i = 0; i < g_mfont_cnt; i++) {
        if (g_mfonts[i].hfont) DeleteObject(g_mfonts[i].hfont);
        g_mfonts[i].hfont = NULL;
    }
    g_mfont_cnt = 0;
}

static int pool_alloc(MathPool *pool, MathNodeKind kind)
{
    MathNode *n;
    if (pool->count >= MATH_MAX_NODES) return -1;
    n = &pool->nodes[pool->count];
    memset(n, 0, sizeof(*n));
    n->kind = kind;
    n->a = n->b = n->c = -1;
    return pool->count++;
}

static int pool_text(MathPool *pool, const wchar_t *txt, int style)
{
    int id = pool_alloc(pool, MN_TEXT);
    if (id < 0) return -1;
    pool->nodes[id].style = style;
    wcsncpy(pool->nodes[id].text, txt ? txt : L"", MATH_MAX_TEXT - 1);
    pool->nodes[id].text[MATH_MAX_TEXT - 1] = L'\0';
    return id;
}

typedef struct MathSym {
    const wchar_t *cmd;
    const wchar_t *sym;
    int            style; /* 0=italic, 1=roman, 3=bigop */
} MathSym;

static const MathSym g_math_syms[] = {
    /* Greek lowercase */
    { L"alpha",      L"\u03B1", 0 }, { L"beta",       L"\u03B2", 0 },
    { L"gamma",      L"\u03B3", 0 }, { L"delta",      L"\u03B4", 0 },
    { L"epsilon",    L"\u03F5", 0 }, { L"varepsilon", L"\u03B5", 0 },
    { L"zeta",       L"\u03B6", 0 }, { L"eta",        L"\u03B7", 0 },
    { L"theta",      L"\u03B8", 0 }, { L"vartheta",   L"\u03D1", 0 },
    { L"iota",       L"\u03B9", 0 }, { L"kappa",      L"\u03BA", 0 },
    { L"lambda",     L"\u03BB", 0 }, { L"mu",         L"\u03BC", 0 },
    { L"nu",         L"\u03BD", 0 }, { L"xi",         L"\u03BE", 0 },
    { L"pi",         L"\u03C0", 0 }, { L"varpi",      L"\u03D6", 0 },
    { L"rho",        L"\u03C1", 0 }, { L"sigma",      L"\u03C3", 0 },
    { L"tau",        L"\u03C4", 0 }, { L"upsilon",    L"\u03C5", 0 },
    { L"phi",        L"\u03D5", 0 }, { L"varphi",     L"\u03C6", 0 },
    { L"chi",        L"\u03C7", 0 }, { L"psi",        L"\u03C8", 0 },
    { L"omega",      L"\u03C9", 0 },
    /* Greek uppercase */
    { L"Gamma",      L"\u0393", 1 }, { L"Delta",      L"\u0394", 1 },
    { L"Theta",      L"\u0398", 1 }, { L"Lambda",     L"\u039B", 1 },
    { L"Xi",         L"\u039E", 1 }, { L"Pi",         L"\u03A0", 1 },
    { L"Sigma",      L"\u03A3", 1 }, { L"Upsilon",    L"\u03A5", 1 },
    { L"Phi",        L"\u03A6", 1 }, { L"Psi",        L"\u03A8", 1 },
    { L"Omega",      L"\u03A9", 1 },
    /* Big operators */
    { L"sum",        L"\u2211", 3 }, { L"prod",       L"\u220F", 3 },
    { L"coprod",     L"\u2210", 3 }, { L"int",        L"\u222B", 3 },
    { L"iint",       L"\u222C", 3 }, { L"iiint",      L"\u222D", 3 },
    { L"oint",       L"\u222E", 3 }, { L"bigcup",     L"\u22C3", 3 },
    { L"bigcap",     L"\u22C2", 3 },
    /* Arithmetic & binary operators */
    { L"pm",         L"\u00B1", 1 }, { L"mp",         L"\u2213", 1 },
    { L"times",      L"\u00D7", 1 }, { L"div",        L"\u00F7", 1 },
    { L"cdot",       L"\u00B7", 1 }, { L"ast",        L"\u2217", 1 },
    { L"star",       L"\u22C6", 1 }, { L"circ",       L"\u2218", 1 },
    { L"bullet",     L"\u2022", 1 }, { L"oplus",      L"\u2295", 1 },
    { L"otimes",     L"\u2297", 1 }, { L"setminus",   L"\u2216", 1 },
    /* Relations */
    { L"le",         L"\u2264", 1 }, { L"leq",        L"\u2264", 1 },
    { L"ge",         L"\u2265", 1 }, { L"geq",        L"\u2265", 1 },
    { L"ne",         L"\u2260", 1 }, { L"neq",        L"\u2260", 1 },
    { L"approx",     L"\u2248", 1 }, { L"equiv",      L"\u2261", 1 },
    { L"sim",        L"\u223C", 1 }, { L"simeq",      L"\u2243", 1 },
    { L"cong",       L"\u2245", 1 }, { L"propto",     L"\u221D", 1 },
    { L"ll",         L"\u226A", 1 }, { L"gg",         L"\u226B", 1 },
    { L"mid",        L"\u2223", 1 }, { L"parallel",   L"\u2225", 1 },
    { L"perp",       L"\u22A5", 1 },
    /* Sets & logic */
    { L"in",         L"\u2208", 1 }, { L"notin",      L"\u2209", 1 },
    { L"ni",         L"\u220B", 1 }, { L"subset",     L"\u2282", 1 },
    { L"subseteq",   L"\u2286", 1 }, { L"supset",     L"\u2283", 1 },
    { L"supseteq",   L"\u2287", 1 }, { L"cup",        L"\u222A", 1 },
    { L"cap",        L"\u2229", 1 }, { L"emptyset",   L"\u2205", 1 },
    { L"varnothing", L"\u2205", 1 }, { L"forall",     L"\u2200", 1 },
    { L"exists",     L"\u2203", 1 }, { L"neg",        L"\u00AC", 1 },
    { L"lnot",       L"\u00AC", 1 }, { L"land",       L"\u2227", 1 },
    { L"lor",        L"\u2228", 1 }, { L"therefore",  L"\u2234", 1 },
    { L"because",    L"\u2235", 1 }, { L"implies",    L"\u21D2", 1 },
    { L"iff",        L"\u21D4", 1 },
    /* Arrows */
    { L"to",              L"\u2192", 1 }, { L"rightarrow",      L"\u2192", 1 },
    { L"leftarrow",       L"\u2190", 1 }, { L"leftrightarrow",  L"\u2194", 1 },
    { L"Rightarrow",      L"\u21D2", 1 }, { L"Leftarrow",       L"\u21D0", 1 },
    { L"Leftrightarrow",  L"\u21D4", 1 }, { L"mapsto",          L"\u21A6", 1 },
    { L"uparrow",         L"\u2191", 1 }, { L"downarrow",       L"\u2193", 1 },
    /* Misc symbols */
    { L"infty",      L"\u221E", 1 }, { L"partial",    L"\u2202", 1 },
    { L"nabla",      L"\u2207", 1 }, { L"hbar",       L"\u210F", 0 },
    { L"ell",        L"\u2113", 0 }, { L"Re",         L"\u211C", 1 },
    { L"Im",         L"\u2111", 1 }, { L"aleph",      L"\u2135", 1 },
    { L"angle",      L"\u2220", 1 }, { L"triangle",   L"\u25B3", 1 },
    { L"degree",     L"\u00B0", 1 }, { L"prime",      L"\u2032", 1 },
    { L"cdots",      L"\u22EF", 1 }, { L"ldots",      L"\u2026", 1 },
    { L"dots",       L"\u2026", 1 }, { L"vdots",      L"\u22EE", 1 },
    { L"ddots",      L"\u22F1", 1 }, { L"langle",     L"\u27E8", 1 },
    { L"rangle",     L"\u27E9", 1 }, { L"lfloor",     L"\u230A", 1 },
    { L"rfloor",     L"\u230B", 1 }, { L"lceil",      L"\u2308", 1 },
    { L"rceil",      L"\u2309", 1 },
    /* Standard roman functions */
    { L"sin", L"sin", 1 }, { L"cos", L"cos", 1 }, { L"tan", L"tan", 1 },
    { L"cot", L"cot", 1 }, { L"sec", L"sec", 1 }, { L"csc", L"csc", 1 },
    { L"arcsin", L"arcsin", 1 }, { L"arccos", L"arccos", 1 }, { L"arctan", L"arctan", 1 },
    { L"sinh", L"sinh", 1 }, { L"cosh", L"cosh", 1 }, { L"tanh", L"tanh", 1 },
    { L"log", L"log", 1 }, { L"ln",  L"ln",  1 }, { L"exp", L"exp", 1 },
    { L"lim", L"lim", 1 }, { L"sup", L"sup", 1 }, { L"inf", L"inf", 1 },
    { L"max", L"max", 1 }, { L"min", L"min", 1 }, { L"arg", L"arg", 1 },
    { L"det", L"det", 1 }, { L"dim", L"dim", 1 }, { L"gcd", L"gcd", 1 },
    { L"deg", L"deg", 1 }, { L"ker", L"ker", 1 }, { L"mod", L"mod", 1 },
    { L"Pr",  L"Pr",  1 }
};

static const MathSym *find_math_sym(const wchar_t *cmd)
{
    size_t i;
    for (i = 0; i < sizeof(g_math_syms) / sizeof(g_math_syms[0]); i++) {
        if (wcscmp(g_math_syms[i].cmd, cmd) == 0)
            return &g_math_syms[i];
    }
    return NULL;
}

typedef struct MathParser {
    const wchar_t *s;
    const wchar_t *end;
    MathPool      *pool;
} MathParser;

static void skip_ws(MathParser *p)
{
    while (p->s < p->end && iswspace(*p->s)) p->s++;
}

static int parse_seq(MathParser *p, const wchar_t *stop_cmd, int stop_brace, int stop_matrix);
static int parse_atom(MathParser *p);

static int parse_group_or_atom(MathParser *p)
{
    skip_ws(p);
    if (p->s < p->end && *p->s == L'{') {
        int id;
        p->s++;
        id = parse_seq(p, NULL, 1, 0);
        if (p->s < p->end && *p->s == L'}') p->s++;
        return id;
    }
    return parse_atom(p);
}

static void read_raw_group(MathParser *p, wchar_t *out, size_t cap)
{
    size_t n = 0;
    skip_ws(p);
    if (p->s < p->end && *p->s == L'{') {
        int depth = 1;
        p->s++;
        while (p->s < p->end && depth > 0) {
            if (*p->s == L'{') depth++;
            else if (*p->s == L'}') {
                depth--;
                if (depth == 0) { p->s++; break; }
            }
            if (n + 1 < cap) out[n++] = *p->s;
            p->s++;
        }
    } else if (p->s < p->end) {
        if (n + 1 < cap) out[n++] = *p->s;
        p->s++;
    }
    out[n] = L'\0';
}

static wchar_t parse_delim_char(MathParser *p)
{
    skip_ws(p);
    if (p->s >= p->end) return L'.';
    if (*p->s == L'\\') {
        p->s++;
        if (p->s >= p->end) return L'.';
        if (*p->s == L'{' || *p->s == L'}' || *p->s == L'|')
            return *p->s++;
        {
            wchar_t cmd[32];
            size_t n = 0;
            while (p->s < p->end && iswalpha(*p->s) && n < 31) cmd[n++] = *p->s++;
            cmd[n] = L'\0';
            if (wcscmp(cmd, L"langle") == 0) return L'\u27E8';
            if (wcscmp(cmd, L"rangle") == 0) return L'\u27E9';
            if (wcscmp(cmd, L"lfloor") == 0) return L'\u230A';
            if (wcscmp(cmd, L"rfloor") == 0) return L'\u230B';
            if (wcscmp(cmd, L"lceil") == 0)  return L'\u2308';
            if (wcscmp(cmd, L"rceil") == 0)  return L'\u2309';
            return L'.';
        }
    }
    return *p->s++;
}

static int parse_matrix_env(MathParser *p, const wchar_t *env)
{
    int id = pool_alloc(p->pool, MN_MATRIX);
    int rows = 0, max_cols = 0, cur_cols = 0;
    if (id < 0) return -1;

    if (wcscmp(env, L"pmatrix") == 0) {
        p->pool->nodes[id].ldelim = L'('; p->pool->nodes[id].rdelim = L')';
    } else if (wcscmp(env, L"bmatrix") == 0) {
        p->pool->nodes[id].ldelim = L'['; p->pool->nodes[id].rdelim = L']';
    } else if (wcscmp(env, L"Bmatrix") == 0) {
        p->pool->nodes[id].ldelim = L'{'; p->pool->nodes[id].rdelim = L'}';
    } else if (wcscmp(env, L"vmatrix") == 0) {
        p->pool->nodes[id].ldelim = L'|'; p->pool->nodes[id].rdelim = L'|';
    } else if (wcscmp(env, L"cases") == 0) {
        p->pool->nodes[id].ldelim = L'{'; p->pool->nodes[id].rdelim = L'.';
    } else {
        p->pool->nodes[id].ldelim = L'.'; p->pool->nodes[id].rdelim = L'.';
    }

    while (p->s < p->end) {
        int cell = parse_seq(p, L"end", 0, 1);
        if (p->pool->nodes[id].kid_cnt < MATH_MAX_CHILD)
            p->pool->nodes[id].kids[p->pool->nodes[id].kid_cnt++] = cell;
        cur_cols++;
        if (cur_cols > max_cols) max_cols = cur_cols;

        if (p->s < p->end && *p->s == L'&') {
            p->s++;
            continue;
        }
        if (p->s + 1 < p->end && p->s[0] == L'\\' && p->s[1] == L'\\') {
            p->s += 2;
            rows++;
            cur_cols = 0;
            skip_ws(p);
            if (p->s + 4 <= p->end && wcsncmp(p->s, L"\\end", 4) == 0) {
                wchar_t dummy[32];
                p->s += 4;
                read_raw_group(p, dummy, 32);
                break;
            }
            continue;
        }
        if (p->s + 4 <= p->end && wcsncmp(p->s, L"\\end", 4) == 0) {
            wchar_t dummy[32];
            p->s += 4;
            read_raw_group(p, dummy, 32);
            rows++;
            break;
        }
        rows++;
        break;
    }
    if (rows < 1) rows = 1;
    if (max_cols < 1) max_cols = 1;
    p->pool->nodes[id].rows = rows;
    p->pool->nodes[id].cols = max_cols;
    return id;
}

static int parse_atom(MathParser *p)
{
    skip_ws(p);
    if (p->s >= p->end) return -1;

    if (*p->s == L'{') {
        int id;
        p->s++;
        id = parse_seq(p, NULL, 1, 0);
        if (p->s < p->end && *p->s == L'}') p->s++;
        return id;
    }

    if (*p->s == L'\\') {
        wchar_t cmd[48];
        size_t n = 0;
        p->s++;
        if (p->s >= p->end) return -1;
        if (!iswalpha(*p->s)) {
            wchar_t c = *p->s++;
            if (c == L',' || c == L';' || c == L':' || c == L' ')
                return pool_text(p->pool, L" ", 1);
            if (c == L'!') return pool_text(p->pool, L"", 1);
            {
                wchar_t buf[2] = { c, L'\0' };
                return pool_text(p->pool, buf, 1);
            }
        }
        while (p->s < p->end && iswalpha(*p->s) && n < 47) cmd[n++] = *p->s++;
        cmd[n] = L'\0';

        if (wcscmp(cmd, L"frac") == 0 || wcscmp(cmd, L"dfrac") == 0 || wcscmp(cmd, L"tfrac") == 0) {
            int id = pool_alloc(p->pool, MN_FRAC);
            if (id < 0) return -1;
            p->pool->nodes[id].a = parse_group_or_atom(p);
            p->pool->nodes[id].b = parse_group_or_atom(p);
            return id;
        }
        if (wcscmp(cmd, L"sqrt") == 0) {
            int id = pool_alloc(p->pool, MN_SQRT);
            if (id < 0) return -1;
            skip_ws(p);
            if (p->s < p->end && *p->s == L'[') {
                const wchar_t *start = ++p->s;
                const wchar_t *rb = start;
                while (rb < p->end && *rb != L']') rb++;
                {
                    MathParser sub = { start, rb, p->pool };
                    p->pool->nodes[id].b = parse_seq(&sub, NULL, 0, 0);
                }
                p->s = (rb < p->end) ? (rb + 1) : p->end;
            }
            p->pool->nodes[id].a = parse_group_or_atom(p);
            return id;
        }
        if (wcscmp(cmd, L"left") == 0) {
            int id = pool_alloc(p->pool, MN_DELIM);
            if (id < 0) return -1;
            p->pool->nodes[id].ldelim = parse_delim_char(p);
            p->pool->nodes[id].a = parse_seq(p, L"right", 0, 0);
            if (p->s + 6 <= p->end && wcsncmp(p->s, L"\\right", 6) == 0) {
                p->s += 6;
                p->pool->nodes[id].rdelim = parse_delim_char(p);
            } else {
                p->pool->nodes[id].rdelim = L'.';
            }
            return id;
        }
        if (wcscmp(cmd, L"begin") == 0) {
            wchar_t env[32];
            read_raw_group(p, env, 32);
            return parse_matrix_env(p, env);
        }
        if (wcscmp(cmd, L"text") == 0 || wcscmp(cmd, L"mathrm") == 0 || wcscmp(cmd, L"operatorname") == 0) {
            wchar_t raw[MATH_MAX_TEXT];
            read_raw_group(p, raw, MATH_MAX_TEXT);
            return pool_text(p->pool, raw, 1);
        }
        if (wcscmp(cmd, L"mathbf") == 0 || wcscmp(cmd, L"bm") == 0 || wcscmp(cmd, L"boldsymbol") == 0) {
            wchar_t raw[MATH_MAX_TEXT];
            read_raw_group(p, raw, MATH_MAX_TEXT);
            return pool_text(p->pool, raw, 2);
        }
        if (wcscmp(cmd, L"mathbb") == 0) {
            wchar_t raw[16];
            read_raw_group(p, raw, 16);
            if (wcscmp(raw, L"R") == 0) return pool_text(p->pool, L"\u211D", 1);
            if (wcscmp(raw, L"N") == 0) return pool_text(p->pool, L"\u2115", 1);
            if (wcscmp(raw, L"Z") == 0) return pool_text(p->pool, L"\u2124", 1);
            if (wcscmp(raw, L"Q") == 0) return pool_text(p->pool, L"\u211A", 1);
            if (wcscmp(raw, L"C") == 0) return pool_text(p->pool, L"\u2102", 1);
            return pool_text(p->pool, raw, 2);
        }
        if (wcscmp(cmd, L"hat") == 0 || wcscmp(cmd, L"widehat") == 0) {
            int id = pool_alloc(p->pool, MN_ACCENT);
            if (id < 0) return -1;
            p->pool->nodes[id].accent_kind = 1;
            p->pool->nodes[id].a = parse_group_or_atom(p);
            return id;
        }
        if (wcscmp(cmd, L"bar") == 0 || wcscmp(cmd, L"overline") == 0) {
            int id = pool_alloc(p->pool, MN_ACCENT);
            if (id < 0) return -1;
            p->pool->nodes[id].accent_kind = 2;
            p->pool->nodes[id].a = parse_group_or_atom(p);
            return id;
        }
        if (wcscmp(cmd, L"vec") == 0 || wcscmp(cmd, L"overrightarrow") == 0) {
            int id = pool_alloc(p->pool, MN_ACCENT);
            if (id < 0) return -1;
            p->pool->nodes[id].accent_kind = 3;
            p->pool->nodes[id].a = parse_group_or_atom(p);
            return id;
        }
        if (wcscmp(cmd, L"tilde") == 0 || wcscmp(cmd, L"widetilde") == 0) {
            int id = pool_alloc(p->pool, MN_ACCENT);
            if (id < 0) return -1;
            p->pool->nodes[id].accent_kind = 4;
            p->pool->nodes[id].a = parse_group_or_atom(p);
            return id;
        }
        if (wcscmp(cmd, L"dot") == 0) {
            int id = pool_alloc(p->pool, MN_ACCENT);
            if (id < 0) return -1;
            p->pool->nodes[id].accent_kind = 5;
            p->pool->nodes[id].a = parse_group_or_atom(p);
            return id;
        }
        if (wcscmp(cmd, L"quad") == 0)  return pool_text(p->pool, L"  ", 1);
        if (wcscmp(cmd, L"qquad") == 0) return pool_text(p->pool, L"    ", 1);
        if (wcscmp(cmd, L"displaystyle") == 0 || wcscmp(cmd, L"limits") == 0 || wcscmp(cmd, L"nolimits") == 0)
            return pool_text(p->pool, L"", 1);

        {
            const MathSym *sym = find_math_sym(cmd);
            if (sym) return pool_text(p->pool, sym->sym, sym->style);
        }
        return pool_text(p->pool, cmd, 1);
    }

    if (iswdigit(*p->s)) {
        wchar_t buf[MATH_MAX_TEXT];
        size_t n = 0;
        while (p->s < p->end && (iswdigit(*p->s) || (*p->s == L'.' && p->s + 1 < p->end && iswdigit(p->s[1]))) && n < MATH_MAX_TEXT - 1)
            buf[n++] = *p->s++;
        buf[n] = L'\0';
        return pool_text(p->pool, buf, 1);
    }

    if ((*p->s >= L'a' && *p->s <= L'z') || (*p->s >= L'A' && *p->s <= L'Z')) {
        wchar_t buf[2] = { *p->s++, L'\0' };
        return pool_text(p->pool, buf, 0);
    }

    if (*p->s == L'-') {
        p->s++;
        return pool_text(p->pool, L"\u2212", 1);
    }

    {
        wchar_t buf[2] = { *p->s++, L'\0' };
        return pool_text(p->pool, buf, 1);
    }
}

static int parse_seq(MathParser *p, const wchar_t *stop_cmd, int stop_brace, int stop_matrix)
{
    int seq = pool_alloc(p->pool, MN_SEQ);
    if (seq < 0) return -1;

    while (p->s < p->end) {
        skip_ws(p);
        if (p->s >= p->end) break;
        if (stop_brace && *p->s == L'}') break;
        if (stop_matrix) {
            if (*p->s == L'&') break;
            if (p->s + 1 < p->end && p->s[0] == L'\\' && p->s[1] == L'\\') break;
        }
        if (stop_cmd && *p->s == L'\\') {
            size_t clen = wcslen(stop_cmd);
            if (p->s + 1 + clen <= p->end &&
                wcsncmp(p->s + 1, stop_cmd, clen) == 0 &&
                (p->s + 1 + clen == p->end || !iswalpha(p->s[1 + clen]))) {
                break;
            }
        }
        if (*p->s == L'^' || *p->s == L'_') {
            int base = pool_text(p->pool, L"", 1);
            int sc = pool_alloc(p->pool, MN_SCRIPT);
            if (sc >= 0) {
                p->pool->nodes[sc].a = base;
                while (p->s < p->end && (*p->s == L'^' || *p->s == L'_')) {
                    wchar_t op = *p->s++;
                    int arg = parse_group_or_atom(p);
                    if (op == L'^') p->pool->nodes[sc].b = arg;
                    else            p->pool->nodes[sc].c = arg;
                    skip_ws(p);
                }
                if (p->pool->nodes[seq].kid_cnt < MATH_MAX_CHILD)
                    p->pool->nodes[seq].kids[p->pool->nodes[seq].kid_cnt++] = sc;
            }
            continue;
        }

        {
            int atom = parse_atom(p);
            if (atom < 0) break;
            skip_ws(p);
            if (p->s < p->end && (*p->s == L'^' || *p->s == L'_')) {
                int sc = pool_alloc(p->pool, MN_SCRIPT);
                if (sc >= 0) {
                    p->pool->nodes[sc].a = atom;
                    while (p->s < p->end && (*p->s == L'^' || *p->s == L'_')) {
                        wchar_t op = *p->s++;
                        int arg = parse_group_or_atom(p);
                        if (op == L'^') p->pool->nodes[sc].b = arg;
                        else            p->pool->nodes[sc].c = arg;
                        skip_ws(p);
                    }
                    atom = sc;
                }
            }
            if (p->pool->nodes[seq].kid_cnt < MATH_MAX_CHILD)
                p->pool->nodes[seq].kids[p->pool->nodes[seq].kid_cnt++] = atom;
        }
    }
    return seq;
}

static int is_spaced_op(const wchar_t *t)
{
    if (!t || !t[0] || t[1]) return 0;
    return (t[0] == L'=' || t[0] == L'+' || t[0] == L'\u2212' || t[0] == L'<' || t[0] == L'>' ||
            t[0] == L'\u00B1' || t[0] == L'\u2213' || t[0] == L'\u00D7' || t[0] == L'\u00F7' ||
            t[0] == L'\u2264' || t[0] == L'\u2265' || t[0] == L'\u2260' || t[0] == L'\u2248' ||
            t[0] == L'\u2261' || t[0] == L'\u2192' || t[0] == L'\u2190' || t[0] == L'\u21D2' ||
            t[0] == L'\u21D4' || t[0] == L'\u2208' || t[0] == L'\u2209' || t[0] == L'\u2282' ||
            t[0] == L'\u2286' || t[0] == L'\u222A' || t[0] == L'\u2229');
}

static void measure_node(HDC hdc, MathPool *pool, int id, int px, int disp)
{
    MathNode *n;
    if (id < 0 || id >= pool->count) return;
    n = &pool->nodes[id];
    n->font_px = px;

    switch (n->kind) {
    case MN_TEXT: {
        int use_px = (n->style == 3) ? (disp ? (px * 155 / 100) : (px * 125 / 100)) : px;
        int fstyle = (n->style == 3) ? 1 : n->style;
        HFONT hf = math_get_font(use_px, fstyle);
        HGDIOBJ of = SelectObject(hdc, hf);
        TEXTMETRICW tm;
        SIZE sz = { 0, 0 };
        int pad = is_spaced_op(n->text) ? (px / 5 + 1) : 0;
        GetTextMetricsW(hdc, &tm);
        if (n->text[0])
            GetTextExtentPoint32W(hdc, n->text, (int)wcslen(n->text), &sz);
        SelectObject(hdc, of);
        n->font_px = use_px;
        n->w = sz.cx + pad * 2 + (fstyle == 0 && n->text[0] ? 1 : 0);
        if (n->style == 3) {
            int total = tm.tmAscent + tm.tmDescent;
            n->asc  = total / 2 + px / 5;
            n->desc = total - n->asc;
        } else {
            n->asc  = tm.tmAscent;
            n->desc = tm.tmDescent;
        }
        break;
    }
    case MN_SEQ: {
        int i, w = 0, asc = px * 7 / 10, desc = px * 2 / 10;
        for (i = 0; i < n->kid_cnt; i++) {
            int cid = n->kids[i];
            if (cid < 0) continue;
            measure_node(hdc, pool, cid, px, disp);
            w += pool->nodes[cid].w;
            if (pool->nodes[cid].asc > asc) asc = pool->nodes[cid].asc;
            if (pool->nodes[cid].desc > desc) desc = pool->nodes[cid].desc;
        }
        n->w = w; n->asc = asc; n->desc = desc;
        break;
    }
    case MN_FRAC: {
        int cpx = disp ? (px * 86 / 100) : (px * 76 / 100);
        int nw = 0, nh = 0, dw = 0, dh = 0;
        int axis = px * 32 / 100;
        if (cpx < 10) cpx = 10;
        if (n->a >= 0) {
            measure_node(hdc, pool, n->a, cpx, 0);
            nw = pool->nodes[n->a].w;
            nh = pool->nodes[n->a].asc + pool->nodes[n->a].desc;
        }
        if (n->b >= 0) {
            measure_node(hdc, pool, n->b, cpx, 0);
            dw = pool->nodes[n->b].w;
            dh = pool->nodes[n->b].asc + pool->nodes[n->b].desc;
        }
        n->w = (nw > dw ? nw : dw) + 8;
        n->asc  = axis + 3 + nh;
        n->desc = (dh + 3) - axis;
        if (n->desc < px / 4) n->desc = px / 4;
        break;
    }
    case MN_SQRT: {
        int bw = 0, ba = px * 7 / 10, bd = px * 2 / 10;
        int rad_w = px * 55 / 100 + 2;
        if (n->a >= 0) {
            measure_node(hdc, pool, n->a, px, 0);
            bw = pool->nodes[n->a].w;
            ba = pool->nodes[n->a].asc;
            bd = pool->nodes[n->a].desc;
        }
        if (n->b >= 0) {
            measure_node(hdc, pool, n->b, px * 60 / 100, 0);
            if (pool->nodes[n->b].w + 2 > rad_w) rad_w = pool->nodes[n->b].w + 2;
        }
        n->w = rad_w + bw + 4;
        n->asc = ba + 4;
        n->desc = bd + 1;
        break;
    }
    case MN_SCRIPT: {
        int spx = px * 68 / 100;
        int bw = 0, ba = px * 7 / 10, bd = px * 2 / 10;
        int is_big = 0;
        if (spx < 9) spx = 9;
        if (n->a >= 0) {
            measure_node(hdc, pool, n->a, px, disp);
            bw = pool->nodes[n->a].w;
            ba = pool->nodes[n->a].asc;
            bd = pool->nodes[n->a].desc;
            if (pool->nodes[n->a].kind == MN_TEXT && pool->nodes[n->a].style == 3 && disp)
                is_big = 1;
        }
        if (n->b >= 0) measure_node(hdc, pool, n->b, spx, 0);
        if (n->c >= 0) measure_node(hdc, pool, n->c, spx, 0);

        if (is_big) {
            int maxw = bw;
            int asc = ba, desc = bd;
            if (n->b >= 0) {
                if (pool->nodes[n->b].w > maxw) maxw = pool->nodes[n->b].w;
                asc += pool->nodes[n->b].asc + pool->nodes[n->b].desc + 1;
            }
            if (n->c >= 0) {
                if (pool->nodes[n->c].w > maxw) maxw = pool->nodes[n->c].w;
                desc += pool->nodes[n->c].asc + pool->nodes[n->c].desc + 1;
            }
            n->w = maxw + 4;
            n->asc = asc;
            n->desc = desc;
        } else {
            int sw = 0, asc = ba, desc = bd;
            if (n->b >= 0) {
                int sup_top = (ba * 55 / 100) + pool->nodes[n->b].asc;
                if (pool->nodes[n->b].w > sw) sw = pool->nodes[n->b].w;
                if (sup_top > asc) asc = sup_top;
            }
            if (n->c >= 0) {
                int sub_bot = (px * 25 / 100) + pool->nodes[n->c].desc + (pool->nodes[n->c].asc / 2);
                if (pool->nodes[n->c].w > sw) sw = pool->nodes[n->c].w;
                if (sub_bot > desc) desc = sub_bot;
            }
            n->w = bw + sw + (sw > 0 ? 1 : 0);
            n->asc = asc;
            n->desc = desc;
        }
        break;
    }
    case MN_ACCENT: {
        int bw = px / 2, ba = px * 7 / 10, bd = px * 2 / 10;
        if (n->a >= 0) {
            measure_node(hdc, pool, n->a, px, disp);
            bw = pool->nodes[n->a].w;
            ba = pool->nodes[n->a].asc;
            bd = pool->nodes[n->a].desc;
        }
        n->w = bw + 2;
        n->asc = ba + 5;
        n->desc = bd;
        break;
    }
    case MN_DELIM: {
        int bw = 0, ba = px * 7 / 10, bd = px * 2 / 10;
        int dw = px * 35 / 100 + 2;
        if (n->a >= 0) {
            measure_node(hdc, pool, n->a, px, disp);
            bw = pool->nodes[n->a].w;
            ba = pool->nodes[n->a].asc;
            bd = pool->nodes[n->a].desc;
        }
        n->w = bw + (n->ldelim != L'.' ? dw : 0) + (n->rdelim != L'.' ? dw : 0);
        n->asc = ba + 2;
        n->desc = bd + 2;
        break;
    }
    case MN_MATRIX: {
        int r, c, col_w[16] = { 0 }, row_a[16] = { 0 }, row_d[16] = { 0 };
        int tot_w = 0, tot_h = 0;
        int cpx = disp ? (px * 90 / 100) : (px * 80 / 100);
        int dw = px * 40 / 100 + 2;
        int rows = n->rows < 16 ? n->rows : 16;
        int cols = n->cols < 16 ? n->cols : 16;
        for (r = 0; r < rows; r++) {
            row_a[r] = cpx * 7 / 10;
            row_d[r] = cpx * 3 / 10;
            for (c = 0; c < cols; c++) {
                int idx = r * n->cols + c;
                if (idx < n->kid_cnt && n->kids[idx] >= 0) {
                    int cid = n->kids[idx];
                    measure_node(hdc, pool, cid, cpx, 0);
                    if (pool->nodes[cid].w > col_w[c]) col_w[c] = pool->nodes[cid].w;
                    if (pool->nodes[cid].asc > row_a[r]) row_a[r] = pool->nodes[cid].asc;
                    if (pool->nodes[cid].desc > row_d[r]) row_d[r] = pool->nodes[cid].desc;
                }
            }
            tot_h += row_a[r] + row_d[r] + 4;
        }
        for (c = 0; c < cols; c++) tot_w += col_w[c] + (c > 0 ? 10 : 0);
        n->w = tot_w + 8 + (n->ldelim != L'.' ? dw : 0) + (n->rdelim != L'.' ? dw : 0);
        n->asc = tot_h / 2 + px * 28 / 100;
        n->desc = tot_h - n->asc;
        if (n->desc < px / 4) n->desc = px / 4;
        break;
    }
    }
}

static void draw_tall_delim(HDC hdc, wchar_t ch, int x, int top, int bot, int w, COLORREF col)
{
    HPEN pen;
    HGDIOBJ op;
    int h = bot - top;
    int mid = (top + bot) / 2;
    if (ch == L'.' || h <= 0) return;
    pen = CreatePen(PS_SOLID, (h > 28) ? 2 : 1, col);
    op = SelectObject(hdc, pen);
    if (ch == L'(') {
        int r = (w > 4) ? (w / 2) : 2;
        MoveToEx(hdc, x + w - 2, top + 1, NULL);
        LineTo(hdc, x + w - 2 - r, top + h / 5);
        LineTo(hdc, x + w - 2 - r, bot - h / 5);
        LineTo(hdc, x + w - 2, bot - 1);
    } else if (ch == L')') {
        int r = (w > 4) ? (w / 2) : 2;
        MoveToEx(hdc, x + 2, top + 1, NULL);
        LineTo(hdc, x + 2 + r, top + h / 5);
        LineTo(hdc, x + 2 + r, bot - h / 5);
        LineTo(hdc, x + 2, bot - 1);
    } else if (ch == L'[') {
        MoveToEx(hdc, x + w - 2, top + 1, NULL);
        LineTo(hdc, x + 2, top + 1);
        LineTo(hdc, x + 2, bot - 1);
        LineTo(hdc, x + w - 2, bot - 1);
    } else if (ch == L']') {
        MoveToEx(hdc, x + 2, top + 1, NULL);
        LineTo(hdc, x + w - 2, top + 1);
        LineTo(hdc, x + w - 2, bot - 1);
        LineTo(hdc, x + 2, bot - 1);
    } else if (ch == L'{') {
        int cx = x + w / 2;
        MoveToEx(hdc, x + w - 1, top + 1, NULL);
        LineTo(hdc, cx, top + 4);
        LineTo(hdc, cx, mid - 2);
        LineTo(hdc, x + 1, mid);
        LineTo(hdc, cx, mid + 2);
        LineTo(hdc, cx, bot - 4);
        LineTo(hdc, x + w - 1, bot - 1);
    } else if (ch == L'}') {
        int cx = x + w / 2;
        MoveToEx(hdc, x + 1, top + 1, NULL);
        LineTo(hdc, cx, top + 4);
        LineTo(hdc, cx, mid - 2);
        LineTo(hdc, x + w - 1, mid);
        LineTo(hdc, cx, mid + 2);
        LineTo(hdc, cx, bot - 4);
        LineTo(hdc, x + 1, bot - 1);
    } else if (ch == L'|') {
        int cx = x + w / 2;
        MoveToEx(hdc, cx, top + 1, NULL);
        LineTo(hdc, cx, bot - 1);
    } else {
        RECT r = { x, top, x + w, bot };
        wchar_t b[2] = { ch, L'\0' };
        DrawTextW(hdc, b, 1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    SelectObject(hdc, op);
    DeleteObject(pen);
}

static void draw_node(HDC hdc, const MathPool *pool, int id, int x, int base_y, int disp, COLORREF col)
{
    const MathNode *n;
    if (id < 0 || id >= pool->count) return;
    n = &pool->nodes[id];

    switch (n->kind) {
    case MN_TEXT: {
        int fstyle = (n->style == 3) ? 1 : n->style;
        HFONT hf = math_get_font(n->font_px, fstyle);
        HGDIOBJ of = SelectObject(hdc, hf);
        TEXTMETRICW tm;
        int pad = is_spaced_op(n->text) ? (n->font_px / 5 + 1) : 0;
        GetTextMetricsW(hdc, &tm);
        SetTextColor(hdc, col);
        if (n->text[0]) {
            int ty = (n->style == 3) ? (base_y - n->asc) : (base_y - tm.tmAscent);
            TextOutW(hdc, x + pad, ty, n->text, (int)wcslen(n->text));
        }
        SelectObject(hdc, of);
        break;
    }
    case MN_SEQ: {
        int i, cx = x;
        for (i = 0; i < n->kid_cnt; i++) {
            int cid = n->kids[i];
            if (cid < 0) continue;
            draw_node(hdc, pool, cid, cx, base_y, disp, col);
            cx += pool->nodes[cid].w;
        }
        break;
    }
    case MN_FRAC: {
        int axis = n->font_px * 32 / 100;
        int bar_y = base_y - axis;
        HPEN pen = CreatePen(PS_SOLID, 1, col);
        HGDIOBJ op = SelectObject(hdc, pen);
        MoveToEx(hdc, x + 2, bar_y, NULL);
        LineTo(hdc, x + n->w - 2, bar_y);
        SelectObject(hdc, op);
        DeleteObject(pen);
        if (n->a >= 0) {
            const MathNode *num = &pool->nodes[n->a];
            int nx = x + (n->w - num->w) / 2;
            int ny = bar_y - 3 - num->desc;
            draw_node(hdc, pool, n->a, nx, ny, 0, col);
        }
        if (n->b >= 0) {
            const MathNode *den = &pool->nodes[n->b];
            int dx = x + (n->w - den->w) / 2;
            int dy = bar_y + 3 + den->asc;
            draw_node(hdc, pool, n->b, dx, dy, 0, col);
        }
        break;
    }
    case MN_SQRT: {
        int rad_w = n->font_px * 55 / 100 + 2;
        int top_y = base_y - n->asc + 2;
        int bot_y = base_y + n->desc - 2;
        HPEN pen = CreatePen(PS_SOLID, 1, col);
        HGDIOBJ op;
        if (n->b >= 0 && pool->nodes[n->b].w + 2 > rad_w)
            rad_w = pool->nodes[n->b].w + 2;
        op = SelectObject(hdc, pen);
        MoveToEx(hdc, x + 1, (top_y + bot_y) / 2, NULL);
        LineTo(hdc, x + rad_w / 3, (top_y + bot_y) / 2);
        LineTo(hdc, x + rad_w * 2 / 3, bot_y);
        LineTo(hdc, x + rad_w, top_y);
        LineTo(hdc, x + n->w - 1, top_y);
        SelectObject(hdc, op);
        DeleteObject(pen);
        if (n->b >= 0) {
            draw_node(hdc, pool, n->b, x + 1, (top_y + bot_y) / 2 - 2, 0, col);
        }
        if (n->a >= 0) {
            draw_node(hdc, pool, n->a, x + rad_w + 2, base_y, 0, col);
        }
        break;
    }
    case MN_SCRIPT: {
        int is_big = (n->a >= 0 && pool->nodes[n->a].kind == MN_TEXT && pool->nodes[n->a].style == 3 && disp);
        if (is_big) {
            const MathNode *bn = &pool->nodes[n->a];
            int bx = x + (n->w - bn->w) / 2;
            draw_node(hdc, pool, n->a, bx, base_y, disp, col);
            if (n->b >= 0) {
                const MathNode *sn = &pool->nodes[n->b];
                draw_node(hdc, pool, n->b, x + (n->w - sn->w) / 2, base_y - bn->asc - sn->desc - 1, 0, col);
            }
            if (n->c >= 0) {
                const MathNode *cn = &pool->nodes[n->c];
                draw_node(hdc, pool, n->c, x + (n->w - cn->w) / 2, base_y + bn->desc + cn->asc + 1, 0, col);
            }
        } else {
            int bw = (n->a >= 0) ? pool->nodes[n->a].w : 0;
            int ba = (n->a >= 0) ? pool->nodes[n->a].asc : (n->font_px * 7 / 10);
            if (n->a >= 0) draw_node(hdc, pool, n->a, x, base_y, disp, col);
            if (n->b >= 0) {
                int sy = base_y - (ba * 55 / 100);
                draw_node(hdc, pool, n->b, x + bw + 1, sy, 0, col);
            }
            if (n->c >= 0) {
                int cy = base_y + (n->font_px * 28 / 100);
                draw_node(hdc, pool, n->c, x + bw + 1, cy, 0, col);
            }
        }
        break;
    }
    case MN_ACCENT: {
        int top_y = base_y - n->asc + 2;
        HPEN pen = CreatePen(PS_SOLID, 1, col);
        HGDIOBJ op = SelectObject(hdc, pen);
        if (n->accent_kind == 2) {
            MoveToEx(hdc, x + 1, top_y, NULL);
            LineTo(hdc, x + n->w - 1, top_y);
        } else if (n->accent_kind == 1) {
            int cx = x + n->w / 2;
            MoveToEx(hdc, x + 2, top_y + 3, NULL);
            LineTo(hdc, cx, top_y);
            LineTo(hdc, x + n->w - 2, top_y + 3);
        } else if (n->accent_kind == 3) {
            MoveToEx(hdc, x + 1, top_y + 1, NULL);
            LineTo(hdc, x + n->w - 2, top_y + 1);
            LineTo(hdc, x + n->w - 5, top_y - 1);
            MoveToEx(hdc, x + n->w - 2, top_y + 1, NULL);
            LineTo(hdc, x + n->w - 5, top_y + 3);
        } else if (n->accent_kind == 4) {
            int cx = x + n->w / 2;
            MoveToEx(hdc, x + 2, top_y + 2, NULL);
            LineTo(hdc, cx - 1, top_y);
            LineTo(hdc, cx + 1, top_y + 2);
            LineTo(hdc, x + n->w - 2, top_y);
        } else if (n->accent_kind == 5) {
            int cx = x + n->w / 2;
            SetPixel(hdc, cx, top_y + 1, col);
            SetPixel(hdc, cx + 1, top_y + 1, col);
            SetPixel(hdc, cx, top_y + 2, col);
            SetPixel(hdc, cx + 1, top_y + 2, col);
        }
        SelectObject(hdc, op);
        DeleteObject(pen);
        if (n->a >= 0) draw_node(hdc, pool, n->a, x + 1, base_y, disp, col);
        break;
    }
    case MN_DELIM: {
        int dw = n->font_px * 35 / 100 + 2;
        int cx = x;
        int top = base_y - n->asc + 1;
        int bot = base_y + n->desc - 1;
        if (n->ldelim != L'.') {
            draw_tall_delim(hdc, n->ldelim, cx, top, bot, dw, col);
            cx += dw;
        }
        if (n->a >= 0) {
            draw_node(hdc, pool, n->a, cx, base_y, disp, col);
            cx += pool->nodes[n->a].w;
        }
        if (n->rdelim != L'.') {
            draw_tall_delim(hdc, n->rdelim, cx, top, bot, dw, col);
        }
        break;
    }
    case MN_MATRIX: {
        int r, c, col_w[16] = { 0 }, row_a[16] = { 0 }, row_d[16] = { 0 };
        int cpx = disp ? (n->font_px * 90 / 100) : (n->font_px * 80 / 100);
        int dw = n->font_px * 40 / 100 + 2;
        int rows = n->rows < 16 ? n->rows : 16;
        int cols = n->cols < 16 ? n->cols : 16;
        int top = base_y - n->asc;
        int bot = base_y + n->desc;
        int cur_y = top + 2;
        int start_x = x + 4 + (n->ldelim != L'.' ? dw : 0);

        for (r = 0; r < rows; r++) {
            row_a[r] = cpx * 7 / 10;
            row_d[r] = cpx * 3 / 10;
            for (c = 0; c < cols; c++) {
                int idx = r * n->cols + c;
                if (idx < n->kid_cnt && n->kids[idx] >= 0) {
                    const MathNode *cn = &pool->nodes[n->kids[idx]];
                    if (cn->w > col_w[c]) col_w[c] = cn->w;
                    if (cn->asc > row_a[r]) row_a[r] = cn->asc;
                    if (cn->desc > row_d[r]) row_d[r] = cn->desc;
                }
            }
        }
        if (n->ldelim != L'.') draw_tall_delim(hdc, n->ldelim, x, top, bot, dw, col);
        for (r = 0; r < rows; r++) {
            int cx = start_x;
            int ry = cur_y + row_a[r];
            for (c = 0; c < cols; c++) {
                int idx = r * n->cols + c;
                if (idx < n->kid_cnt && n->kids[idx] >= 0) {
                    const MathNode *cn = &pool->nodes[n->kids[idx]];
                    int off = (n->ldelim == L'{' && n->rdelim == L'.') ? 0 : ((col_w[c] - cn->w) / 2);
                    draw_node(hdc, pool, n->kids[idx], cx + off, ry, 0, col);
                }
                cx += col_w[c] + 10;
            }
            cur_y += row_a[r] + row_d[r] + 4;
        }
        if (n->rdelim != L'.') draw_tall_delim(hdc, n->rdelim, x + n->w - dw, top, bot, dw, col);
        break;
    }
    }
}

static MathBox math_run(HDC hdc, const wchar_t *tex, int len, int x, int baseline_y,
                        int base_px, int display_mode, COLORREF color, int do_draw)
{
    MathBox out = { 0, base_px * 7 / 10, base_px * 3 / 10 };
    MathPool *pool;
    MathParser parser;
    int root;

    if (!tex || len <= 0) return out;
    pool = (MathPool *)malloc(sizeof(MathPool));
    if (!pool) return out;
    pool->count = 0;

    parser.s = tex;
    parser.end = tex + len;
    parser.pool = pool;
    root = parse_seq(&parser, NULL, 0, 0);
    if (root >= 0) {
        measure_node(hdc, pool, root, base_px, display_mode);
        out.width   = pool->nodes[root].w;
        out.ascent  = pool->nodes[root].asc;
        out.descent = pool->nodes[root].desc;
        if (do_draw) {
            int old_bk = SetBkMode(hdc, TRANSPARENT);
            draw_node(hdc, pool, root, x, baseline_y, display_mode, color);
            SetBkMode(hdc, old_bk);
        }
    }
    free(pool);
    return out;
}

MathBox math_measure(HDC hdc, const wchar_t *tex, int len, int base_px, int display_mode)
{
    return math_run(hdc, tex, len, 0, 0, base_px, display_mode, 0, 0);
}

MathBox math_draw(HDC hdc, const wchar_t *tex, int len, int x, int baseline_y,
                  int base_px, int display_mode, COLORREF color)
{
    return math_run(hdc, tex, len, x, baseline_y, base_px, display_mode, color, 1);
}
