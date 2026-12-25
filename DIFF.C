/* FDiff: reading, comparing and changing two texts.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "DIFF.H"
#include <easy.h>
#include <folder.h>
#include <tos.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

TEXT side[2];
PART *parts;
long nparts, ndiffs;
int ignore;
char why[200];
static long parts_room;

int complain(const char *text, const char *about)
{
    char b[130];
    sprintf(b, "%.120s", about ? about : "");
    sprintf(why, text, b);
    return 0;
}

/* ---- texts ---- */

void text_free(TEXT *t)
{
    while (t->n)
    {
        free(t->line[--t->n]);
    }
    free(t->line);
    memset(t, 0, sizeof *t);
}

static int add_line(TEXT *t, const char *s, long n)
{
    char *p;
    if (t->n == t->room)
    {
        long room = t->room * 3 / 2 + 200;
        char **q = realloc(t->line, room * sizeof *q);
        if (!q)
        {
            return complain("There is not enough memory.", NULL);
        }
        t->line = q;
        t->room = room;
    }
    p = malloc(n + 1);
    if (!p)
    {
        return complain("There is not enough memory.", NULL);
    }
    memcpy(p, s, n);
    p[n] = 0;
    t->line[t->n++] = p;
    return 1;
}

/* 16 numbers and letters in a line */
static int as_numbers(TEXT *t, const unsigned char *s, long size)
{
    char b[90];
    long i;
    int k;
    for (i = 0; i < size; i += 16)
    {
        int n = sprintf(b, "%06lx  ", i);
        for (k = 0; k < 16; k++)
        {
            n += i + k < size ? sprintf(b + n, "%02x%s", s[i + k], k & 1 ? " " : "") : sprintf(b + n, "  %s", k & 1 ? " " : "");
        }
        b[n++] = ' ';
        for (k = 0; k < 16 && i + k < size; k++)
        {
            b[n++] = s[i + k] >= 32 && s[i + k] < 127 ? s[i + k] : '.';
        }
        if (!add_line(t, b, n))
        {
            return 0;
        }
    }
    return 1;
}

int text_from(TEXT *t, const char *s, long size, const char *name)
{
    TEXT q;
    const char *p = s, *end = s + size;
    int ok = 1;
    memset(&q, 0, sizeof q);
    sprintf(q.path, "%.249s", name);
    q.binary = size && memchr(s, 0, size) != NULL;
    if (q.binary)
    {
        ok = as_numbers(&q, (const unsigned char *)s, size);
    }
    else
    {
        while (ok && p < end)
        {
            const char *e = memchr(p, '\n', end - p);
            long n = e ? e - p : end - p;
            q.open = !e;
            if (n && p[n - 1] == '\r')
            {
                n--;
                q.crlf = 1;
            }
            ok = add_line(&q, p, n);
            p = e ? e + 1 : end;
        }
        if (!size)
        {
            q.crlf = 1;
        }
    }
    if (!ok)
    {
        text_free(&q);
        return 0;
    }
    text_free(t);
    *t = q;
    return 1;
}

int text_as_numbers(TEXT *t, const char *s, long size)
{
    TEXT q;
    memset(&q, 0, sizeof q);
    strcpy(q.path, t->path);
    q.binary = 1;
    if (!as_numbers(&q, (const unsigned char *)s, size))
    {
        text_free(&q);
        return 0;
    }
    text_free(t);
    *t = q;
    return 1;
}

int text_load(TEXT *t, const char *path)
{
    long size;
    char *s = file_read(path, &size), p[250];
    int ok;
    if (!s)
    {
        return complain("%s can't be read, or there is not enough memory.", path);
    }
    sprintf(p, "%.249s", path);                 /* it may be the text's own */
    ok = text_from(t, s, size, p);
    free(s);
    return ok;
}

int text_save(TEXT *t)
{
    long i, size = 0, n = 0;
    char *b;
    int ok;
    if (t->binary)
    {
        return complain("%s is no text, and can't be changed here.", file_name(t->path));
    }
    for (i = 0; i < t->n; i++)
    {
        size += strlen(t->line[i]) + 2;
    }
    b = malloc(size + 1);
    if (!b)
    {
        return complain("There is not enough memory.", NULL);
    }
    for (i = 0; i < t->n; i++)
    {
        strcpy(b + n, t->line[i]);
        n += strlen(t->line[i]);
        if (i < t->n - 1 || !t->open)
        {
            if (t->crlf)
            {
                b[n++] = '\r';
            }
            b[n++] = '\n';
        }
    }
    ok = file_write(t->path, b, n);
    free(b);
    if (!ok)
    {
        return complain("%s can't be written.", t->path);
    }
    t->changed = 0;
    return 1;
}

