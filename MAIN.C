/* FDiff: the window with the two texts.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDIFF.H"

typedef struct LINE                             /* of the grid: a line of each text, -1: none */
{
    long l, r;
    long part;
} LINE;
static LINE *view;
static long nview;
static int only;
enum { AROUND = 3 };

/* ---- the lines side by side ---- */

static int add_view(long l, long r, long part)
{
    static long room;
    if (!view)
    {
        room = 0;
    }
    if (nview == room)
    {
        LINE *q = realloc(view, (room * 3 / 2 + 200) * sizeof *q);
        if (!q)
        {
            return 0;
        }
        view = q;
        room = room * 3 / 2 + 200;
    }
    view[nview].l = l;
    view[nview].r = r;
    view[nview++].part = part;
    return 1;
}

static void make_view(void)
{
    long k, i;
    nview = 0;
    for (k = 0; k < nparts; k++)
    {
        const PART *p = &parts[k];
        long n = p->a1 - p->a0, m = p->b1 - p->b0, most = n > m ? n : m;
        for (i = 0; i < most; i++)
        {
            if (only && p->same && most > 2 * AROUND + 1 && i >= (k ? AROUND : 0) && i < most - (k < nparts - 1 ? AROUND : 0))
            {
                if (i == (k ? AROUND : 0))
                {
                    add_view(-1, -1, -1 - k);   /* a line that stands for those that are left out */
                }
                continue;
            }
            if (!add_view(i < n ? p->a0 + i : -1, i < m ? p->b0 + i : -1, k))
            {
                app_say("There is not enough memory to show all lines.");
                return;
            }
        }
    }
}

static void expand(char *b, const char *s)      /* tabs, and what has no letter */
{
    int n = 0;
    for (; *s && n < GRID_TEXT - 9; s++)
    {
        if (*s == '\t')
        {
            do
            {
                b[n++] = ' ';
            }
            while (n & 7 && n < GRID_TEXT - 2);
        }
        else
        {
            b[n++] = *s & 0xe0 ? *s : '.';
        }
    }
    b[n] = 0;
}

static void get_cell(CONTROL *c, int row, int col, GRIDCELL *g)
{
    const LINE *v;
    const PART *p;
    long n;
    int s = col > 2;
    (void)c;
    if (row < 0 || col < 0)
    {
        return;
    }
    *g->text = 0;
    if (row >= nview)
    {
        return;
    }
    v = &view[row];
    if (v->part < 0)
    {
        if (col == 1 || col == 4)
        {
            p = &parts[-1 - v->part];
            sprintf(g->text, "... %ld equal lines", p->a1 - p->a0 - 2 * AROUND);
            g->style = LIGHT;
        }
        return;
    }
    p = &parts[v->part];
    n = s ? v->r : v->l;
    if (col == 2)
    {
        strcpy(g->text, p->same == 1 ? "" : v->l < 0 ? ">" : v->r < 0 ? "<" : p->same ? "~" : "|");
        g->align = GRID_CENTRE;
        g->style = BOLD;
    }
    else if (n >= 0)
    {
        if (col == 0 || col == 3)
        {
            sprintf(g->text, "%ld", n + 1);
            g->align = GRID_RIGHT;
            g->color = app_colours >= 16 ? DARK_GREY : BLACK;
        }
        else
        {
            expand(g->text, side[s].line[n]);
        }
    }
    if (!p->same && col != 0 && col != 3)
    {
        if (app_colours >= 16)                  /* yellow: other lines; red: gone; green: new */
        {
            int only_one = p->a0 == p->a1 || p->b0 == p->b1;
            g->paper = n < 0 && col != 2 ? LIGHT_GREY : !only_one ? YELLOW : p->b0 == p->b1 ? RED : GREEN;
            g->color = g->paper == RED ? WHITE : BLACK;
        }
        else
        {
            g->style = BOLD;
        }
    }
}

