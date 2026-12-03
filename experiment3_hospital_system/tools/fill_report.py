#!/usr/bin/env python3
"""Fill the original experiment-three DOCX without replacing its layout."""

from __future__ import annotations

import shutil
import sys
from pathlib import Path

from docx import Document
from docx.enum.text import WD_ALIGN_PARAGRAPH
from docx.oxml import OxmlElement
from docx.oxml.ns import qn
from docx.shared import Inches, Pt
from docx.text.paragraph import Paragraph


PROJECT_DIR = Path(__file__).resolve().parents[1]
SOURCE = Path(
    r"C:\Users\刘\Desktop\QT\实验3-QtSQL数据库模块与View-Model结构的使用_2026秋.docx"
)
OUTPUT = PROJECT_DIR / "docs" / (
    "实验3-QtSQL数据库模块与View-Model结构的使用_2026秋_已完成.docx"
)
DESKTOP_OUTPUT = Path(
    r"C:\Users\刘\Desktop\QT\实验3-QtSQL数据库模块与View-Model结构的使用_2026秋_已完成.docx"
)
SCREENSHOTS = PROJECT_DIR / "docs" / "screenshots"


def set_paragraph_text(paragraph: Paragraph, text: str) -> None:
    if paragraph.runs:
        paragraph.runs[0].text = text
        for extra_run in paragraph.runs[1:]:
            extra_run._r.getparent().remove(extra_run._r)
    else:
        run = paragraph.add_run(text)
        run.font.name = "宋体"
        run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), "宋体")
        run.font.size = Pt(12)


def move_after(paragraph: Paragraph, anchor: Paragraph) -> Paragraph:
    anchor._p.addnext(paragraph._p)
    return paragraph


def style_body(
    paragraph: Paragraph,
    text: str,
    label: str | None = None,
    *,
    size: float = 12,
) -> None:
    paragraph.paragraph_format.first_line_indent = Pt(24)
    paragraph.paragraph_format.left_indent = Pt(0)
    paragraph.paragraph_format.space_after = Pt(6)
    paragraph.paragraph_format.line_spacing = 1.5
    paragraph.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY

    if label:
        label_run = paragraph.add_run(label + "：")
        label_run.bold = True
        label_run.font.name = "宋体"
        label_run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), "宋体")
        label_run.font.size = Pt(size)

    run = paragraph.add_run(text)
    run.font.name = "宋体"
    run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), "宋体")
    run.font.size = Pt(size)


def add_body(cell, anchor: Paragraph, text: str, label: str | None = None) -> Paragraph:
    paragraph = cell.add_paragraph()
    move_after(paragraph, anchor)
    style_body(paragraph, text, label)
    return paragraph


def add_code(cell, anchor: Paragraph, code: str) -> Paragraph:
    paragraph = cell.add_paragraph()
    move_after(paragraph, anchor)
    paragraph.paragraph_format.left_indent = Pt(30)
    paragraph.paragraph_format.right_indent = Pt(18)
    paragraph.paragraph_format.first_line_indent = Pt(0)
    paragraph.paragraph_format.space_after = Pt(7)
    paragraph.paragraph_format.line_spacing = 1.1

    shading = OxmlElement("w:shd")
    shading.set(qn("w:val"), "clear")
    shading.set(qn("w:color"), "auto")
    shading.set(qn("w:fill"), "F2F4F7")
    paragraph._p.get_or_add_pPr().append(shading)

    run = paragraph.add_run(code)
    run.font.name = "Consolas"
    run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), "宋体")
    run.font.size = Pt(9.5)
    return paragraph


def add_image(
    cell,
    anchor: Paragraph,
    filename: str,
    caption: str,
    *,
    width: float = 5.2,
) -> Paragraph:
    image_path = SCREENSHOTS / filename
    if not image_path.exists():
        raise FileNotFoundError(image_path)

    picture = cell.add_paragraph()
    move_after(picture, anchor)
    picture.alignment = WD_ALIGN_PARAGRAPH.CENTER
    picture.paragraph_format.first_line_indent = Pt(0)
    picture.paragraph_format.space_before = Pt(4)
    picture.paragraph_format.space_after = Pt(2)
    picture.add_run().add_picture(str(image_path), width=Inches(width))

    caption_paragraph = cell.add_paragraph()
    move_after(caption_paragraph, picture)
    caption_paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    caption_paragraph.paragraph_format.first_line_indent = Pt(0)
    caption_paragraph.paragraph_format.space_after = Pt(9)
    caption_run = caption_paragraph.add_run(caption)
    caption_run.font.name = "宋体"
    caption_run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), "宋体")
    caption_run.font.size = Pt(10.5)
    return caption_paragraph


