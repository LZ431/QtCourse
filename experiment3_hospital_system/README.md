# Qt SQL 医院患者信息管理

实验三必做项目，使用 Qt Widgets、Qt SQL、SQLite、`QSqlTableModel`、
`QSqlQueryModel`、`QTableView`、自定义代理和 `QStackedWidget` 实现。

## 功能

- 用户登录检测，演示账号：`admin / 123456`
- 登录后进入欢迎页，可进入患者管理并返回欢迎页
- 欢迎页包含科室管理、医生管理和患者管理三个入口；前两项仅完成 UI 展示
- 患者列表显示
- 按姓名、身份证号或手机号模糊查询
- 患者新增、修改、删除和列表刷新
- 身份证号唯一性及姓名、手机号、日期、身高、体重校验
- 删除确认、查询无结果提示和数据库连接失败提示
- 表格中的性别、身高、体重使用自定义代理编辑
- 界面与状态栏显示“刘泽 2024414290223”

## 构建

```powershell
$env:PATH = "D:\Qt\Tools\mingw1310_64\bin;D:\Qt\6.11.2\mingw_64\bin;" + $env:PATH
cmake -S . -B build -G Ninja `
  -DCMAKE_MAKE_PROGRAM=D:/Qt/Tools/Ninja/ninja.exe `
  -DCMAKE_PREFIX_PATH=D:/Qt/6.11.2/mingw_64 `
  -DCMAKE_CXX_COMPILER=D:/Qt/Tools/mingw1310_64/bin/g++.exe
cmake --build build
ctest --test-dir build --output-on-failure
```

默认数据库为：

`C:\Users\<用户名>\AppData\Local\DGUT\HospitalSystem\hospital.db`

患者 ID 在每次删除后自动整理为连续编号，因此下一条新增记录会继续使用最小的可用编号。
也可通过命令行显式指定其他数据库：

```powershell
build\HospitalSystem.exe --database database\hospital.db
```

使用 `--initialize-only` 可以只创建数据库和初始数据。

## 实验材料

- `database/hospital.db`：可直接用 Navicat for SQLite 打开的演示数据库
- `database/hospital_schema.sql`：数据库建表脚本
- `docs/实验3-QtSQL数据库模块与View-Model结构的使用_2026秋_已完成.docx`：
  直接基于课程原始 Word 填写的报告
- `docs/screenshots/`：程序运行截图和 Navicat 截图
- `docs/视频录制时间点.txt`：2～3 分钟测试视频的分段时间点
- `tools/fill_report.py`：在原 Word 模板中填写内容并插入截图的脚本

默认演示账号：`admin / 123456`。