/* the two lines at the cursor, whole, with what is different in them */
void on_detail(FORM *f, CONTROL *c)
{
    int row, col, s, y = 1, h = draw_text_height();
    char b[2][GRID_TEXT];
    const LINE *v;
    int a = 0, e = 0, n, m;
    (void)f;
    (void)c;
    grid_where(&main_lines, &row, &col);
    if (row < 0 || row >= nview || view[row].part < 0)
    {
        return;
    }
    v = &view[row];
    expand(b[0], v->l < 0 ? "" : side[0].line[v->l]);
    expand(b[1], v->r < 0 ? "" : side[1].line[v->r]);
    n = strlen(b[0]);
    m = strlen(b[1]);
    if (!parts[v->part].same && v->l >= 0 && v->r >= 0)
    {
        while (b[0][a] && b[0][a] == b[1][a])
        {
            a++;
        }
        while (e < n - a && e < m - a && b[0][n - 1 - e] == b[1][m - 1 - e])
        {
            e++;
        }
    }
    else
    {
        a = 1000;
    }
    for (s = 0; s < 2; s++)
    {
        int len = strlen(b[s]), from = a > len ? len : a, to = len - e, x = 4;
        to = to < from ? from : to;
        draw_color(BLACK);
        draw_textn(x, y, b[s], from);
        x += draw_textn_width(b[s], from);
        if (to > from)
        {
            int w = draw_textn_width(b[s] + from, to - from);
            draw_color(app_colours >= 4 ? RED : BLACK);
            draw_box(x, y, w, h);
            draw_color(WHITE);
            draw_textn(x, y, b[s] + from, to - from);
            x += w;
        }
        draw_color(BLACK);
        draw_textn(x, y, b[s] + to, len - to);
        y += h + 1;
    }
}

/* ---- what is shown around it ---- */

long diff_now(void)
{
    int row, col;
    long k, n = 0;
    grid_where(&main_lines, &row, &col);
    if (row < 0 || row >= nview || view[row].part < 0 || parts[view[row].part].same)
    {
        return -1;
    }
    for (k = 0; k < view[row].part; k++)
    {
        n += !parts[k].same;
    }
    return n;
}

static void status(void)
{
    char b[200];
    long now = diff_now(), a = 0, g = 0, k;
    for (k = 0; k < nparts; k++)
    {
        if (!parts[k].same)
        {
            g += parts[k].a1 - parts[k].a0;
            a += parts[k].b1 - parts[k].b0;
        }
    }
    if (!*side[0].path || !*side[1].path)
    {
        strcpy(b, "Open two files, or drop them here: the left one first.");
    }
    else if (!ndiffs)
    {
        strcpy(b, ignore ? "There is no difference that counts." : "Both are the same.");
    }
    else
    {
        sprintf(b, now >= 0 ? "Difference %ld of %ld" : ndiffs == 1 ? "One difference" : "%ld differences", now >= 0 ? now + 1 : ndiffs, ndiffs);
        sprintf(b + strlen(b), ". Lines: %ld are gone, %ld are new%s", g, a, side[0].binary || side[1].binary ? ". These are no texts" : "");
    }
    ctl_set_text(&main_line, b);
    now = now >= 0 && !side[0].binary && !side[1].binary;
    toolbar_enable(&main_bar, 3, ndiffs > 0);
    toolbar_enable(&main_bar, 4, ndiffs > 0);
    toolbar_enable(&main_bar, 6, (int)now);
    toolbar_enable(&main_bar, 7, (int)now);
    toolbar_enable(&main_bar, 8, undo_there());
    toolbar_enable(&main_bar, 9, side[0].changed || side[1].changed);
    menu_enable(&menu_m_left, (int)now);
    menu_enable(&menu_m_right, (int)now);
    menu_enable(&menu_m_all_left, ndiffs > 0);
    menu_enable(&menu_m_all_right, ndiffs > 0);
    menu_enable(&menu_m_undo, undo_there());
    menu_enable(&menu_m_save_left, side[0].changed);
    menu_enable(&menu_m_save_right, side[1].changed);
    menu_enable(&menu_m_copy, ndiffs > 0);
    menu_enable(&menu_m_patch, ndiffs > 0);
    menu_enable(&menu_m_edit_left, *side[0].path && !side[0].binary);
    menu_enable(&menu_m_edit_right, *side[1].path && !side[1].binary);
}

