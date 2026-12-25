; SpIDE form
form folders "Folders" window 600 280 sizable remember drop=on_folders_drop
toolbar bar 0 0 600 24 "=OPEN.IMG ~The two files\n-\n=TOLEFT.IMG ~Copy to the left\n=TORIGHT.IMG ~Copy to the right\n-\n=SWAP.IMG ~Swap\n=AGAIN.IMG ~Look again\n-\n=FILTER.IMG ~Only what is different!" click=on_folders_bar across=stretch
label left 8 28 288 16 "" across=share
label right 304 28 288 16 "" across=share
table list 8 46 584 212 "File:23\nLeft:19\nIs:8\nRight:19" click=on_folders_open across=stretch down=stretch
label line 8 262 584 16 "" across=stretch down=bottom
