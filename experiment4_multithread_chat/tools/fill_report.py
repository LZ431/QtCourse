#!/usr/bin/env python3
"""Fill the original experiment-four DOCX while preserving its layout."""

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
SOURCE = Path(r"C:\Users\刘\Desktop\QT\实验4-多线程程序设计_2026秋.docx")
OUTPUT = PROJECT_DIR / "docs" / "实验4-多线程程序设计_2026秋_已完成.docx"
DESKTOP_OUTPUT = Path(r"C:\Users\刘\Desktop\QT\实验4-多线程程序设计_2026秋_已完成.docx")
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


def add_run_text(
    paragraph: Paragraph,
    text: str,
    *,
    bold: bool = False,
    font: str = "宋体",
    size: float = 12,
) -> None:
    run = paragraph.add_run(text)
    run.bold = bold
    run.font.name = font
    run._element.get_or_add_rPr().rFonts.set(qn("w:eastAsia"), font)
    run.font.size = Pt(size)


def add_body(
    cell,
    anchor: Paragraph,
    text: str,
    label: str | None = None,
) -> Paragraph:
    paragraph = cell.add_paragraph()
    move_after(paragraph, anchor)
    paragraph.paragraph_format.first_line_indent = Pt(24)
    paragraph.paragraph_format.left_indent = Pt(0)
    paragraph.paragraph_format.space_after = Pt(6)
    paragraph.paragraph_format.line_spacing = 1.5
    paragraph.alignment = WD_ALIGN_PARAGRAPH.JUSTIFY
    if label:
        add_run_text(paragraph, label + "：", bold=True)
    add_run_text(paragraph, text)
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
    add_run_text(paragraph, code, font="Consolas", size=9.5)
    return paragraph


def add_image(cell, anchor: Paragraph, filename: str, caption: str) -> Paragraph:
    image_path = SCREENSHOTS / filename
    if not image_path.exists():
        raise FileNotFoundError(image_path)

    picture = cell.add_paragraph()
    move_after(picture, anchor)
    picture.alignment = WD_ALIGN_PARAGRAPH.CENTER
    picture.paragraph_format.first_line_indent = Pt(0)
    picture.paragraph_format.space_before = Pt(4)
    picture.paragraph_format.space_after = Pt(2)
    picture.add_run().add_picture(str(image_path), width=Inches(5.25))

    caption_paragraph = cell.add_paragraph()
    move_after(caption_paragraph, picture)
    caption_paragraph.alignment = WD_ALIGN_PARAGRAPH.CENTER
    caption_paragraph.paragraph_format.first_line_indent = Pt(0)
    caption_paragraph.paragraph_format.space_after = Pt(9)
    add_run_text(caption_paragraph, caption, size=10.5)
    return caption_paragraph


def content_cell(document: Document):
    for table in document.tables:
        for row in table.rows:
            cell = row.cells[0]
            if any("实验步骤及结果" in p.text for p in cell.paragraphs):
                return cell
    raise RuntimeError("Cannot locate report content cell")


def by_text(cell, text: str, occurrence: int = 0) -> Paragraph:
    matches = [p for p in cell.paragraphs if p.text.strip() == text]
    if occurrence >= len(matches):
        raise RuntimeError(f"Cannot locate paragraph: {text} #{occurrence}")
    return matches[occurrence]


def fill_cover(document: Document) -> None:
    for paragraph in document.paragraphs:
        if paragraph.text.strip() == "实验报告模板":
            set_paragraph_text(paragraph, "实验报告")
        elif "2024年秋季" in paragraph.text:
            set_paragraph_text(paragraph, paragraph.text.replace("2024年秋季", "2026年秋季"))

    table = document.tables[0]
    table.rows[1].cells[1].paragraphs[0].add_run("刘泽")
    table.rows[1].cells[3].paragraphs[0].add_run("2024414290223")
    table.rows[2].cells[3].paragraphs[0].add_run("2026年12月17日")