static void heads(void)
{
    char b[270];
    int s;
    for (s = 0; s < 2; s++)
    {
        CONTROL *c = s ? &main_right : &main_left;
        int n = strlen(side[s].path), most = 34;
        sprintf(b, "%s%s%s", side[s].changed ? "* " : "", n > most ? "..." : "", n > most ? side[s].path + n - most : side[s].path);
        ctl_set_text(c, b);
    }
}

void show_all(void)
{
    int row, col;
    grid_where(&main_lines, &row, &col);
    make_view();
    grid_size(&main_lines, nview ? (int)nview : 1, 5);
    grid_goto(&main_lines, row < nview ? row < 0 ? 0 : row : nview ? (int)nview - 1 : 0, 1);
    ctl_redraw(&main_lines);
    ctl_redraw(&main_detail);
    heads();
    status();
}

/* as much for the texts as the window has room for */
void on_main_resize(FORM *f, CONTROL *c)
{
    int room, each;
    (void)c;
    if (!f->wide)
    {
        return;
    }
    room = f->wide / app_cw - 2 * 6 - 3 - 3;
    each = room / 2 < 8 ? 8 : room / 2;
    each = each > 200 ? 200 : each;
    grid_set_width(&main_lines, 1, each);
    grid_set_width(&main_lines, 4, each);
}

void go_to_diff(long n)
{
    long k = part_diff(n), i;
    for (i = 0; k >= 0 && i < nview; i++)
    {
        if (view[i].part == k)
        {
            long m = i + parts[k].a1 - parts[k].a0 + parts[k].b1 - parts[k].b0;
            grid_goto(&main_lines, (int)(m < nview ? m > i + 8 ? i + 8 : m : nview - 1), 1);         /* with some of what follows */
            grid_goto(&main_lines, (int)i, 1);
            ctl_redraw(&main_lines);
            ctl_redraw(&main_detail);
            status();
            return;
        }
    }
}

int open_two(const char *a, const char *b)
{
    char x[250], y[250];
    sprintf(x, "%.249s", a);
    sprintf(y, "%.249s", b);
    graf_mouse(BUSYBEE, NULL);
    if (!text_load(&side[0], x) || !text_load(&side[1], y))
    {
        graf_mouse(ARROW, NULL);
        return 0;
    }
    if (side[0].binary != side[1].binary)       /* both the same way */
    {
        int s = side[0].binary ? 1 : 0;
        long size;
        char *t = file_read(s ? y : x, &size);
        if (t)
        {
            text_as_numbers(&side[s], t, size);
        }
        free(t);
    }
    undo_clear();
    compare();
    graf_mouse(ARROW, NULL);
    show_all();
    if (ndiffs)
    {
        go_to_diff(0);
    }
    else
    {
        grid_goto(&main_lines, 0, 1);
    }
    return 1;
}

/* ---- the user ---- */

void on_line(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    ctl_redraw(&main_detail);
    status();
}

void on_main_key(FORM *f, CONTROL *c)
{
    int k = f->keycode & 255;
    (void)c;
    if (k == ' ' || k == 'n')
    {
        m_next(f, c);
        f->keycode = 0;
    }
    else if (k == 8 || k == 'p')
    {
        m_previous(f, c);
        f->keycode = 0;
    }
}

void on_bar(FORM *f, CONTROL *c)
{
    static const HANDLER does[] = { m_open, m_folders, NULL, m_previous, m_next, NULL, m_left, m_right, m_undo, m_save_all, NULL, m_swap, m_again };
    int i = (int)ctl_value(c);
    if (i >= 0 && i < 13 && does[i])
    {
        does[i](f, c);
    }
}

void m_next(FORM *f, CONTROL *c)
{
    int row, col;
    long i, k, n = 0;
    (void)f;
    (void)c;
    grid_where(&main_lines, &row, &col);
    if (row < 0 || row >= nview)
    {
        return;
    }
    k = view[row].part < 0 ? -1 - view[row].part : view[row].part;
    for (i = 0; i <= k; i++)
    {
        n += !parts[i].same;
    }
    if (n < ndiffs)
    {
        go_to_diff(n);
    }
    else
    {
        ctl_set_text(&main_line, ndiffs ? "That was the last one." : "There is no difference.");
    }
}

