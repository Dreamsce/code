// ============================================================
// CSerialPortMgr.cpp
// ============================================================

#include "stdafx.h"
#include "CSerialPortMgr.h"


// ============================================================
// 协议相关常量 —— ★★★ 按你的单片机协议修改这里 ★★★
// ============================================================
namespace Protocol {

    const BYTE FRAME_HEAD   = 0xAA;    // 帧头(示例)

    const BYTE CMD_CONNECT      = 0x01;   // 命令码(示例)
    const BYTE CMD_DISCONNECT   = 0x02;
    const BYTE CMD_READ_SN      = 0x03;
    const BYTE CMD_WRITE_SN     = 0x04;
    const BYTE CMD_READ_CONFIG  = 0x05;
    const BYTE CMD_WRITE_CONFIG = 0x06;
    const BYTE CMD_READ_STATUS  = 0x07;

    const BYTE ACK_OK    = 0x01;    // 回复中的成功标志
    const BYTE ACK_FAIL  = 0x00;

    // 各命令期望的回复总字节数 (含帧头/校验)
    // ★ 最大一帧决定 DoTransaction 里 rx[] 的尺寸
    const int  RXLEN_SIMPLE  = 4;    // [帧头][命令码][OK][校验]
    const int  RXLEN_READSN  = 20;   // [帧头][命令码][SN×16][OK][校验]
    const int  RXLEN_RDCFG   = 7;    // [帧头][命令码][cfgId][值][OK][校验]
    const int  RXLEN_STATUS  = 36;   // [帧头][命令码][状态×32][校验]

    // 校验 (示例: 累加和。用CRC则整体替换此函数)
    inline BYTE Checksum(const BYTE* p, int len) {
        BYTE s = 0;
        for (int i = 0; i < len; i++) s = (BYTE)(s + p[i]);
        return s;
    }
} // namespace Protocol


// ============================================================
// 文件内部函数
// ============================================================
static BOOL DoTransaction(HANDLE hComm, HANDLE hExit,
                          const CommTask& task, CommResult& result);
static BOOL WaitResponse(HANDLE hComm, HANDLE hExit,
                         BYTE* rx, int rxNeed, DWORD dwTimeout);
static BOOL SendFrame(HANDLE hComm, const BYTE* tx, int txLen, CString& sErr);
static void NotifyUI(HWND hWndUI, const CommResult& result);

// 线程上下文: 线程启动参数(自包含，线程不碰类的成员)
struct CommThreadCtx {
    UINT   nPort;        // COM口号
    UINT   nBaud;        // 波特率
    HWND   hWndUI;       // 结果通知窗口
    HANDLE hExit;        // 退出事件
};


// ============================================================
// 构造 / 析构
// ============================================================
CSerialPortMgr::CSerialPortMgr()
    : m_pThread(NULL)
    , m_nThreadID(0)
    , m_hThread(NULL)
    , m_hExit(NULL)
    , m_hWndNotify(NULL)
{
}

CSerialPortMgr::~CSerialPortMgr()
{
    Stop();
}


// ============================================================
// Start
// ============================================================
BOOL CSerialPortMgr::Start(UINT nPort, UINT nBaud, HWND hWndNotify)
{
    if (m_hThread != NULL)
        return TRUE;                      // 已在运行

    m_hWndNotify = hWndNotify;
    m_sLastError.Empty();

    // 退出事件 (手动复位，Stop时点亮)
    m_hExit = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (m_hExit == NULL) {
        m_sLastError = _T("创建退出事件失败");
        return FALSE;
    }

    // 线程上下文
    CommThreadCtx* pCtx = new CommThreadCtx();
    pCtx->nPort   = nPort;
    pCtx->nBaud   = nBaud;
    pCtx->hWndUI  = hWndNotify;
    pCtx->hExit   = m_hExit;

    // 挂起方式创建，便于安全获取句柄和控制自动删除
    m_pThread = AfxBeginThread(CommThreadProc, (LPVOID)pCtx,
                               0, 0, CREATE_SUSPENDED);
    if (m_pThread == NULL) {
        m_sLastError = _T("创建串口线程失败");
        delete pCtx;
        CloseHandle(m_hExit); m_hExit = NULL;
        return FALSE;
    }

    m_pThread->m_bAutoDelete = FALSE;    // ★ 必须FALSE，Stop时句柄才有效
    m_nThreadID = m_pThread->m_nThreadID;
    m_hThread   = m_pThread->m_hThread;

    m_pThread->ResumeThread();
    return TRUE;
}


