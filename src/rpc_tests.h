/* Exercise Discord framing against a local, simulated named pipe. */
static void test_pipe_write(HANDLE h, DWORD op, const char *body) {
    DWORD header[2] = {op, (DWORD)strlen(body)}, n = 0;
    assert(WriteFile(h, header, 8, &n, NULL) && n == 8);
    assert(WriteFile(h, body, header[1], &n, NULL) && n == header[1]);
}
static DWORD WINAPI test_rpc_server(void *arg) {
    HANDLE h = (HANDLE)arg;
    BOOL connected = ConnectNamedPipe(h, NULL);
    assert(connected || GetLastError() == ERROR_PIPE_CONNECTED);
    DWORD header[2], n = 0; char body[512];
    assert(ReadFile(h, header, 8, &n, NULL) && n == 8 && header[0] == 1 && header[1] < sizeof body);
    assert(ReadFile(h, body, header[1], &n, NULL) && n == header[1]);
    test_pipe_write(h, 1, "{\"cmd\":\"DISPATCH\",\"evt\":\"READY\"}");
    test_pipe_write(h, 3, "{}");
    assert(ReadFile(h, header, 8, &n, NULL) && n == 8 && header[0] == 4 && header[1] < sizeof body);
    assert(ReadFile(h, body, header[1], &n, NULL) && n == header[1]);
    test_pipe_write(h, 1, "{\"cmd\":\"SET_ACTIVITY\",\"nonce\":\"42\",\"evt\":null}");
    return 0;
}
static void test_rpc_frames(void) {
    wchar_t path[100];
    swprintf_s(path, 100, L"\\\\.\\pipe\\presence-test-%lu", GetCurrentProcessId());
    HANDLE server = CreateNamedPipeW(path, PIPE_ACCESS_DUPLEX, PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
                                     1, 4096, 4096, 0, NULL);
    assert(server != INVALID_HANDLE_VALUE);
    HANDLE thread = CreateThread(NULL, 0, test_rpc_server, server, 0, NULL);
    assert(thread);
    pipe = CreateFileW(path, GENERIC_READ | GENERIC_WRITE, 0, NULL, OPEN_EXISTING, FILE_FLAG_OVERLAPPED, NULL);
    assert(pipe != INVALID_HANDLE_VALUE);
    char reply[512];
    assert(frame(1, "{\"cmd\":\"SET_ACTIVITY\",\"nonce\":\"42\"}", reply, sizeof reply));
    assert(strstr(reply, "SET_ACTIVITY") && strstr(reply, "42"));
    disconnect();
    assert(WaitForSingleObject(thread, 3000) == WAIT_OBJECT_0);
    CloseHandle(thread); CloseHandle(server);
}
