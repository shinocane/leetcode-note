# LeetCode 错题笔记

这是一个用 C++ 写的小型错题本，主界面是粉色窗口版，适合在 VSCode 里记录 LeetCode 做错的题、错误原因、正确思路和代码模板。

## 文件说明

- `leetcode-note-gui.cpp`：窗口版主程序。
- `leetcode-note.cpp`：命令行版主程序。
- `notes.json`：错题数据文件，程序会自动读取和保存。
- `.vscode/tasks.json`：VSCode 构建和运行任务。
- `.vscode/launch.json`：VSCode 调试配置。
- `.vscode/settings.json`：项目设置。
- `CMakeLists.txt`：可选的 CMake 构建文件。

## 使用方式

在 VSCode 里打开这个文件夹，然后：

1. 按 `Ctrl+Shift+B` 编译窗口版。
2. 双击 `leetcode-note-gui-hidpi.exe` 或 `run-gui.bat` 打开窗口软件。
3. 如果还想用命令行版，可以运行 `leetcode-note.exe`。

程序启动后可以输入这些命令：

- `list`：查看错题列表。
- `add`：新增错题。
- `show`：查看单题详情。
- `search`：搜索错题。
- `review`：标记已复习。
- `delete`：删除错题。
- `help`：查看帮助。
- `quit`：退出。

## 记录建议

每道错题建议至少写清楚三点：

- 错在哪里：边界、复杂度、数据结构、题意理解还是状态转移。
- 正确思路：用一句话说明核心方法。
- 代码模板：保留关键代码，不需要贴完整题解。