// ============================================================
// Stop: ①点亮退出灯 → ②发WM_QUIT → ③等收队 → ④兜底 → ⑤清理
// ============================================================
void CSerialPortMgr::Stop()
{
    if (m_hThread == NULL) {
        if (m_hExit) { CloseHandle(m_hExit); m_hExit = NULL; }
        return;
    }

    if (m_hExit) SetEvent(m_hExit);       // ① 线程任何等待瞬间被唤醒

    PostThreadMessage(m_nThreadID, WM_QUIT, 0, 0);   // ② 唤醒空闲消息循环

    DWORD dw = WaitForSingleObject(m_hThread, 1000); // ③ 等收队

    if (dw != WAIT_OBJECT_0) {            // ④ 兜底强杀(目标是永远走不到)
        TRACE(_T("CSerialPortMgr: 线程未在1秒内退出，强制终止\n"));
        TerminateThread(m_hThread, 1);
        WaitForSingleObject(m_hThread, 500);
    }

    // ⑤ 清理
    CloseHandle(m_hThread);
    delete m_pThread;
    m_pThread = NULL;
    m_nThreadID = 0;
    m_hThread = NULL;
    m_hWndNotify = NULL;

    if (m_hExit) { CloseHandle(m_hExit); m_hExit = NULL; }
}


// ============================================================
// PostTask
// ============================================================
BOOL CSerialPortMgr::PostTask(CommTask* pTask)
{
    if (pTask == NULL)
        return FALSE;

    if (m_hThread == NULL || m_hExit == NULL) {
        delete pTask;                     // 线程未运行，自己回收
        return FALSE;
    }

    if (!::PostThreadMessage(m_nThreadID, WM_COMM_TASK, (WPARAM)pTask, 0)) {
        delete pTask;                     // 投递失败(队列满/线程亡)，自己回收
        return FALSE;
    }
    return TRUE;                          // 所有权移交串口线程
}


// ============================================================
// 串口线程主体
// ============================================================
UINT AFXAPI CommThreadProc(LPVOID pParam)
{
    CommThreadCtx* pCtx = (CommThreadCtx*)pParam;
    HANDLE hExit  = pCtx->hExit;
    HWND   hWndUI = pCtx->hWndUI;

    // ---------- 打开串口 (重叠模式) ----------
    CString sPort;
    sPort.Format(_T("\\\\.\\COM%d"), pCtx->nPort);   // >COM9 需要此前缀

    HANDLE hComm = CreateFile(sPort,
                              GENERIC_READ | GENERIC_WRITE,
                              0, NULL, OPEN_EXISTING,
                              FILE_FLAG_OVERLAPPED,    // ★ 重叠I/O
                              NULL);
    if (hComm == INVALID_HANDLE_VALUE) {
        if (::IsWindow(hWndUI)) {
            CommResult* pR = new CommResult();
            pR->task.cmd = CMD_COUNT;     // 模块级错误
            pR->bSuccess = FALSE;
            pR->sError.Format(_T("COM%d 打开失败 (错误码%u)"),
                              pCtx->nPort, GetLastError());
            ::PostMessage(hWndUI, WM_COMM_RESULT, (WPARAM)pR, 0);
        }
        delete pCtx;                      // 上下文回收
        return 1;
    }

    // ---------- 串口参数 ----------
    DCB dcb;
    ZeroMemory(&dcb, sizeof(DCB));
    dcb.DCBlength = sizeof(DCB);
    dcb.BaudRate  = pCtx->nBaud;
    dcb.ByteSize  = 8;
    dcb.Parity    = NOPARITY;
    dcb.StopBits  = ONESTOPBIT;
    SetCommState(hComm, &dcb);

    COMMTIMEOUTS cto;                     // 全零: 超时由WaitResponse自己控制
    ZeroMemory(&cto, sizeof(COMMTIMEOUTS));
    SetCommTimeouts(hComm, &cto);

    SetupComm(hComm, 4096, 4096);
    PurgeComm(hComm, PURGE_RXCLEAR | PURGE_TXCLEAR);

    delete pCtx;                          // 参数已用完，尽早回收

    // ---------- 消息主循环 ----------
    MSG  msg;
    BOOL bQuit = FALSE;

    while (!bQuit) {
        // 同时等: [退出事件] + [任意线程消息]
        // 空闲挂起不耗CPU；任务来了自动醒；退出灯亮立即醒
        DWORD dw = MsgWaitForMultipleObjects(1, &hExit, FALSE,
                                             INFINITE, QS_ALLINPUT);
        if (dw == WAIT_OBJECT_0)
            break;                        // 退出事件

        // 处理当前积压的所有消息
        while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) {
                bQuit = TRUE;
                break;
            }
            if (msg.message != WM_COMM_TASK)
                continue;                 // 无关消息丢弃

            CommTask* pTask = (CommTask*)msg.wParam;
            if (pTask == NULL)
                continue;

            // ★ 核心事务: 组帧 → 发送 → 等回复 → 解析
            //   任务上下文全程在栈上，回复天然属于本任务
            CommResult result;
            result.task = *pTask;
            DoTransaction(hComm, hExit, *pTask, result);

            NotifyUI(hWndUI, result);     // ★ 结果回UI

            delete pTask;                 // 任务使命完成

            if (WaitForSingleObject(hExit, 0) == WAIT_OBJECT_0)
                break;                    // 每个事务后查退出灯
        }
    }

    // ---------- 收尾: 清空队列残留任务 ----------
    while (PeekMessage(&msg, NULL, WM_COMM_TASK, WM_COMM_TASK, PM_REMOVE))
        delete (CommTask*)msg.wParam;

    CloseHandle(hComm);
    TRACE(_T("CSerialPortMgr: 串口线程正常退出\n"));
    return 0;
}


