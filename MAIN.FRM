; SpIDE form
form main "FDiff" window 624 320 sizable remember close=on_main_close key=on_main_key drop=on_drop resize=on_main_resize
toolbar bar 0 0 624 24 "=OPEN.IMG ~Two files\n=FOLDERS.IMG ~Two folders\n-\n=DIFPREV.IMG ~Previous\n=DIFNEXT.IMG ~Next\n-\n=TOLEFT.IMG ~To the left\n=TORIGHT.IMG ~To the right\n=UNDO.IMG ~Undo\n=SAVE.IMG ~Save\n-\n=SWAP.IMG ~Swap\n=AGAIN.IMG ~Again" click=on_bar across=stretch
label left 8 28 296 16 "" across=share
label right 312 28 304 16 "" across=share
grid lines 0 46 624 220 "Line:5>\nLeft:28\n:2\nLine:5>\nRight:28" bar change=on_line click=on_line across=stretch down=stretch
canvas detail 0 268 624 34 "" draw=on_detail across=stretch down=bottom
label line 8 304 608 16 "" across=stretch down=bottom