void m_previous(FORM *f, CONTROL *c)
{
    int row, col;
    long i, k, n = 0;
    (void)f;
    (void)c;
    grid_where(&main_lines, &row, &col);
    if (row < 0 || row >= nview)
    {
        return;
    }
    k = view[row].part < 0 ? -1 - view[row].part : view[row].part;
    for (i = 0; i < k; i++)
    {
        n += !parts[i].same;
    }
    if (n)
    {
        go_to_diff(n - 1);
    }
    else
    {
        ctl_set_text(&main_line, ndiffs ? "That was the first one." : "There is no difference.");
    }
}

void m_first(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    go_to_diff(0);
}

static void take(int to)
{
    long n = diff_now();
    if (n < 0)
    {
        return;
    }
    if (!part_copy(part_diff(n), to))
    {
        app_say(why);
    }
    show_all();
    if (n < ndiffs)
    {
        go_to_diff(n);                          /* the next one is here now */
    }
}

void m_left(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    take(0);
}

void m_right(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    take(1);
}

int take_all(int to)
{
    int ok = 1;
    long last = -1;
    graf_mouse(BUSYBEE, NULL);
    while (ok && ndiffs && ndiffs != last)
    {
        last = ndiffs;
        ok = part_copy(part_diff(ndiffs - 1), to);              /* from the end: the lines before it keep their places */
    }
    graf_mouse(ARROW, NULL);
    show_all();
    return ok;
}

void m_all_left(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (!take_all(0))
    {
        app_say(why);
    }
}

void m_all_right(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (!take_all(1))
    {
        app_say(why);
    }
}

void m_undo(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (undo_there())
    {
        if (!undo_copy())
        {
            app_say(why);
        }
        show_all();
        go_to_diff(undone < ndiffs ? undone : ndiffs - 1);
    }
}

static int save(int s)
{
    if (side[s].changed && !text_save(&side[s]))
    {
        app_say(why);
        return 0;
    }
    share_changed(side[s].path);
    heads();
    status();
    return 1;
}

void m_save_left(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    save(0);
}

void m_save_right(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    save(1);
}

void m_save_all(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (side[0].changed && !save(0))
    {
        return;
    }
    if (side[1].changed)
    {
        save(1);
    }
}

int leave(void)
{
    int s;
    for (s = 0; s < 2; s++)
    {
        if (side[s].changed)
        {
            char b[180];
            int r;
            sprintf(b, "[2][%.30s|was changed.][Save|Forget|Cancel]", file_name(side[s].path));
            r = app_alert(1, b);
            if (r == 3 || (r == 1 && !save(s)))
            {
                return 0;
            }
        }
    }
    return 1;
}

static void look_again(void)
{
    long n = diff_now();
    if (!compare())
    {
        app_say(why);
    }
    show_all();
    if (n >= 0 && n < ndiffs)
    {
        go_to_diff(n);
    }
}

static void turn(MENUITEM *m, int what)
{
    ignore ^= what;
    menu_check(m, ignore & what);
    set_setting_number("ignore", ignore);
    undo_clear();
    look_again();
}

void m_spaces(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    turn(&menu_m_spaces, D_SPACES);
}

void m_case(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    turn(&menu_m_case, D_CASE);
}

void m_empty(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    turn(&menu_m_empty, D_EMPTY);
}

void m_only(FORM *f, CONTROL *c)
{
    long n = diff_now();
    (void)f;
    (void)c;
    only = !only;
    menu_check(&menu_m_only, only);
    show_all();
    go_to_diff(n < 0 ? 0 : n);
}

void m_swap(FORM *f, CONTROL *c)
{
    TEXT t = side[0];
    (void)f;
    (void)c;
    side[0] = side[1];
    side[1] = t;
    undo_clear();
    look_again();
}

void m_again(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (*side[0].path && *side[1].path && leave() && !open_two(side[0].path, side[1].path))
    {
        app_say(why);
        show_all();
    }
}

void m_open(FORM *f, CONTROL *c)
{
    char a[250], b[250];
    (void)f;
    (void)c;
    if (!leave())
    {
        return;
    }
    strcpy(a, side[0].path);
    if (!file_pick(a, "The left one, which is the older one", "*.*") || !*file_name(a))
    {
        return;
    }
    strcpy(b, *side[1].path ? side[1].path : a);
    if (!file_pick(b, "The right one, which is the newer one", "*.*") || !*file_name(b))
    {
        return;
    }
    if (!open_two(a, b))
    {
        app_say(why);
        show_all();
    }
}