def content_cell(document: Document):
    for table in document.tables:
        for row in table.rows:
            cell = row.cells[0]
            if any("实验步骤及结果" in paragraph.text for paragraph in cell.paragraphs):
                return cell
    raise RuntimeError("Cannot locate experiment content cell")


def by_text(cell, text: str, occurrence: int = 0) -> Paragraph:
    matches = [
        paragraph for paragraph in cell.paragraphs
        if paragraph.text.strip() == text
    ]
    if occurrence >= len(matches):
        raise RuntimeError(
            f"Cannot locate template paragraph: {text} occurrence {occurrence}"
        )
    return matches[occurrence]


def fill_cover(document: Document) -> None:
    for paragraph in document.paragraphs:
        if paragraph.text.strip() == "实验报告模板":
            set_paragraph_text(paragraph, "实验报告")
            break

    table = document.tables[0]
    table.rows[1].cells[1].paragraphs[0].add_run("刘泽")
    table.rows[1].cells[3].paragraphs[0].add_run("2024414290223")
    table.rows[2].cells[3].paragraphs[0].add_run("2026年11月26日")


def fill_content(document: Document) -> None:
    cell = content_cell(document)

    p30 = by_text(
        cell,
        "在完成原有功能的基础上，加强数据完整性和操作闭环：数据库连接失败应有明确提示；"
        "登录应区分正确与错误凭据；新增记录应检查必要字段；修改后TableView应正确刷新；"
        "删除操作应进行确认；查询无结果时界面状态应合理；连续执行增、删、改、查后数据库内容与界面显示应保持一致。",
    )
    anchor = add_body(
        cell,
        p30,
        "本项目已实现上述闭环：数据库打开或初始化失败时弹出明确错误；登录成功和失败状态分开显示；"
        "新增患者校验姓名、18位身份证号、11位手机号、出生日期、身高和体重，并检查身份证号唯一性；"
        "修改、新增和删除后重新查询 QSqlTableModel；删除前必须二次确认；查询无结果时显示专门提示。"
        "自动化测试连续执行增、改、查、删并比较数据库与 TableView 行数，保证两者一致。",
        "实现情况",
    )

    p31 = by_text(
        cell,
        "本实验允许使用ChatGPT、DeepSeek、Claude、GitHub Copilot、通义灵码等AI工具。"
        "AI可以辅助生成SQL、数据库访问代码、Model/View绑定及错误排查，但学生必须理解数据流向，"
        "并对数据库实际结果进行验证。",
    )
    anchor = add_body(
        cell,
        p31,
        "本项目使用 AI 辅助梳理 Qt SQL 连接、QSqlTableModel、QSqlQueryModel 和状态机结构。"
        "AI 生成的代码由本人逐项检查，并通过 QtTest、Navicat 数据查看、界面操作和数据库异常场景验证。",
        "AI使用方式",
    )

    p32 = by_text(
        cell,
        "实验报告选择1个有代表性的AI辅助过程，简要记录“问题→提示词→AI方案→运行/数据验证→"
        "发现的问题→自己的修改”，不要求粘贴完整对话。",
    )
    anchor = add_body(
        cell,
        p32,
        "问题：需要让 QTableView 的增删改查、查询模型和数据库连接失败状态保持一致。"
        "提示词：使用 Qt Widgets 和 Qt SQL 实现医院患者管理系统，要求登录、患者增删改查、"
        "QSqlTableModel、QSqlQueryModel、自定义代理、异常提示和数据刷新。"
        "AI方案：增加 DatabaseManager 管理连接，PatientRepository 使用参数化 SQL，"
        "PatientTableModel 负责列表，PatientQueryModel 负责查询。"
        "运行验证：项目编译成功，QtTest 通过，Navicat 中能看到 Patient 和 User 表。"
        "发现的问题：身份证号重复检查最初返回值的布尔逻辑有误，可能直接落入数据库 UNIQUE 约束错误。"
        "自己的修改：改为检测到重复记录时明确返回 true，并通过回归测试验证统一提示。",
        "代表性过程",
    )

    p33 = by_text(
        cell,
        "除功能截图外，至少选择3个数据或异常场景进行测试，例如重复/缺失数据、查询无结果、"
        "数据库连接失败、修改后刷新、删除确认等，并给出验证结果。",
    )
    anchor = add_body(
        cell,
        p33,
        "（1）错误密码 admin/wrong → 提示“用户名或密码错误”；"
        "（2）新的身份证号重复添加 → 提示“该身份证号已存在，不能重复添加”；"
        "（3）查询“不存在的患者” → 列表为空且提示“未找到符合条件的患者记录”；"
        "（4）使用目录路径作为 SQLite 文件路径 → 打开失败并返回明确错误；"
        "（5）新增、修改、删除后重新载入表格模型，行数和值始终与数据库一致。",
        "测试场景",
    )

    p35 = by_text(cell, "设计数据库，利用给出的数据表结构，在Navicat中设计数据库表")
    anchor = add_body(
        cell,
        p35,
        "使用 SQLite 数据库 hospital.db，通过 Qt SQL 自动建表并写入初始数据，再使用 Navicat for SQLite "
        "打开同一文件检查表结构和数据。必做部分使用 Patient 与 User 两张表。Patient 的 ID 为自增主键，"
        "ID_CARD 建立唯一约束，NAME、SEX、DOB、HEIGHT、WEIGHT、MOBILEPHONE、AGE 和 CREATEDTIMESTAMP "
        "均设置非空约束；User 表保存登录账号和 SHA-256 密码哈希。",
        "数据库设计",
    )
    anchor = add_code(
        cell,
        anchor,
        "CREATE TABLE Patient (\n"
        "  ID INTEGER PRIMARY KEY AUTOINCREMENT,\n"
        "  ID_CARD TEXT NOT NULL UNIQUE,\n"
        "  NAME TEXT NOT NULL,\n"
        "  SEX INTEGER NOT NULL CHECK (SEX IN (0, 1, 2)),\n"
        "  DOB TEXT NOT NULL,\n"
        "  HEIGHT REAL NOT NULL, WEIGHT REAL NOT NULL,\n"
        "  MOBILEPHONE TEXT NOT NULL, AGE INTEGER NOT NULL,\n"
        "  CREATEDTIMESTAMP TEXT NOT NULL\n"
        ");",
    )
    p36 = by_text(cell, "主要代码及运行结果截图")
    anchor = p36
    navicat_width = 5.65
    for filename, caption in [
        ("navicat-table-list.png", "图1  Navicat 中 hospital.db 的表列表"),
        ("navicat-patient-structure.png", "图2  Navicat 中 Patient 表的设计结构"),
        ("navicat-patient-data.png", "图3  Navicat 中 Patient 表的初始数据"),
    ]:
        anchor = add_image(cell, anchor, filename, caption, width=navicat_width)

    p37 = by_text(cell, "设计初步UI")
    anchor = add_body(
        cell,
        p37,
        "界面采用纯白背景和浅灰边框，保持文档参考图的简洁风格。界面通过 Qt Designer 的 "
        "mainwindow.ui、loginwidget.ui、patientwidget.ui 和 patienteditdialog.ui 完成布局和属性设置，"
        "C++ 类只负责绑定模型、信号槽和业务操作。登录成功进入欢迎页，欢迎页提供科室管理、医生管理和患者管理三个入口；"
        "本实验只实现患者管理的业务功能，科室和医生入口仅完成界面展示。患者页的返回图标回到欢迎页。"
        "登录页由居中卡片、用户名、密码和登录按钮组成；患者管理页由查询栏、操作按钮和 QTableView 组成，"
        "底部状态栏始终显示开发者“刘泽 2024414290223”。",
        "初步界面",
    )

    p38 = by_text(cell, "主要代码及运行结果截图", 1)
    anchor = add_code(
        cell,
        p38,
        "auto *formLayout = new QFormLayout();\n"
        "formLayout->addRow(\"用户名：\", m_usernameEdit);\n"
        "formLayout->addRow(\"密　码：\", m_passwordEdit);\n"
        "cardLayout->addLayout(formLayout);\n"
        "cardLayout->addWidget(m_loginButton);",
    )
    anchor = add_image(
        cell,
        anchor,
        "01-login.png",
        "图4  纯白/灰色风格的登录界面",
        width=5.2,
    )

    p39 = by_text(cell, "实现界面切换")
    anchor = add_body(
        cell,
        p39,
        "主窗口使用 QStackedWidget 管理登录页、欢迎页和患者页。登录验证成功后进入欢迎页；"
        "点击“患者管理”进入患者列表，点击患者页左上角的返回图标回到欢迎页；"
        "点击“退出登录”后回到登录页并清除密码，界面切换不创建重复数据库连接。",
        "切换方式",
    )
    anchor = add_code(
        cell,
        anchor,
        "m_stack->addWidget(m_loginWidget);\n"
        "m_stack->addWidget(m_patientWidget);\n"
        "m_stack->setCurrentWidget(m_patientWidget);\n"
        "// 退出登录时 setCurrentWidget(m_loginWidget)",
    )

    p40 = by_text(cell, "主要代码及运行结果截图", 2)
    anchor = p40
    anchor = add_image(
        cell,
        anchor,
        "03-welcome.png",
        "图5  欢迎界面及科室、医生、患者三个入口",
        width=5.2,
    )
    anchor = add_image(
        cell,
        anchor,
        "03-patient-list.png",
        "图6  点击患者管理并切换到患者信息列表",
        width=5.2,
    )
    anchor = add_image(
        cell,
        anchor,
        "12-back-to-welcome.png",
        "图7  点击患者页返回图标后回到欢迎页",
        width=5.2,
    )

    p41 = by_text(cell, "添加数据库支持")
    anchor = add_body(
        cell,
        p41,
        "DatabaseManager 负责 SQLite 驱动加载、数据库文件目录创建、连接打开和初始化事务。"
        "数据库打开失败时主程序通过 QMessageBox 显示错误和数据库路径，不会进入空白业务界面。",
        "连接实现",
    )
    anchor = add_code(
        cell,
        anchor,
        "m_database = QSqlDatabase::addDatabase(\"QSQLITE\", connectionName);\n"
        "m_database.setDatabaseName(databasePath);\n"
        "if (!m_database.open()) {\n"
        "    *error = QStringLiteral(\"数据库连接失败：\") + m_database.lastError().text();\n"
        "    return false;\n"
        "}",
    )

    p42 = by_text(cell, "主要代码及运行结果截图", 3)
    anchor = add_body(
        cell,
        p42,
        "Qt SQL 连接项目中的 database/hospital.db，Navicat for SQLite 打开同一文件后"
        "能够看到 Patient 和 User 表，界面操作与数据库查询使用的是同一份数据文件。",
        "运行验证",
    )
    anchor = add_image(
        cell,
        anchor,
        "navicat-table-list.png",
        "图8  Qt SQL 成功连接并在 Navicat 中确认同一数据库",
        width=5.65,
    )

    p43 = by_text(cell, "实现登录控制")
    anchor = add_body(
        cell,
        p43,
        "登录账号在 User 表中初始化。AuthService 使用参数化 QSqlQuery 查询用户名，"
        "并将输入密码的 SHA-256 哈希与数据库存储值比较。正确账号为 admin，密码为 123456；"
        "空用户名、空密码或错误密码均显示明确提示。",
        "登录控制",
    )
    anchor = add_code(
        cell,
        anchor,
        "query.prepare(\"SELECT ID, FULLNAME, USERNAME, PASSWORD \"\n"
        "              \"FROM \\\"User\\\" WHERE USERNAME = ?\");\n"
        "query.addBindValue(username.trimmed());\n"
        "if (!query.exec() || !query.next())\n"
        "    return fail(\"用户名或密码错误。\");\n"
        "return query.value(3).toString()\n"
        "       == DatabaseManager::passwordHash(password);",
    )

    p44 = by_text(cell, "主要代码及运行结果截图", 4)
    anchor = p44
    anchor = add_image(
        cell,
        anchor,
        "02-login-error.png",
        "图9  错误密码登录提示",
        width=5.2,
    )

    p45 = by_text(cell, "实现患者信息列表显示，查询，删除操作")
    anchor = add_body(
        cell,
        p45,
        "患者列表使用 QSqlTableModel 绑定 Patient 表，表格中性别显示为男/女，身高和体重保留一位小数。"
        "查询使用 QSqlQueryModel 和参数化 SQL，在姓名、身份证号、手机号三个字段中进行模糊匹配；"
        "查询为空时显示“未找到符合条件的患者记录”。删除前弹出确认框，取消不修改数据，"
        "确认后执行 DELETE 并刷新列表。",
        "列表与查询",
    )
    anchor = add_code(
        cell,
        anchor,
        "SELECT ID, ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT,\n"
        "       MOBILEPHONE, AGE, CREATEDTIMESTAMP\n"
        "FROM Patient\n"
        "WHERE NAME LIKE ? OR ID_CARD LIKE ? OR MOBILEPHONE LIKE ?\n"
        "ORDER BY ID DESC",
    )

    p46 = by_text(cell, "主要代码及运行结果截图", 5)
    anchor = p46
    for filename, caption in [
        ("04-query-result.png", "图10  姓名模糊查询结果"),
        ("05-query-empty.png", "图11  查询无结果状态"),
        ("10-delete-confirm.png", "图12  删除前确认提示"),
        ("11-delete-result.png", "图13  删除完成并刷新列表"),
    ]:
        anchor = add_image(
            cell,
            anchor,
            filename,
            caption,
            width=5.2 if filename.startswith(("04", "05", "11")) else 3.2,
        )

    p47 = by_text(cell, "实现患者信息的添加和修改")
    anchor = add_body(
        cell,
        p47,
        "新增和修改共用 PatientEditDialog。保存前检查姓名、18位身份证号、手机号、出生日期、"
        "身高、体重等字段，并计算年龄。PatientRepository 对身份证号执行重复检查，"
        "使用预编译参数写入或更新 Patient 表；成功后刷新列表，失败时保留对话框旁的操作入口并显示原因。",
        "新增与修改",
    )
    anchor = add_code(
        cell,
        anchor,
        "query.prepare(\"INSERT INTO Patient \"\n"
        "  \"(ID_CARD, NAME, SEX, DOB, HEIGHT, WEIGHT, MOBILEPHONE, AGE, \"\n"
        "  \"CREATEDTIMESTAMP) VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)\");\n"
        "query.addBindValue(patient.idCard);\n"
        "query.addBindValue(patient.name);\n"
        "// 其余字段使用参数绑定，执行后调用 model->refresh()",
    )

    p48 = by_text(cell, "主要代码及运行结果截图", 6)
    anchor = p48
    for filename, caption in [
        ("06-add-patient.png", "图14  新增患者信息表单"),
        ("07-add-result.png", "图15  新增后 TableView 刷新为 5 条记录"),
        ("08-edit-patient.png", "图16  修改患者信息表单"),
        ("09-edit-result.png", "图17  修改后列表显示新姓名和身高"),
    ]:
        anchor = add_image(
            cell,
            anchor,
            filename,
            caption,
            width=3.7 if filename.startswith(("06", "08")) else 5.2,
        )

    p50 = by_text(cell, "提交github上与实验3相关日志")
    anchor = add_body(
        cell,
        p50,
        "实验三代码位于 GitHub 仓库 https://github.com/LZ431/QtCourse 的 experiment3 分支。"
        "实验三相关有效提交如下：",
        "提交记录",
    )
    add_code(
        cell,
        anchor,
        "b3a0084  feat: implement required hospital patient management system\n"
        "57df703  docs: add execution screenshots and recording timeline\n"
        "57fbd95  docs: add completed official Word report\n"
        "6391fec  refactor: use Qt Designer forms for hospital UI\n"
        "dd3fa45  feat: add welcome page and patient back navigation\n"
        "0e11750  style: align header actions and remove database path footer\n"
        "4d972fb  style: remove demo credential hint from login form",
    )

    p52 = by_text(
        cell,
        "录制测试视频，以附件形式提交到作业系统。视频应连续演示登录、患者信息查询、新增、修改、删除及界面刷新，"
        "并至少演示1个异常或边界场景；应能够看到操作前后数据库或视图数据的变化，同时简要展示Git提交历史。",
    )
    anchor = add_body(
        cell,
        p52,
        "视频按 docs/视频录制时间点.txt 连续录制，建议时长 2 分 50 秒至 3 分钟。"
        "视频依次展示错误登录、正确登录、模糊查询、无结果查询、新增、导航到 Navicat 查看新增数据、修改、"
        "Navicat 查看修改值、删除确认与取消、确认删除和数据库刷新，最后展示 Git 提交历史。",
        "测试与录制",
    )
    anchor = add_body(
        cell,
        anchor,
        "自动化测试结果：CTest 1/1 通过。测试覆盖 admin/123456 正确登录、错误密码、患者增加、"
        "必填字段缺失、重复身份证号、查询有结果与无结果、自定义代理方式修改数据、"
        "修改后 QSqlTableModel 刷新、删除后行数恢复及非法数据库路径打开失败。",
        "验证结果",
    )

    p54 = by_text(
        cell,
        "出错分析，如何解决的，本次实验总结。结合AI辅助开发过程，说明AI生成的数据库访问或View/Model代码如何被验证，"
        "重点总结数据一致性、异常处理和自己完成的修改。",
    )
    anchor = add_body(
        cell,
        p54,
        "本次实验使用 DatabaseManager 统一管理 QSQLITE 连接，PatientRepository 封装参数化增删改查，"
        "PatientTableModel 负责列表展示，PatientQueryModel 负责查询，PatientItemDelegate 负责性别、身高和体重编辑。"
        "通过将数据访问与界面分离，修改后可以统一调用 refreshData() 重新加载模型，避免视图与数据库不一致。",
        "实验总结",
    )
    anchor = add_body(
        cell,
        anchor,
        "开发中重点处理了身份证号重复、查询无结果、删除确认和数据库打开失败。AI 初稿对重复身份证检查的"
        "布尔返回值处理不正确，会导致数据库 UNIQUE 约束错误直接显示给用户；本人通过测试定位问题，"
        "改为显式返回“已存在”状态并显示统一中文提示。",
        "问题处理",
    )
    anchor = add_body(
        cell,
        anchor,
        "数据一致性通过三层验证：QtTest 比较 CRUD 后模型行数和字段值；程序界面中新增、修改、删除后自动刷新；"
        "Navicat 直接打开同一 hospital.db 查看表和记录。异常处理通过错误密码、缺失字段、重复身份证、"
        "无结果查询和非法数据库路径进行验证。",
        "一致性验证",
    )