/* ---- comparing. Each line gets a number, the same one if they are equal; then the shortest way from one row of numbers to the other is looked for,
 * from both ends at once (E. Myers, 1986) ---- */

static const char *letter(const char *s, int *c)        /* the next one that counts */
{
    if (ignore & D_SPACES)
    {
        while (*s == ' ' || *s == '\t')
        {
            s++;
        }
    }
    *c = ignore & D_CASE ? toupper((unsigned char)*s) : (unsigned char)*s;
    return *s ? s + 1 : s;
}

int line_same(const char *a, const char *b)
{
    int c, d;
    if (!ignore)
    {
        return !strcmp(a, b);
    }
    do
    {
        a = letter(a, &c);
        b = letter(b, &d);
    }
    while (c == d && c);
    return c == d;
}

static unsigned long hash(const char *s)
{
    unsigned long h = 5381;
    int c;
    for (;;)
    {
        s = letter(s, &c);
        if (!c)
        {
            return h;
        }
        h = (h << 5) + h + c;
    }
}

typedef struct CLASS                            /* lines that are equal */
{
    unsigned long h;
    const char *s;
    long next;
    short open;                                 /* the last line, without an end */
} CLASS;

static long *num[2];
static char *gone[2];                           /* 1: this line has no other one */
static long *way[2], middle;

static int number_lines(void)
{
    long total = side[0].n + side[1].n, buckets = 64, nc = 0, i, k;
    long *head;
    CLASS *c;
    int s;
    while (buckets < total)
    {
        buckets *= 2;
    }
    head = malloc(buckets * sizeof *head);
    c = malloc((total + 1) * sizeof *c);
    if (!head || !c)
    {
        free(head);
        free(c);
        return 0;
    }
    for (i = 0; i < buckets; i++)
    {
        head[i] = -1;
    }
    for (s = 0; s < 2; s++)
    {
        for (i = 0; i < side[s].n; i++)
        {
            const char *l = side[s].line[i];
            unsigned long h = hash(l);
            int open = side[s].open && i == side[s].n - 1 && !(ignore & D_SPACES);
            for (k = head[h & buckets - 1]; k >= 0 && !(c[k].h == h && c[k].open == open && line_same(c[k].s, l)); k = c[k].next)
            {
            }
            if (k < 0)
            {
                k = nc++;
                c[k].h = h;
                c[k].s = l;
                c[k].open = open;
                c[k].next = head[h & buckets - 1];
                head[h & buckets - 1] = k;
            }
            num[s][i] = k;
        }
    }
    free(head);
    free(c);
    return 1;
}

/* a place through which a short way from (a0, b0) to (a1, b1) goes */
static void split(long a0, long a1, long b0, long b1, long *x, long *y)
{
    const long *A = num[0], *B = num[1];
    long *f = way[0] + middle, *r = way[1] + middle;
    long up = a0 - b0, down = a1 - b1, delta = up - down, d, k;
    int odd = (int)(delta & 1);
    f[up] = a0;
    r[down] = a1;
    for (d = 1;; d++)
    {
        long best = -1, bk = 0;
        for (k = up - d; k <= up + d; k += 2)
        {
            long i, j;
            if (k < a0 - b1 - 1 || k > a1 - b0 + 1)
            {
                continue;
            }
            if (k == up - d || (k != up + d && f[k - 1] < f[k + 1]))
            {
                i = f[k + 1];
            }
            else
            {
                i = f[k - 1] + 1;
            }
            j = i - k;
            while (i < a1 && j < b1 && j >= b0 && A[i] == B[j])
            {
                i++;
                j++;
            }
            f[k] = i;
            if (odd && k >= down - (d - 1) && k <= down + d - 1 && r[k] <= i && i <= a1 && j <= b1 && j >= b0)
            {
                *x = i;
                *y = j;
                return;
            }
            if (i <= a1 && j <= b1 && j >= b0 && i + j > best)
            {
                best = i + j;
                bk = k;
            }
        }
        for (k = down - d; k <= down + d; k += 2)
        {
            long i, j;
            if (k < a0 - b1 - 1 || k > a1 - b0 + 1)
            {
                continue;
            }
            if (k == down + d || (k != down - d && r[k - 1] < r[k + 1]))
            {
                i = r[k - 1];
            }
            else
            {
                i = r[k + 1] - 1;
            }
            j = i - k;
            while (i > a0 && j > b0 && j <= b1 && A[i - 1] == B[j - 1])
            {
                i--;
                j--;
            }
            r[k] = i;
            if (!odd && k >= up - d && k <= up + d && f[k] >= i && i >= a0 && j >= b0 && j <= b1)
            {
                *x = i;
                *y = j;
                return;
            }
        }
        if (d >= 300 && best > a0 + b0)         /* two texts with little in common: a good way will do */
        {
            *x = f[bk];
            *y = f[bk] - bk;
            return;
        }
    }
}

