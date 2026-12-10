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
    DWORD dwErr = GetLastError();   // ★ 立刻保存错误码，不要二次调用

    // ---- 情况1：WriteFile 直接失败（拔线、句柄失效等，非挂起）----
    if (!bOK && dwErr != ERROR_IO_PENDING) {
        CloseHandle(ov.hEvent);
        sErr.Format(_T("发送失败，错误码=%lu"), dwErr);
        return FALSE;
    }

    // ---- 情况2：I/O 挂起，限时等待 ----
    if (!bOK) {
        if (WaitForSingleObject(ov.hEvent, 1000) != WAIT_OBJECT_0) {
            CancelIoEx(hComm, &ov);   // ★ 只取消这一个 I/O（原代码 CancelIo 会殃及别的 I/O）

            // ★ 核心修复：等"取消"真正落定，内核才不会再写 ov
            // 取消是本地内存操作，通常微秒级就返回
            if (!GetOverlappedResult(hComm, &ov, &dwWritten, TRUE)) {
                // 预期：ERROR_OPERATION_ABORTED，正常走这里
            }

            CloseHandle(ov.hEvent);
            sErr = _T("发送超时");
            return FALSE;
        }
    }

    // ---- 收尾：统一取结果并检查 ----
    BOOL  bRet = GetOverlappedResult(hComm, &ov, &dwWritten, FALSE);
    DWORD dwErr2 = bRet ? 0 : GetLastError();
    CloseHandle(ov.hEvent);

    if (!bRet) {
        sErr.Format(_T("发送出错，错误码=%lu"), dwErr2);  // 拔线时能报出真实原因
        return FALSE;
    }
    if (dwWritten != (DWORD)txLen) {
        sErr = _T("发送字节数不完整");
        return FALSE;
    }
    return TRUE;
}
