# Qt 多线程多用户聊天室

实验四项目，使用 Qt Widgets、Qt Network、Qt Test、线程、信号槽和信号量实现。

## 功能

- TCP 服务器/多客户端模型
- 换行分隔的 UTF-8 JSON 协议，正确处理半个数据包与粘包
- 客户端登录、重复昵称检查、在线用户列表和退出处理
- 聊天室广播，每条消息只发送一次
- 客户端之间私聊，私聊消息由服务器定向中转
- 服务器停止通知、客户端异常断开与重新连接
- 一个 `QThread` 子类负责异步写日志
- 一个 `QObject` 工作对象通过 `moveToThread()` 在后台线程验证并生成消息
- `QSemaphore` 限制后台任务并发数，额外任务在服务器队列中等待而不丢弃
- 服务端 Socket 始终由主线程读写，工作线程只处理 JSON 数据
- 自动化并发测试和界面截图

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

## 运行

1. 运行 `build/chatserver/ChatServer.exe`，点击“启动服务器”，默认监听 `127.0.0.1:45454`。
2. 多次运行 `build/chatclient/ChatClient.exe`。
3. 每个客户端填写相同 IP、端口和不同昵称后登录。
4. “发送给”选择“所有人”可广播；选择具体昵称可私聊。

服务器日志同时显示在界面并写入应用数据目录中的每日日志文件。