def fill_body(document: Document) -> None:
    cell = content_cell(document)

    p25 = by_text(
        cell,
        "在完成原有功能的基础上，加强多客户端和异常场景处理：服务器启动/停止状态应明确；"
        "客户端连接失败或服务器断开时应有合理提示；多个客户端加入、退出后用户列表应保持一致；"
        "广播消息不得重复或遗漏；应避免某一客户端异常退出导致服务器崩溃；消息收发过程中界面不应明显卡死。",
    )
    add_body(
        cell,
        p25,
        "服务器启动和停止状态、监听地址、端口和在线人数均显示在界面；客户端连接失败、"
        "登录失败、服务器停止和异常断线均显示提示。在线用户表以服务器用户映射为唯一来源，"
        "每次登录或退出后向全部客户端广播完整列表。网络读写留在主线程，JSON 验证和日志写入在后台线程执行，"
        "不在 Socket 回调中执行耗时操作。",
        "实现情况",
    )

    p26 = by_text(
        cell,
        "本实验允许使用ChatGPT、DeepSeek、Claude、GitHub Copilot、通义灵码等AI工具。"
        "AI可以辅助生成Socket、JSON、多线程或线程池代码，但学生必须能够说明线程承担的任务、"
        "对象所属线程以及跨线程通信方式，不能仅以“代码能够运行”作为完成标准。",
    )
    add_body(
        cell,
        p26,
        "主线程拥有 QTcpServer、QTcpSocket 和客户端界面，完成网络读写及界面更新。"
        "ServerLogThread 继承 QThread，在 run() 中等待日志队列并写入文件；MessageWorker 是 QObject，"
        "通过 moveToThread() 移入独立线程，只接收 JSON 数据并返回广播或私聊结果。"
        "线程间均采用排队信号槽，不跨线程直接访问 Socket。",
        "对象与线程",
    )

    p27 = by_text(
        cell,
        "实验报告选择1个有代表性的AI辅助过程，简要记录“问题→提示词→AI方案→并发/运行验证→"
        "发现的问题→自己的修改”，不要求粘贴完整对话。",
    )
    add_body(
        cell,
        p27,
        "问题：快速连续发送消息时既要限制工作线程并发，又不能遗漏消息。"
        "提示词：使用 Qt TCP 和 JSON 设计聊天室，并加入可解释的线程同步方案。"
        "AI 方案：主线程收到每条消息后使用 QSemaphore::tryAcquire() 获取一个后台任务许可，"
        "没有许可时直接向客户端返回繁忙错误。并发测试一次发送 30 条消息时，只有前 16 条进入工作线程，"
        "其余消息被拒绝，说明该方案不满足“不遗漏”的要求。自己的修改：增加主线程待调度队列，"
        "QSemaphore 仍限制工作线程同时处理 16 项，暂时没有许可的消息留在队列中，"
        "后台任务完成并 release() 后自动继续调度。修改后 30 条快速消息全部且按顺序到达。",
        "代表性过程",
    )

    p28 = by_text(
        cell,
        "至少进行3类多客户端或异常测试，例如3个及以上客户端同时在线、客户端主动退出、"
        "客户端异常断开、服务器关闭后重连、连续快速发送消息等，并结合服务器日志说明结果。",
    )
    add_body(
        cell,
        p28,
        "并发与异常测试包括：三个客户端同时登录后在线列表为三人；广播消息在每个客户端仅收到一次；"
        "刘泽向李梅私聊时只有双方收到；李梅主动退出后其余客户端列表变为两人；重复昵称登录被服务器拒绝；"
        "发送非法 JSON 的连接被关闭但服务器继续运行；连续发送 30 条消息无遗漏；服务器停止后客户端收到通知，"
        "重新启动后能够再次登录。",
        "测试概览",
    )

    p30 = by_text(cell, "创建subdirs项目，完成界面设计，")
    anchor = add_body(
        cell,
        p30,
        "CMake 根项目通过 add_subdirectory 分别构建 common、chatserver 和 chatclient。"
        "common 提供 JSON 编解码、消息构造、昵称和消息长度校验；chatserver 包含服务器核心、"
        "日志线程、消息工作对象和服务器窗口；chatclient 包含客户端核心和客户端窗口。"
        "服务器与客户端均使用 Qt Designer 的 .ui 文件完成界面布局。",
        "工程结构",
    )
    add_code(
        cell,
        anchor,
        "add_subdirectory(common)\n"
        "add_subdirectory(chatserver)\n"
        "add_subdirectory(chatclient)\n"
        "add_subdirectory(tests)",
    )

    p31 = by_text(cell, "主要代码及运行结果截图")
    anchor = add_image(
        cell,
        p31,
        "01-client-login.png",
        "图1  客户端登录界面",
    )

    p32 = by_text(cell, "实现基本的槽函数原型及辅助调试功能")
    anchor = add_body(
        cell,
        p32,
        "服务器使用 newConnection、readyRead、disconnected 和 errorOccurred 槽处理连接生命周期；"
        "客户端使用 connected、readyRead、disconnected 和 errorOccurred 槽维护连接状态。"
        "消息处理采用信号 dispatchRequested/dispatchProcessed 在服务器主线程与 MessageWorker 之间传递，"
        "LoggerThread::enqueue() 使用互斥量保护等待队列并通过 QWaitCondition 唤醒写日志线程。",
        "主要槽函数",
    )
    add_code(
        cell,
        anchor,
        "connect(m_socket, &QTcpSocket::readyRead,\n"
        "        this, &ChatClientCore::handleReadyRead);\n"
        "connect(m_socket, &QTcpSocket::disconnected,\n"
        "        this, &ChatClientCore::handleDisconnected);\n"
        "m_worker->moveToThread(m_dispatchThread);",
    )

    p33 = by_text(cell, "主要代码及运行结果截图", 1)
    anchor = add_image(
        cell,
        p33,
        "05-server-json-log.png",
        "图2  服务器运行状态、在线用户和实时 JSON 日志",
    )

    p34 = by_text(cell, "服务器端基本通讯实现")
    anchor = add_body(
        cell,
        p34,
        "ChatServerCore 在监听地址和端口启动 QTcpServer。每个连接维护独立接收缓冲区和登录状态，"
        "decodeFrames() 根据换行符拆帧，因此能处理半个 JSON 数据、多帧粘在一起以及非法数据。"
        "服务器为每个已登录用户保存昵称与 Socket 的映射；广播只向状态为 Connected 的已登录 Socket 写入。",
        "服务器通讯",
    )
    add_code(
        cell,
        anchor,
        "if (!m_server->listen(hostAddress, port)) {\n"
        "    return error(\"服务器启动失败\");\n"
        "}\n"
        "connect(socket, &QTcpSocket::readyRead, this,\n"
        "        [this, socket] { handleReadyRead(socket); });",
    )

    p35 = by_text(cell, "主要代码及运行结果截图", 2)
    anchor = add_image(
        cell,
        p35,
        "02-client-group-chat.png",
        "图3  三个客户端同时在线并显示广播消息",
    )

    p36 = by_text(cell, "客户端基本通讯实现")
    anchor = add_body(
        cell,
        p36,
        "ChatClientCore 使用 QTcpSocket::connectToHost() 异步连接服务器，连接成功后发送登录 JSON。"
        "连接超时由 QTimer 管理。客户端只在 ConnectedState 写入数据，网络错误和服务器断开通过信号传递给界面，"
        "连接和收发过程不调用 sleep 或阻塞等待。",
        "客户端通讯",
    )
    add_code(
        cell,
        anchor,
        "m_socket->connectToHost(host, port);\n"
        "// connected 槽发送 login\n"
        "m_socket->write(ChatProtocol::encodeFrame(login));\n"
        "m_socket->flush();",
    )

    p37 = by_text(cell, "主要代码及运行结果截图", 3)
    anchor = add_image(
        cell,
        p37,
        "03-client-private-chat.png",
        "图4  服务器中转私聊消息，接收者界面显示发送者与目标",
    )

    p38 = by_text(cell, "服务器端解析Json数据")
    anchor = add_body(
        cell,
        p38,
        "公共层 ChatProtocol 对每个 JSON 行解析为 QJsonObject。服务器先验证 type，"
        "登录消息检查昵称长度、保留名称及重复昵称；普通消息和私聊消息先进入待调度队列，"
        "再由 MessageWorker 检查文本、修改 sender 并生成 outbound JSON。"
        "客户端发送的 sender 不会被直接信任，服务器始终使用当前连接的已登录昵称覆盖。",
        "服务器解析",
    )
    add_code(
        cell,
        anchor,
        "QJsonDocument doc = QJsonDocument::fromJson(line, &parseError);\n"
        "if (!doc.isObject()) return protocolError;\n"
        "QJsonObject message = doc.object();\n"
        "QString type = message.value(\"type\").toString();\n"
        "QString sender = session.nickname; // 服务器覆盖 sender",
    )

    p39 = by_text(cell, "主要代码及运行结果截图", 4)
    anchor = add_image(
        cell,
        p39,
        "05-server-json-log.png",
        "图5  服务器解析登录、广播、私聊和退出 JSON 的日志",
    )

    p40 = by_text(cell, "客户端Json数据解析及用户列表处理")
    anchor = add_body(
        cell,
        p40,
        "客户端解析 login_ok、error、userlist、message、private 和 server_shutdown。"
        "收到 userlist 后替换 QListWidget 的全部内容，不采用增量追加，因此用户加入或退出后不会出现残留。"
        "私聊目标下拉框保留“所有人”，其余选项只来自服务器返回的在线用户列表。",
        "客户端解析",
    )
    add_code(
        cell,
        anchor,
        "if (type == \"userlist\") {\n"
        "    QStringList users;\n"
        "    for (const QJsonValue &v : message.value(\"userlist\").toArray())\n"
        "        users.append(v.toString());\n"
        "    emit userListChanged(users);\n"
        "}",
    )

    p41 = by_text(cell, "主要代码及运行结果截图", 5)
    anchor = add_image(
        cell,
        p41,
        "04-client-user-list-after-logout.png",
        "图6  李梅退出后，其余客户端中的在线用户从三人更新为两人",
    )

    p42 = by_text(cell, "处理客户退出及多客户端用户列表问题")
    anchor = add_body(
        cell,
        p42,
        "服务器以 m_userSockets（昵称到 Socket）维护唯一在线状态。收到 logout 或 disconnected 时，"
        "先删除用户映射，再向所有仍在线连接广播完整 userlist，最后释放 Socket。"
        "Socket 断开回调具有会话存在性检查，异常关闭和重复断开不会访问无效连接或导致服务器退出。",
        "退出处理",
    )
    add_code(
        cell,
        anchor,
        "if (wasLoggedIn && m_userSockets.value(nickname) == socket) {\n"
        "    m_userSockets.remove(nickname);\n"
        "    broadcastUserList();\n"
        "    emitOnlineUsers();\n"
        "}\n"
        "socket->deleteLater();",
    )

    p43 = by_text(cell, "主要代码及运行结果截图", 6)
    anchor = add_image(
        cell,
        p43,
        "04-client-user-list-after-logout.png",
        "图7  客户端退出后的在线列表刷新结果",
    )

    p45 = by_text(cell, "提交github上与实验4相关日志")
    anchor = add_body(
        cell,
        p45,
        "实验四代码位于 GitHub 仓库的 experiment4_multithread_chat 目录。当前功能提交为：",
        "提交记录",
    )
    add_code(
        cell,
        anchor,
        "25f86fe  feat: implement multithreaded chat server and clients",
    )

    p47 = by_text(
        cell,
        "录制测试视频，以附件形式提交到作业系统。视频应至少展示3个客户端同时在线、广播消息、"
        "客户端加入/退出后的用户列表变化，以及1个断线或异常场景；选做功能完成的也应在视频中演示，"
        "同时简要展示Git提交历史。",
    )
    anchor = add_body(
        cell,
        p47,
        "测试视频按 docs/视频录制时间点.txt 录制，计划时长约 2 分 50 秒，"
        "连续展示三个客户端、广播、私聊、用户退出、重复昵称、服务器日志、服务器停止和重连。",
        "视频内容",
    )
    anchor = add_body(
        cell,
        anchor,
        "Qt Test 连续运行 3 轮均通过。测试验证了半包/粘包、昵称和消息校验、三个客户端在线、"
        "广播仅收到一次、私聊仅双方收到、主动退出、重复昵称、非法 JSON、30 条快速消息无遗漏、"
        "服务器停止通知和重新连接。",
        "测试结果",
    )

    p49 = by_text(
        cell,
        "出错分析，如何解决的，本次实验总结。结合AI辅助开发过程，说明AI生成的网络或多线程代码如何被验证，"
        "重点总结并发、断线处理、线程安全或界面响应方面发现的问题及自己的修改。",
    )
    anchor = add_body(
        cell,
        p49,
        "本次实验将 Socket 生命周期固定在主线程，把 JSON 消息处理放入 worker 线程，把文件日志写入放入 "
        "QThread 子类。这样既避免跨线程操作 QTcpSocket，也保证界面线程不执行文件写入和消息验证。",
        "并发总结",
    )
    anchor = add_body(
        cell,
        anchor,
        "快速发送测试暴露了仅用 tryAcquire() 会拒绝消息的问题，最终采用“许可信号量 + 主线程待调度队列”"
        "方案，在保持并发上限的同时不丢失消息。私聊由服务器将 sender 强制设为当前登录昵称，"
        "目标用户和发送者各收到一份，其他在线用户不接收。",
        "问题修复",
    )
    anchor = add_body(
        cell,
        anchor,
        "AI 辅助给出了线程、信号量和 JSON 协议草案，但代码通过 Qt Test 进行并发、异常和重连验证后才确定。"
        "服务器日志同时显示连接线程和 worker 线程标识，可结合测试结果确认线程职责与跨线程数据路径。",
        "验证总结",
    )


def validate_screenshots() -> None:
    required = [
        "01-client-login.png",
        "02-client-group-chat.png",
        "03-client-private-chat.png",
        "04-client-user-list-after-logout.png",
        "05-server-json-log.png",
    ]
    missing = [name for name in required if not (SCREENSHOTS / name).exists()]
    if missing:
        raise FileNotFoundError("Missing screenshots: " + ", ".join(missing))


def main() -> None:
    validate_screenshots()
    if not SOURCE.exists():
        raise FileNotFoundError(SOURCE)

    document = Document(SOURCE)
    fill_cover(document)
    fill_body(document)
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
