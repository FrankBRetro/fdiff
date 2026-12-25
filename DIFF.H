/* FDiff: two texts, and what is different. DIFF.C draws nothing.
 * Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#ifndef DIFF_H
#define DIFF_H
typedef struct TEXT
{
    char path[250];
    char **line;                                /* without their ends */
    long n, room;
    short crlf, open;                           /* lines end with a return too; the last line has no end */
    short binary, changed;
} TEXT;
typedef struct PART                             /* lines that belong together: a from a0 up to a1, and the same for b */
{
    long a0, a1, b0, b1;
    short same;
} PART;
enum { D_SPACES = 1, D_CASE = 2, D_EMPTY = 4 };         /* what does not count: blanks, capitals, empty lines */
extern TEXT side[2];
extern PART *parts;
extern long nparts, ndiffs;
extern int  ignore;
extern char why[200];

int  complain(const char *text, const char *about);            /* always 0 */
int  text_load(TEXT *t, const char *path);      /* 0: why. Files that are no texts become lines of hexadecimal numbers */
int  text_from(TEXT *t, const char *s, long size, const char *name);           /* from memory */
int  text_as_numbers(TEXT *t, const char *s, long size);       /* although it is a text */
int  text_save(TEXT *t);
void text_free(TEXT *t);
int  compare(void);                             /* the two sides. 0: no memory */
long part_diff(long n);                         /* the number of part of difference n, both from 0; -1 */
int  part_copy(long p, int to);                 /* takes a difference over to side 0 or 1. 0: why */
int  undo_copy(void);                           /* 0: there is nothing to undo */
int  undo_there(void);
extern long undone;                             /* undo_copy: the difference that is back */
void undo_clear(void);
char *patch_make(int around, long *size);       /* as "diff -u" writes it, with so many lines around each difference */
int  files_same(const char *a, const char *b);  /* 1, 0, or -1: one of them can't be read */
int  line_same(const char *a, const char *b);
#endif