void m_patch(FORM *f, CONTROL *c)
{
    static char p[140] = "CHANGES.DIF";
    long size;
    char *b = patch_make(AROUND, &size);
    (void)f;
    (void)c;
    if (!b)
    {
        app_say(why);
    }
    else if (file_pick(p, "Save the differences as a patch", "*.DIF") && *file_name(p) && (!file_exists(p) || app_yes("This file is there already. Replace it?")))
    {
        if (!file_write(p, b, size))
        {
            app_say("The file can't be written.");
        }
        share_changed(p);
    }
    free(b);
}

void m_copy(FORM *f, CONTROL *c)
{
    long size;
    char *b = patch_make(AROUND, &size);
    (void)f;
    (void)c;
    if (!b || !clip_clear() || !clip_put("TXT", b, size))
    {
        app_say("The clipboard can't be written.");
    }
    free(b);
}

static void edit(int s)
{
    if (save(s) && !share_open("TEXT", side[s].path))
    {
        app_say("TeXT was not found in the folder of programs.");
    }
}

void m_edit_left(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    edit(0);
}

void m_edit_right(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    edit(1);
}

void m_folders(FORM *f, CONTROL *c)
{
    char a[250], b[250];
    (void)f;
    (void)c;
    strcpy(a, folder[0]);
    if (!file_pick(a, "Open the left folder, the older one", "*.*"))
    {
        return;
    }
    strcpy(b, *folder[1] ? folder[1] : a);
    if (!file_pick(b, "Open the right folder, the newer one", "*.*"))
    {
        return;
    }
    if (!folders_read(a, b))
    {
        app_say(why);
    }
    folders_show();
}

void m_quit(FORM *f, CONTROL *c)
{
    (void)f;
    (void)c;
    if (leave())
    {
        app_quit();
    }
}

void on_main_close(FORM *f, CONTROL *c)
{
    m_quit(f, c);
}

/* ---- files from others: the first one goes to the left, the second one to the right ---- */

static char waiting[250];

static void given(const char *path)
{
    char a[250];
    if (!*waiting)
    {
        sprintf(waiting, "%.249s", path);
        sprintf(a, "%.60s is the left one. Now the right one.", file_name(waiting));
        ctl_set_text(&main_line, a);
        return;
    }
    strcpy(a, waiting);
    *waiting = 0;
    if (file_is_folder(a) != file_is_folder(path))
    {
        app_say("One is a folder, and the other one a file.");
        status();
        return;
    }
    if (file_is_folder(a) ? !folders_read(a, path) : !leave() || !open_two(a, path))
    {
        app_say(why);
        return;
    }
    if (file_is_folder(a))
    {
        folders_show();
    }
}

void on_drop(FORM *f, CONTROL *c)
{
    const char *s = drop_text();
    char p[250];
    (void)f;
    (void)c;
    while (*s && *drop_kind() != '.')
    {
        int n = strcspn(s, "\n");
        if (n < 249)
        {
            sprintf(p, "%.*s", n, s);
            given(p);
        }
        s += n;
        s += *s == '\n';
    }
}

void on_folders_drop(FORM *f, CONTROL *c)
{
    on_drop(f, c);
}

void start(void)
{
    ignore = (int)setting_number("ignore", 0);
    menu_check(&menu_m_spaces, ignore & D_SPACES);
    menu_check(&menu_m_case, ignore & D_CASE);
    menu_check(&menu_m_empty, ignore & D_EMPTY);
    if (!setting_text("window main", NULL))
    {
        GRECT r;
        wind_rect(0, WF_WORKXYWH, &r);
        form_place(&frm_main, r.x, r.y, r.w > 800 ? 800 : r.w, r.h > 480 ? 480 : r.h);
    }
    grid_source(&main_lines, get_cell, NULL);
    grid_set_width(&main_lines, -1, 0);
    form_show(&frm_main);
    show_all();
    share_files(given);
    port_open();
}
