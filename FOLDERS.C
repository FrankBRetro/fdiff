/* FDiff: two folders, with all that is in them.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDIFF.H"

BOTH *both;
long nboth;
char folder[2][250];
static long room;
static int only = 1;

static void forget(void)
{
    while (nboth)
    {
        free(both[--nboth].name);
    }
}

static int by_name(const void *a, const void *b)
{
    return stricmp(((const BOTH *)a)->name, ((const BOTH *)b)->name);
}

/* the files of one side: from is where the names begin in the path */
static int read_side(int s, char *path, int from, long sorted)
{
    FILEINFO *f;
    int len = strlen(path), n, i, ok = 1;
    if (len > 120 || !app_poll())
    {
        return 1;
    }
    strcpy(path + len, "*.*");
    n = folder_read(path, &f);
    path[len] = 0;
    if (n < 0)
    {
        return len > from || complain("%s can't be read.", path);
    }
    for (i = 0; i < n && ok; i++)
    {
        BOTH *b, k;
        if (!strcmp(f[i].name, ".") || !strcmp(f[i].name, ".."))
        {
            continue;
        }
        strcpy(path + len, f[i].name);
        if (f[i].folder)
        {
            strcat(path, "\\");
            ok = read_side(s, path, from, sorted);
            continue;
        }
        k.name = path + from;
        b = sorted ? bsearch(&k, both, sorted, sizeof *both, by_name) : NULL;
        if (!b)
        {
            if (nboth == room)
            {
                b = realloc(both, (room * 3 / 2 + 100) * sizeof *both);
                if (!b)
                {
                    ok = complain("There is not enough memory.", NULL);
                    break;
                }
                both = b;
                room = room * 3 / 2 + 100;
            }
            b = &both[nboth];
            b->name = strdup(path + from);
            if (!b->name)
            {
                ok = complain("There is not enough memory.", NULL);
                break;
            }
            nboth++;
            b->size[0] = b->size[1] = -1;
            b->same = 0;
        }
        b->size[s] = f[i].size;
        b->date[s] = f[i].date;
        b->time[s] = f[i].time;
    }
    path[len] = 0;
    free(f);
    return ok;
}

static char *path_of(long i, int s, char *b)
{
    sprintf(b, "%s%s", folder[s], both[i].name);
    return b;
}

int folders_read(const char *a, const char *b)
{
    char p[500], q[500];
    long i;
    int s, ok = 1;
    forget();
    for (s = 0; s < 2; s++)
    {
        sprintf(p, "%.240s", s ? b : a);
        if (*p && !file_is_folder(p))           /* the file selector puts a name behind it */
        {
            *(char *)file_name(p) = 0;
        }
        if (*p && p[strlen(p) - 1] != '\\')
        {
            strcat(p, "\\");
        }
        strcpy(s ? q : folder[0], p);           /* b may be the old folder[0], after a swap */
    }
    strcpy(folder[1], q);
    graf_mouse(BUSYBEE, NULL);
    for (s = 0; s < 2 && ok; s++)
    {
        strcpy(p, folder[s]);
        ok = read_side(s, p, strlen(p), s ? nboth : 0);
        qsort(both, nboth, sizeof *both, by_name);
    }
    for (i = 0; i < nboth && ok; i++)           /* the same size: then one has to look */
    {
        BOTH *t = &both[i];
        if (t->size[0] >= 0 && t->size[0] == t->size[1])
        {
            t->same = files_same(path_of(i, 0, p), path_of(i, 1, q));
            if (!app_poll())
            {
                break;
            }
        }
    }
    graf_mouse(ARROW, NULL);
    return ok;
}

static void words(const BOTH *b, int s, char *t)
{
    FILEINFO f;
    char d[14];
    if (b->size[s] < 0)
    {
        *t = 0;
        return;
    }
    memset(&f, 0, sizeof f);
    f.date = b->date[s];
    f.time = b->time[s];
    sprintf(t, "%ld, %s", b->size[s], file_date(&f, d));
}

static const char *is(const BOTH *b)
{
    if (b->size[0] < 0)
    {
        return "only >";
    }
    if (b->size[1] < 0)
    {
        return "< only";
    }
    if (b->same)
    {
        return b->same < 0 ? "?" : "=";
    }
    return b->date[0] < b->date[1] || (b->date[0] == b->date[1] && b->time[0] < b->time[1]) ? "newer >" : b->date[0] == b->date[1] && b->time[0] == b->time[1] ? "other" : "< newer";
}

