/* The port for scripts, "FDIFF". A path with spaces stands in "".
 *   COMPARE left right     shows them; the answer is how many differences there are       SAME left right: 1 or 0, letter by letter
 *   DIFFERENCES            a line each: first line and last line on the left | the same on the right (first > last: none)
 *   GOTO n                 LEFT n | RIGHT n: difference n is taken over to that side; ALL instead of n: all of them      UNDO
 *   PATCH path             as "diff -u" writes it          SAVE [LEFT|RIGHT]
 *   IGNORE [BLANKS] [CAPITALS] [EMPTY]     what does not count; without a word all counts
 *   FOLDERS left right     name|size|size|what, a line for each file that is not the same: what is OTHER, LEFT or RIGHT (only there)
 *   COPY LEFT|RIGHT name   one of these files, to that side
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#include "FDIFF.H"
#include <strex.h>

static char *out;
static long used, room;

static void add(const char *s)
{
    long n = strlen(s);
    if (used + n + 2 > room)
    {
        long more = (room + n) * 3 / 2 + 400;
        char *q = realloc(out, more);
        if (!q)
        {
            return;
        }
        out = q;
        room = more;
    }
    if (used)
    {
        out[used++] = '\n';
    }
    strcpy(out + used, s);
    used += n;
}

static long given(void)
{
    strex_result(out ? out : "");
    free(out);
    out = NULL;
    used = room = 0;
    return STREX_OK;
}

static int is(const char *a, const char *b)
{
    return !stricmp(a, b);
}

static long number(long n)
{
    char b[16];
    sprintf(b, "%ld", n);
    strex_result(b);
    return STREX_OK;
}

static char *next(char **s)
{
    char *p = *s + strspn(*s, " "), *e;
    if (*p == '"')
    {
        e = strchr(++p, '"');
        e = e ? e : p + strlen(p);
    }
    else
    {
        e = p + strcspn(p, " ");
    }
    *s = *e ? e + 1 : e;
    *e = 0;
    *s += strspn(*s, " ");
    return p;
}

static long command(char *cmd, char *arg)
{
    char b[400], *a;
    long i;
    if (is(cmd, "COMPARE") || is(cmd, "SAME") || is(cmd, "FOLDERS"))
    {
        a = next(&arg);
        arg = next(&arg);
        if (!*a || !*arg)
        {
            return strex_fail("Two paths are expected.");
        }
        if (cmd[0] == 'S')
        {
            i = files_same(a, arg);
            return i < 0 ? strex_fail("One of them can't be read.") : number(i);
        }
        if (cmd[0] == 'C')
        {
            if (side[0].changed || side[1].changed)
            {
                return strex_fail("The texts are not saved.");
            }
            return open_two(a, arg) ? number(ndiffs) : strex_fail(why);
        }
        if (!folders_read(a, arg))
        {
            return strex_fail(why);
        }
        folders_show();
        for (i = 0; i < nboth; i++)
        {
            if (both[i].same != 1)
            {
                sprintf(b, "%s|%ld|%ld|%s", both[i].name, both[i].size[0], both[i].size[1], both[i].size[0] < 0 ? "RIGHT" : both[i].size[1] < 0 ? "LEFT" : "OTHER");
                add(b);
            }
        }
        return given();
    }
    if (is(cmd, "DIFFERENCES"))
    {
        for (i = 0; i < nparts; i++)
        {
            if (!parts[i].same)
            {
                sprintf(b, "%ld %ld|%ld %ld", parts[i].a0 + 1, parts[i].a1, parts[i].b0 + 1, parts[i].b1);
                add(b);
            }
        }
        return given();
    }
    if (is(cmd, "GOTO") || is(cmd, "LEFT") || is(cmd, "RIGHT"))
    {
        i = atol(arg) - 1;
        if (cmd[0] != 'G' && is(arg, "ALL"))
        {
            return take_all(cmd[0] == 'R') ? STREX_OK : strex_fail(why);
        }
        if (i < 0 || i >= ndiffs)
        {
            return strex_fail("There is no such difference.");
        }
        if (cmd[0] == 'G')
        {
            go_to_diff(i);
            return STREX_OK;
        }
        i = part_copy(part_diff(i), cmd[0] == 'R');
        show_all();
        return i ? number(ndiffs) : strex_fail(why);
    }
    if (is(cmd, "UNDO"))
    {
        i = undo_there() && undo_copy();
        show_all();
        return i ? STREX_OK : strex_fail("There is nothing to undo.");
    }
    if (is(cmd, "PATCH"))
    {
        long size;
        char *p = patch_make(3, &size);
        i = p && file_write(arg, p, size);
        free(p);
        return i ? STREX_OK : strex_fail("The file can't be written.");
    }
    if (is(cmd, "SAVE"))
    {
        for (i = 0; i < 2; i++)
        {
            if (side[i].changed && !is(arg, i ? "LEFT" : "RIGHT") && !text_save(&side[i]))
            {
                return strex_fail(why);
            }
        }
        show_all();
        return STREX_OK;
    }
    if (is(cmd, "IGNORE"))
    {
        ignore = 0;
        while (*arg)
        {
            a = next(&arg);
            i = is(a, "BLANKS") ? D_SPACES : is(a, "CAPITALS") ? D_CASE : is(a, "EMPTY") ? D_EMPTY : 0;
            if (!i)
            {
                return strex_fail("BLANKS, CAPITALS and EMPTY are known.");
            }
            ignore |= i;
        }
        menu_check(&menu_m_spaces, ignore & D_SPACES);
        menu_check(&menu_m_case, ignore & D_CASE);
        menu_check(&menu_m_empty, ignore & D_EMPTY);
        undo_clear();
        compare();
        show_all();
        return number(ndiffs);
    }
    if (is(cmd, "COPY"))
    {
        int to = is(next(&arg), "RIGHT");
        for (i = 0; i < nboth && !is(both[i].name, arg); i++)
        {
        }
        if (i == nboth)
        {
            return strex_fail("There is no such file in the folders that were compared.");
        }
        return folders_copy(i, to) ? STREX_OK : strex_fail(why);
    }
    return STREX_UNKNOWN;
}

void port_open(void)
{
    strex_open("FDIFF", command);
}