static void find(long a0, long a1, long b0, long b1)
{
    const long *A = num[0], *B = num[1];
    for (;;)
    {
        long x, y;
        while (a0 < a1 && b0 < b1 && A[a0] == B[b0])
        {
            a0++;
            b0++;
        }
        while (a0 < a1 && b0 < b1 && A[a1 - 1] == B[b1 - 1])
        {
            a1--;
            b1--;
        }
        if (a0 == a1 || b0 == b1)
        {
            memset(gone[0] + a0, 1, a1 - a0);
            memset(gone[1] + b0, 1, b1 - b0);
            return;
        }
        split(a0, a1, b0, b1, &x, &y);
        if ((x == a0 && y == b0) || (x == a1 && y == b1))       /* nothing in common */
        {
            memset(gone[0] + a0, 1, a1 - a0);
            memset(gone[1] + b0, 1, b1 - b0);
            return;
        }
        find(a0, x, b0, y);
        a0 = x;
        b0 = y;
    }
}

static int is_empty(const char *s)
{
    return !s[strspn(s, " \t")];
}

static int add_part(long a0, long a1, long b0, long b1, int same)
{
    PART *p;
    if (nparts && parts[nparts - 1].same && same)
    {
        parts[nparts - 1].a1 = a1;
        parts[nparts - 1].b1 = b1;
        return 1;
    }
    if (nparts == parts_room)
    {
        long room = parts_room * 3 / 2 + 50;
        p = realloc(parts, room * sizeof *p);
        if (!p)
        {
            return 0;
        }
        parts = p;
        parts_room = room;
    }
    p = &parts[nparts++];
    p->a0 = a0;
    p->a1 = a1;
    p->b0 = b0;
    p->b1 = b1;
    p->same = same;
    ndiffs += !same;
    return 1;
}

int compare(void)
{
    long n = side[0].n, m = side[1].n, i, j, size = 2 * (n + m) + 8;
    int ok;
    nparts = ndiffs = 0;
    num[0] = malloc((n + 1) * sizeof(long));
    num[1] = malloc((m + 1) * sizeof(long));
    gone[0] = calloc(n + 1, 1);
    gone[1] = calloc(m + 1, 1);
    way[0] = malloc(size * sizeof(long));
    way[1] = malloc(size * sizeof(long));
    middle = m + 3;
    ok = num[0] && num[1] && gone[0] && gone[1] && way[0] && way[1] && number_lines();
    if (ok)
    {
        find(0, n, 0, m);
        for (i = j = 0; ok && (i < n || j < m);)
        {
            long a = i, b = j, k;
            while (i < n && j < m && !gone[0][i] && !gone[1][j])
            {
                i++;
                j++;
            }
            if (i > a)
            {
                ok = add_part(a, i, b, j, 1);
            }
            a = i;
            b = j;
            while (i < n && gone[0][i])
            {
                i++;
            }
            while (j < m && gone[1][j])
            {
                j++;
            }
            if (i > a || j > b)
            {
                int same = 0;
                if (ignore & D_EMPTY)
                {
                    same = 1;
                    for (k = a; k < i && same; k++)
                    {
                        same = is_empty(side[0].line[k]);
                    }
                    for (k = b; k < j && same; k++)
                    {
                        same = is_empty(side[1].line[k]);
                    }
                }
                ok = add_part(a, i, b, j, same ? 2 : 0);
            }
        }
    }
    for (i = 0; i < 2; i++)
    {
        free(num[i]);
        free(gone[i]);
        free(way[i]);
        num[i] = NULL;
        gone[i] = NULL;
        way[i] = NULL;
    }
    if (!ok)
    {
        nparts = ndiffs = 0;
        return complain("There is not enough memory to compare them.", NULL);
    }
    return 1;
}