static void fill(void)
{
    char b[400], l[40], r[40];
    long i, other = 0;
    int s;
    table_clear(&folders_list);
    for (i = 0; i < nboth; i++)
    {
        const BOTH *t = &both[i];
        other += t->same != 1;
        if (only && t->same == 1)
        {
            continue;
        }
        words(t, 0, l);
        words(t, 1, r);
        sprintf(b, "%.200s\t%s\t%s\t%s", t->name, l, is(t), r);
        if (table_add(&folders_list, b, t->same == 1 ? BLACK : t->size[0] < 0 ? DARK_GREEN : t->size[1] < 0 ? RED : BLUE, i) < 0)
        {
            break;
        }
    }
    ctl_redraw(&folders_list);
    for (s = 0; s < 2; s++)
    {
        int n = strlen(folder[s]);
        ctl_set_text(s ? &folders_right : &folders_left, folder[s] + (n > 34 ? n - 34 : 0));
    }
    sprintf(b, other ? "%ld files, and %ld of them are different." : "%ld files, all the same.", nboth, other);
    ctl_set_text(&folders_line, b);
}

void folders_show(void)
{
    ctl_set(&folders_bar, -1);
    toolbar_press(&folders_bar, 8, only);
    fill();
    form_show(&frm_folders);
}

int folders_copy(long i, int to)
{
    char p[500], q[500], *c;
    BOTH *b = &both[i];
    if (b->size[!to] < 0)
    {
        return complain("%s is not there to be copied.", b->name);
    }
    path_of(i, !to, p);
    path_of(i, to, q);
    for (c = q + strlen(folder[to]); (c = strchr(c, '\\')) != NULL; c++)      /* folders on the way */
    {
        *c = 0;
        if (!file_is_folder(q))
        {
            folder_make(q);
        }
        *c = '\\';
    }
    if (!file_copy(p, q))
    {
        return complain("%s can't be copied.", b->name);
    }
    b->size[to] = b->size[!to];
    b->date[to] = b->date[!to];
    b->time[to] = b->time[!to];
    b->same = 1;
    return 1;
}

void on_folders_open(FORM *f, CONTROL *c)
{
    char p[500], q[500];
    long row = ctl_value(&folders_list), i;
    (void)f;
    (void)c;
    if (row < 0)
    {
        return;
    }
    i = table_tag(&folders_list, (int)row);
    if (both[i].size[0] < 0 || both[i].size[1] < 0)
    {
        ctl_set_text(&folders_line, "It is only in one of them: there is nothing to compare.");
        return;
    }
    if (!leave())
    {
        return;
    }
    if (!open_two(path_of(i, 0, p), path_of(i, 1, q)))
    {
        app_say(why);
        return;
    }
    form_show(&frm_main);
}

/* all that are picked */
static void copy(int to)
{
    char b[140];
    int r;
    long n = 0, there = 0;
    for (r = table_picked(&folders_list, -1); r >= 0; r = table_picked(&folders_list, r))
    {
        n++;
        there += both[table_tag(&folders_list, r)].size[to] >= 0;
    }
    if (!n)
    {
        ctl_set_text(&folders_line, "Choose files first. Shift chooses several.");
        return;
    }
    sprintf(b, "Replace %ld %s on the %s side?", there, there == 1 ? "file" : "files", to ? "right" : "left");
    if (there && !app_yes(b))
    {
        return;
    }
    for (r = table_picked(&folders_list, -1); r >= 0; r = table_picked(&folders_list, r))
    {
        if (!folders_copy(table_tag(&folders_list, r), to))
        {
            app_say(why);
            break;
        }
    }
    share_changed(folder[to]);
    fill();
}

void on_folders_bar(FORM *f, CONTROL *c)
{
    int i = (int)ctl_value(c);
    char a[250], b[250];
    if (i == 0)
    {
        on_folders_open(f, c);
    }
    else if (i == 2 || i == 3)
    {
        copy(i == 3);
    }
    else if (i == 5 || i == 6)
    {
        strcpy(a, folder[i == 5]);
        strcpy(b, folder[i != 5]);
        if (!folders_read(a, b))
        {
            app_say(why);
        }
        fill();
    }
    else if (i == 8)
    {
        only = toolbar_down(c, 8);
        fill();
    }
}