// ============================================================
// NotifyUI: 结果回投 (窗口死了不投、不泄漏)
// ============================================================
static void NotifyUI(HWND hWndUI, const CommResult& result)
{
    if (!::IsWindow(hWndUI))
        return;

    CommResult* pR = new CommResult(result);   // 拷贝到堆
    if (!::PostMessage(hWndUI, WM_COMM_RESULT, (WPARAM)pR, 0)) {
        delete pR;                        // 投递失败自回收
    }
}


// ============================================================
// DoTransaction: 组帧 → 发送 → 可中断等回复 → 校验 → 解析
// ============================================================
static BOOL DoTransaction(HANDLE hComm, HANDLE hExit,
                          const CommTask& task, CommResult& result)
{
    BYTE  tx[64];
    int   txLen   = 0;
    int   rxNeed  = 0;
    DWORD dwTimeout = 300;

    // ---------- ① 组帧 ★★★ 协议核心，按实际修改 ★★★ ----------
    using namespace Protocol;
    tx[0] = FRAME_HEAD;

    switch (task.cmd) {
    case CMD_CONNECT:
    case CMD_DISCONNECT:
        tx[1] = (BYTE)task.device;
        tx[2] = (BYTE)task.channel;
        tx[3] = (task.cmd == CMD_CONNECT) ? CMD_CONNECT : CMD_DISCONNECT;
        txLen = 4;
        rxNeed = RXLEN_SIMPLE;
        dwTimeout = 800;                  // 继电器类动作慢，超时给足
        break;

    case CMD_READ_SN:
        tx[1] = CMD_READ_SN;
        txLen = 2;
        rxNeed = RXLEN_READSN;
        break;

    case CMD_WRITE_SN:
        tx[1] = CMD_WRITE_SN;
        memcpy(tx + 2, task.sn, 16);
        txLen = 18;
        rxNeed = RXLEN_SIMPLE;
        break;

    case CMD_READ_CONFIG:
        tx[1] = CMD_READ_CONFIG;
        tx[2] = (BYTE)task.cfgId;
        txLen = 3;
        rxNeed = RXLEN_RDCFG;
        break;

    case CMD_WRITE_CONFIG:
        tx[1] = CMD_WRITE_CONFIG;
        tx[2] = (BYTE)task.cfgId;
        tx[3] = (BYTE)task.cfgValue;
        txLen = 4;
        rxNeed = RXLEN_SIMPLE;
        break;

    case CMD_READ_STATUS:
        tx[1] = CMD_READ_STATUS;
        txLen = 2;
        rxNeed = RXLEN_STATUS;
        break;

    default:
        result.sError = _T("未知命令类型");
        return FALSE;
    }

    tx[txLen] = Checksum(tx, txLen);      // 补校验(帧尾)
    txLen++;

    // ---------- ② 清残留 + 发送 ----------
    PurgeComm(hComm, PURGE_RXCLEAR);      // 挤掉上次超时留的垃圾字节

    CString sErr;
    if (!SendFrame(hComm, tx, txLen, sErr)) {
        result.sError = sErr;
        return FALSE;
    }

    // ---------- ③ 等回复 (可被退出事件打断) ----------
    BYTE rx[128] = { 0 };                 // ★ 尺寸 ≥ 最大回复帧总长
    if (!WaitResponse(hComm, hExit, rx, rxNeed, dwTimeout)) {
        result.sError = _T("等待回复超时");
        return FALSE;
    }

    // ---------- ④ 校验回复 ----------
    if (rx[0] != FRAME_HEAD) {
        result.sError = _T("回复帧头错误");
        return FALSE;
    }
    if (rx[rxNeed - 1] != Checksum(rx, rxNeed - 1)) {
        result.sError = _T("回复校验错误");
        return FALSE;
    }

    // ---------- ⑤ 解析回复 ★★★ 协议核心，按实际修改 ★★★ ----------
    switch (task.cmd) {
    case CMD_READ_SN:
        memcpy(result.sn, rx + 2, 16);
        return (rx[18] == ACK_OK);

    case CMD_READ_CONFIG:
        result.cfgValue = rx[3];
        return (rx[5] == ACK_OK);

    case CMD_READ_STATUS:
        memcpy(result.status, rx + 2, 32);
        return TRUE;

    default:                              // 简单命令: [帧头][命令码][OK][校验]
        return (rx[2] == ACK_OK);
    }
}


