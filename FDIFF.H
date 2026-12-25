/* FDiff: what its windows share. Copyright (c) 2026 Francis C Bullen. SPDX-License-Identifier: MIT (see LICENSE) */
#ifndef FDIFF_H
#define FDIFF_H
#include "FORMS.H"
#include "DIFF.H"
#include <formlow.h>
#include <drag.h>
#include <draw.h>
#include <easy.h>
#include <folder.h>
#include <grid.h>
#include <share.h>
#include <table.h>
#include <toolbar.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---- MAIN.C ---- */
int  open_two(const char *a, const char *b);    /* 0: why */
void show_all(void);                            /* after the texts have changed */
void go_to_diff(long n);                        /* from 0 */
long diff_now(void);                            /* the one with the cursor, or -1 */
int  leave(void);                               /* asks about what is not saved. 0: stay */
int  take_all(int to);

/* ---- FOLDERS.C ---- */
typedef struct BOTH                             /* a file that is in one or both of the folders */
{
    char *name;                                 /* behind the folder's path */
    long size[2];                               /* -1: it is not there */
    unsigned short date[2], time[2];
    short same;                                 /* 1 the same, 0 different, -1 not known */
} BOTH;
extern BOTH *both;
extern long nboth;
extern char folder[2][250];
int  folders_read(const char *a, const char *b);
void folders_show(void);
int  folders_copy(long i, int to);              /* 0: why */

/* ---- PORT.C ---- */
void port_open(void);
#endif