def validate_images() -> None:
    required = [
        "01-login.png",
        "02-login-error.png",
        "03-welcome.png",
        "03-patient-list.png",
        "04-query-result.png",
        "05-query-empty.png",
        "06-add-patient.png",
        "07-add-result.png",
        "08-edit-patient.png",
        "09-edit-result.png",
        "10-delete-confirm.png",
        "11-delete-result.png",
        "12-back-to-welcome.png",
        "navicat-table-list.png",
        "navicat-patient-structure.png",
        "navicat-patient-data.png",
    ]
    missing = [name for name in required if not (SCREENSHOTS / name).exists()]
    if missing:
        raise FileNotFoundError("Missing screenshots: " + ", ".join(missing))


def main() -> None:
    validate_images()
    if not SOURCE.exists():
        raise FileNotFoundError(SOURCE)

    document = Document(SOURCE)
    fill_cover(document)
    fill_content(document)
    OUTPUT.parent.mkdir(parents=True, exist_ok=True)
    document.save(OUTPUT)
    shutil.copy2(OUTPUT, DESKTOP_OUTPUT)
    print(f"Filled report: {OUTPUT}")
    print(f"Desktop copy: {DESKTOP_OUTPUT}")


if __name__ == "__main__":
    try:
        main()
    except Exception as error:  # pragma: no cover
        print(f"Failed to fill report: {error}", file=sys.stderr)
        raise