// ============================================================
// SendFrame: 发送一帧 (重叠写)
// ============================================================
static BOOL SendFrame(HANDLE hComm, const BYTE* tx, int txLen, CString& sErr)
{
    OVERLAPPED ov = { 0 };
    ov.hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);
    if (ov.hEvent == NULL) {
        sErr = _T("创建发送事件失败");
        return FALSE;
    }

    DWORD dwWritten = 0;
    BOOL  bOK = WriteFile(hComm, tx, txLen, &dwWritten, &ov);

    if (!bOK && GetLastError() == ERROR_IO_PENDING) {
        if (WaitForSingleObject(ov.hEvent, 1000) != WAIT_OBJECT_0) {
            CancelIo(hComm);
            CloseHandle(ov.hEvent);
            sErr = _T("发送超时");
            return FALSE;
        }
    }

    GetOverlappedResult(hComm, &ov, &dwWritten, FALSE);
    CloseHandle(ov.hEvent);

    if (dwWritten != (DWORD)txLen) {
        sErr = _T("发送字节数不完整");
        return FALSE;
    }
    return TRUE;
}


// ============================================================
// WaitResponse: 可中断等待回复
//   同时盯 [串口数据到达] 和 [退出事件]，流式累加凑够 rxNeed
// ============================================================
static BOOL WaitResponse(HANDLE hComm, HANDLE hExit,
                         BYTE* rx, int rxNeed, DWORD dwTimeout)
{
    OVERLAPPED ov = { 0 };
    ov.hEvent = CreateEvent(NULL, FALSE, FALSE, NULL);   // 自动复位
    if (ov.hEvent == NULL)
        return FALSE;

    DWORD dwTotal = 0;
    DWORD dwStart = GetTickCount();
    BOOL  bResult = FALSE;

    while (dwTotal < (DWORD)rxNeed) {
        DWORD dwElapsed = GetTickCount() - dwStart;
        if (dwElapsed >= dwTimeout)
            break;                        // 总超时

        DWORD n = 0;
        if (!ReadFile(hComm, rx + dwTotal, rxNeed - dwTotal, &n, &ov)
            && GetLastError() == ERROR_IO_PENDING) {

            HANDLE hWaits[2] = { ov.hEvent, hExit };
            DWORD dw = WaitForMultipleObjects(2, hWaits, FALSE,
                                              dwTimeout - dwElapsed);

            if (dw == WAIT_OBJECT_0 + 1) {
                CancelIo(hComm);          // ★ 退出灯亮: 立即放弃本事务
                goto _cleanup;
            }
            if (dw != WAIT_OBJECT_0)
                break;                    // 超时
        }

        if (!GetOverlappedResult(hComm, &ov, &n, FALSE)) {
            if (GetLastError() == ERROR_OPERATION_ABORTED)
                goto _cleanup;            // 被CancelIo打断
            break;                        // 串口错误
        }
        dwTotal += n;
    }

    bResult = (dwTotal >= (DWORD)rxNeed);

_cleanup:
    CloseHandle(ov.hEvent);
    return bResult;
}
