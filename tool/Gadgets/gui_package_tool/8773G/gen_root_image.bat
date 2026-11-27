python _bin_mkromfs.py --binary --ictype 8773G root root.bin
..\..\prepend_header.exe /user_data1   root.bin   /ic_type 8773G
..\..\prepend_header.exe /user_data1   root.bin  /mp_ini  mp_data1.ini  /ic_type 8773G
..\..\md5.exe   root_MP.bin
pause

