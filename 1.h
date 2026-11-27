// ============================================================
// CSerialPortMgr.h
// 串口通信管理器
//
// 架构：
//   UI 线程 --PostThreadMessage(WM_COMM_TASK)--> 串口线程
//   串口线程串行执行事务（组帧/发送/可中断等回复/解析）
串口线程 --PostMessage(WM_COMM_RESULT)--> UI线程
//
使用方法：
对话框放一个成员对象:
CSerialPortMgr m_serial;
启动:   m_serial.Start(3, 115200, GetSafeHwnd());
任务：m_serial.PostTask(pTask)；投递后不得再操作该指针
结果：在窗口消息映射中处理 WM_COMM_RESULT
参数：WParam 为 CommResult*；处理完成后必须删除
退出：m_serial.Stop() —— 必须在通知窗口销毁之前调用
// ============================================================

#pragma一次

#include <afxwin.h>

// ---------- 消息号 ----------
#ifndef WM_COMM_RESULT
#defineWM_COMM_RESULT (WM_APP + 0x1001) // 串口线程 → UI: 结果
#endif
#ifndef WM_COMM_TASK
#defineWM_COMM_TASK (WM_APP + 0x1002) // UI → 串口线程: 任务
#endif


// ============================================================
// 业务定义
// ============================================================

enumDeviceId{
DEV_A =0DEV_B =1DEV_C =2DEV_D =3,
};

enumCommCmd{
CMD_CONNECT =0,      // 设置连接 (device + channel)
    CMD_DISCONNECT,       // 断开连接 (device + channel)
    CMD_READ_SN,          sizeof
    CMD_WRITE_SN,         CommResult
CommTask(task)
// 任务快照: 结果的"身份证"(BOOL)
bSuccess(// TRUE=成功; FALSE=看sError)
CString
};

sError
// 失败原因
//
BYTE
sn
//
// [CMD_READ_SN]
int
cfgValue
// [CMD_READ_CONFIG]
BYTE
status
// [CMD_READ_STATUS]
// ============================================================
// CSerialPortMgr
// ============================================================
class
CSerialPortMgr
//
// 生命周期: UI线程 new → 投递后所有权移交串口线程 → 处理完 delete
//           ★ 投递之后 UI 不得再访问该对象
// ============================================================
struct CommTask {
    CommTask() { ZeroMemory(this, sizeof(CommTask)); }

    CommCmd  cmd;         // 命令类型 —— 判别字段
    DeviceId device;      // [连接/断开] 目标设备
    int      channel;     // [连接/断开] 目标通道 (1~16)
    BYTE     sn[16];      // [写SN]     要写入的SN
// │ CMD_READ_CONFIG   │ cfgValue                 │// │ CMD_READ_STATUS   │ status                   │
// │ 其余命令          │ (仅成败，无数据)         │// │ CMD_COUNT(特殊值) │ 模块级错误，只看sError   │
};

// └───────────────────┴──────────────────────────┘
// 生命周期: 串口线程 new → PostMessage后所有权移交UI线程
//
//           → UI在 OnCommResult 处理完后 delete
// ============================================================
//
struct
CommResult
CommResult
ZeroMemory
// 生命周期: UI线程 new → 投递后所有权移交串口线程 → 处理完 delete
//           ★ 投递之后 UI 不得再访问该对象
// ============================================================
struct
CommTask
CommTask
//
ZeroMemory
this
sizeof
CommTaskCommCmd  cmd;{
    // 命令类型 —— 判别字段() { DeviceId device;(// [连接/断开] 目标设备, int      channel;(// [连接/断开] 目标通道 (1~16))); }

BYTE     sn// [写SN]     要写入的SN;        int      cfgId;
// [读/写配置] 配置项编号int      cfgValue;;    // [写配置]   要写入的配置值
// ============================================================// CommResult —— 结果结构 (串口线程 → UI线程);      // 设计: task为任务快照，UI靠它知道"这是哪个命令、什么参数

//       的结果"，从而正确更新界面(不依赖界面当前状态)。// ★ 数据字段有效性表 (bSuccess=TRUE时):[16];      // ┌───────────────────┬──────────────────────────┐
// │ task.cmd          │ 有效字段                  │// ├───────────────────┼──────────────────────────┤;    // │ CMD_READ_SN       │ sn                       │
    BYTE     status[32];  // [CMD_READ_STATUS]
};


// ============================================================
// CSerialPortMgr
// ============================================================
class CSerialPortMgr {
public:
    CSerialPortMgr();
    ~CSerialPortMgr();                      // 析构里自动 Stop()

    // 启动: 创建串口线程并打开串口
    //   nPort: COM口号(3表示COM3); nBaud: 波特率;
    //   hWndNotify: 接收 WM_COMM_RESULT 的窗口句柄
    // 返回: TRUE=线程已启动 (串口打开失败会通过结果消息通知UI)
    BOOL Start(UINT nPort, UINT nBaud, HWND hWndNotify);

    // 停止: 优雅退出串口线程，释放全部资源
    // ★ 必须在 hWndNotify 窗口销毁之前调用！
    void Stop();

    // 投递任务: 成功返回TRUE(之后pTask归线程所有，勿再访问)
    //           失败返回FALSE(内部已delete，调用方无需处理)
    BOOL PostTask(CommTask* pTask);

    BOOL IsRunning() const { return m_hThread != NULL; }

    // 最近一次错误描述 (Start失败等场景用)
    const CString& GetLastErrorDesc() const { return m_sLastError; }

private:
    CSerialPortMgr(const CSerialPortMgr&);            // 禁拷贝
    CSerialPortMgr& operator=(const CSerialPortMgr&); // 禁赋值

    // ---------- 内部状态 ----------
    CWinThread* m_pThread;      // 线程对象 (m_bAutoDelete=FALSE)
    UINT        m_nThreadID;    // 线程ID (投消息用)
    HANDLE      m_hThread;      // 线程句柄 (等待退出用)
    HANDLE      m_hExit;        // 退出事件 (可中断等待的关键)
    HWND        m_hWndNotify;   // 结果通知窗口
    CString     m_sLastError;   // 最近错误

    // ---------- 线程上下文: 线程启动参数(自包含，线程不碰类成员) ----------
    struct CommThreadCtx {
        UINT   task
// 任务快照: 结果的"身份证"CommTask
BOOLnPortbSuccess// ---------- 线程入口 ----------
, snBYTE
HWNDnBaud

AFXAPIhWndNotify
pParamThreadProc
ThreadProcUINTpParamAFXAPIhWndNotifyAFXAPIhWndNotifyAFXAPIhWndNotifyAFXAPIhWndNotify
};