long part_diff(long n)
{
    long i;
    for (i = 0; i < nparts; i++)
    {
        if (!parts[i].same && !n--)
        {
            return i;
        }
    }
    return -1;
}

/* ---- taking a difference over ---- */

typedef struct UNDO
{
    struct UNDO *next;
    int to;
    long at, now, n;                            /* there are now so many lines at this place, where n were before */
    short open, changed;
    char *line[1];
} UNDO;
static UNDO *undos;
long undone;

/* takes away lines at a place, and puts others there. The old ones go into old, if it is not NULL */
static int replace(TEXT *t, long at, long away, char **put, long n, char **old)
{
    long i;
    if (t->n - away + n > t->room)
    {
        long room = t->n + n + 200;
        char **q = realloc(t->line, room * sizeof *q);
        if (!q)
        {
            return 0;
        }
        t->line = q;
        t->room = room;
    }
    for (i = 0; i < away; i++)
    {
        if (old)
        {
            old[i] = t->line[at + i];
        }
        else
        {
            free(t->line[at + i]);
        }
    }
    memmove(t->line + at + n, t->line + at + away, (t->n - at - away) * sizeof(char *));
    memcpy(t->line + at, put, n * sizeof(char *));
    t->n += n - away;
    return 1;
}

int part_copy(long k, int to)
{
    PART p;
    TEXT *t = &side[to], *f = &side[!to];
    long from, n, at, away, i;
    char **put;
    UNDO *u;
    if (k < 0 || k >= nparts || parts[k].same == 1)
    {
        return complain("There is no difference here.", NULL);
    }
    if (t->binary || f->binary)
    {
        return complain("These are no texts. They can only be compared.", NULL);
    }
    p = parts[k];
    from = to ? p.a0 : p.b0;
    n = (to ? p.a1 : p.b1) - from;
    at = to ? p.b0 : p.a0;
    away = (to ? p.b1 : p.a1) - at;
    put = calloc(n + 1, sizeof *put);
    u = malloc(sizeof(UNDO) + away * sizeof(char *));
    for (i = 0; put && u && i < n; i++)
    {
        put[i] = strdup(f->line[from + i]);
        if (!put[i])
        {
            break;
        }
    }
    if (!put || !u || i < n || !replace(t, at, away, put, n, u->line))
    {
        while (put && i-- > 0)
        {
            free(put[i]);
        }
        free(put);
        free(u);
        return complain("There is not enough memory.", NULL);
    }
    free(put);
    u->next = undos;
    u->to = to;
    u->at = at;
    u->now = n;
    u->n = away;
    u->open = t->open;
    u->changed = t->changed;
    undos = u;
    if (at + n == t->n && from + n == f->n)     /* the end of the text goes with it */
    {
        t->open = f->open;
    }
    t->changed = 1;
    return compare();
}

int undo_there(void)
{
    return undos != NULL;
}

int undo_copy(void)
{
    UNDO *u = undos;
    long k;
    int i;
    if (!u || !replace(&side[u->to], u->at, u->now, u->line, u->n, NULL))
    {
        return complain("There is nothing to undo.", NULL);
    }
    side[u->to].open = u->open;
    side[u->to].changed = u->changed;
    undos = u->next;
    i = compare();
    undone = 0;
    for (k = 0; k < nparts && !(!parts[k].same && (u->to ? parts[k].b1 : parts[k].a1) >= u->at); k++)
    {
        undone += !parts[k].same;
    }
    free(u);
    return i;
}

void undo_clear(void)
{
    while (undos)
    {
        UNDO *u = undos->next;
        while (undos->n)
        {
            free(undos->line[--undos->n]);
        }
        free(undos);
        undos = u;
    }
}

/* ---- a patch ---- */

typedef struct OUT
{
    char *b;
    long n, room;
    int bad;
} OUT;

