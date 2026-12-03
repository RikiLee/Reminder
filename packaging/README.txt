Reminder 1.0.0 (Windows x64)
============================

中文说明
--------
1. 请将整个文件夹解压到可写目录（例如 D:\Apps\Reminder），不要放在
   Program Files 下，因为日程数据 schedules.ini 会保存在 Reminder.exe 所在目录。
2. 双击 Reminder.exe 运行。主界面会打开，同时程序会驻留在系统托盘中。
3. 可在主界面菜单或托盘右键菜单中切换“中文 / English”。
4. schedules.ini 保存所有日程，移动或卸载前请先备份该文件。

English
-------
1. Extract the whole folder to a writable location (for example D:\Apps\Reminder).
   Do not use Program Files: schedules.ini is stored next to Reminder.exe.
2. Run Reminder.exe. The main window opens and the app stays in the system tray.
3. Switch language from the main window menu or the tray context menu.
4. schedules.ini contains all schedules. Back it up before moving or uninstalling.

Notes
-----
- The selected language is stored in
  HKCU\Software\RikiLee\Reminder\ui\language and restored on the next start.
- This package includes Qt 6.8 runtime libraries (LGPLv3/GPLv3) and the MSVC
  runtime DLLs; no separate Visual C++ Redistributable installation is required.
- To uninstall, simply delete this folder (keep schedules.ini if you need it).