static void put(OUT *o, const char *a, const char *s, const char *e)
{
    long n = strlen(a) + strlen(s) + strlen(e);
    if (o->bad)
    {
        return;
    }
    if (o->n + n + 1 > o->room)
    {
        long room = (o->n + n) * 3 / 2 + 2000;
        char *q = realloc(o->b, room);
        if (!q)
        {
            o->bad = 1;
            return;
        }
        o->b = q;
        o->room = room;
    }
    o->n += sprintf(o->b + o->n, "%s", a);
    strcpy(o->b + o->n, s);
    o->n += strlen(s);
    strcpy(o->b + o->n, e);
    o->n += strlen(e);
}

static void put_line(OUT *o, const char *sign, int s, long i)
{
    put(o, sign, side[s].line[i], "\r\n");
    if (i == side[s].n - 1 && side[s].open)
    {
        put(o, "\\ No newline at end of file", "", "\r\n");
    }
}

char *patch_make(int around, long *size)
{
    OUT o;
    char b[80], p[260];
    long k = 0, i;
    int s;
    memset(&o, 0, sizeof o);
    for (s = 0; s < 2; s++)                     /* with / as patch wants them, and without a drive */
    {
        char *q;
        strcpy(p, side[s].path[1] == ':' ? side[s].path + 3 : side[s].path);
        for (q = p; *q; q++)
        {
            *q = *q == '\\' ? '/' : *q;
        }
        put(&o, s ? "+++ " : "--- ", p, "\r\n");
    }
    while (k < nparts)
    {
        long first, last, a0, a1, b0, b1;
        while (k < nparts && parts[k].same == 1)
        {
            k++;
        }
        if (k == nparts)
        {
            break;
        }
        first = last = k;                       /* differences that are near each other go together */
        while (last + 2 < nparts && parts[last + 1].same == 1 && parts[last + 1].a1 - parts[last + 1].a0 <= 2 * around)
        {
            last += 2;
        }
        while (last + 1 < nparts && parts[last + 1].same != 1)
        {
            last++;
        }
        a0 = parts[first].a0 - around;
        b0 = parts[first].b0 - around;
        i = a0 < b0 ? a0 : b0;
        if (i < 0)
        {
            a0 -= i;
            b0 -= i;
        }
        a1 = parts[last].a1 + around;
        b1 = parts[last].b1 + around;
        i = a1 - side[0].n > b1 - side[1].n ? a1 - side[0].n : b1 - side[1].n;
        if (i > 0)
        {
            a1 -= i;
            b1 -= i;
        }
        sprintf(b, "@@ -%ld,%ld +%ld,%ld @@", a1 > a0 ? a0 + 1 : a0, a1 - a0, b1 > b0 ? b0 + 1 : b0, b1 - b0);
        put(&o, b, "", "\r\n");
        for (i = a0; i < parts[first].a0; i++)
        {
            put_line(&o, " ", 0, i);
        }
        for (k = first; k <= last; k++)
        {
            for (i = parts[k].a0; i < parts[k].a1; i++)
            {
                put_line(&o, parts[k].same == 1 ? " " : "-", 0, i);
            }
            for (i = parts[k].b0; i < parts[k].b1 && parts[k].same != 1; i++)
            {
                put_line(&o, "+", 1, i);
            }
        }
        for (i = parts[last].a1; i < a1; i++)
        {
            put_line(&o, " ", 0, i);
        }
    }
    if (o.bad)
    {
        free(o.b);
        complain("There is not enough memory.", NULL);
        return NULL;
    }
    *size = o.n;
    return o.b;
}

/* ---- whole files, letter by letter ---- */

int files_same(const char *a, const char *b)
{
    static char x[4096], y[4096];
    int f = (int)Fopen(a, 0), g = (int)Fopen(b, 0), r = f < 0 || g < 0 ? -1 : 1;
    while (r == 1)
    {
        long n = Fread(f, sizeof x, x), m = Fread(g, sizeof y, y);
        if (n < 0 || m < 0)
        {
            r = -1;
        }
        else if (n != m || memcmp(x, y, n))
        {
            r = 0;
        }
        else if (!n)
        {
            break;
        }
    }
    if (f >= 0)
    {
        Fclose(f);
    }
    if (g >= 0)
    {
        Fclose(g);
    }
    return r;
}
