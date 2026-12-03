// https://learn.microsoft.com/en-us/windows/win32/services/installing-a-service

#include "pch.h"
#include "Common.h"

#include <iostream>
#include <Windows.h>
#include <strsafe.h>
#include <vector>

bool MyCreateServiceW(LPCWSTR serviceName, LPCWSTR displayName, LPCWSTR binaryPath)
{
    SC_HANDLE schSCManager;
    SC_HANDLE schService;

    // Get a handle to the SCM database. 
    schSCManager = OpenSCManagerW(
        NULL,                    // local computer
        NULL,                    // ServicesActive database 
        SC_MANAGER_ALL_ACCESS);  // full access rights 

    if (NULL == schSCManager)
    {
        WcaLog(LOGMSG_STANDARD, "OpenSCManager failed (%d)\n", GetLastError());
        return false;
    }

    // Create the service
    schService = CreateServiceW(
        schSCManager,              // SCM database 
        serviceName,               // name of service 
        displayName,               // service name to display 
        SERVICE_ALL_ACCESS,        // desired access 
        SERVICE_WIN32_OWN_PROCESS, // service type 
        SERVICE_AUTO_START,        // start type 
        SERVICE_ERROR_NORMAL,      // error control type 
        binaryPath,                // path to service's binary 
        NULL,                      // no load ordering group 
        NULL,                      // no tag identifier 
        NULL,                      // no dependencies 
        NULL,                      // LocalSystem account 
        NULL);                     // no password 
    if (schService == NULL)
    {
        WcaLog(LOGMSG_STANDARD, "CreateService failed (%d)\n", GetLastError());
        CloseServiceHandle(schSCManager);
        return false;
    }
    else
    {
        WcaLog(LOGMSG_STANDARD, "Service installed successfully\n");
    }

    CloseServiceHandle(schService);
    CloseServiceHandle(schSCManager);
    return true;
}

bool MyServiceMatchesBinaryW(LPCWSTR serviceName, LPCWSTR binaryPath)
{
    SC_HANDLE manager = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (!manager) {
        return false;
    }
    SC_HANDLE service = OpenServiceW(manager, serviceName, SERVICE_QUERY_CONFIG);
    bool matches = false;
    if (service) {
        DWORD bytesNeeded = 0;
        QueryServiceConfigW(service, NULL, 0, &bytesNeeded);
        if (GetLastError() == ERROR_INSUFFICIENT_BUFFER && bytesNeeded) {
            std::vector<BYTE> buffer(bytesNeeded);
            auto config = reinterpret_cast<QUERY_SERVICE_CONFIGW*>(buffer.data());
            matches = QueryServiceConfigW(service, config, bytesNeeded, &bytesNeeded)
                && config->dwServiceType == SERVICE_WIN32_OWN_PROCESS
                && config->lpBinaryPathName
                && _wcsicmp(config->lpBinaryPathName, binaryPath) == 0;
        }
        CloseServiceHandle(service);
    }
    CloseServiceHandle(manager);
    return matches;
}

bool MyDeleteServiceW(LPCWSTR serviceName)
{
    SC_HANDLE hSCManager = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (hSCManager == NULL) {
        WcaLog(LOGMSG_STANDARD, "Failed to open Service Control Manager, error: 0x%02X", GetLastError());
        return false;
    }

    SC_HANDLE hService = OpenServiceW(hSCManager, serviceName, SERVICE_STOP | DELETE);
    if (hService == NULL) {
        WcaLog(LOGMSG_STANDARD, "Failed to open service: %ls, error: 0x%02X", serviceName, GetLastError());
        CloseServiceHandle(hSCManager);
        return false;
    }

    SERVICE_STATUS serviceStatus;
    if (ControlService(hService, SERVICE_CONTROL_STOP, &serviceStatus)) {
        WcaLog(LOGMSG_STANDARD, "Stopping service: %ls", serviceName);
    }

    bool success = DeleteService(hService);
    if (!success) {
        WcaLog(LOGMSG_STANDARD, "Failed to delete service: %ls, error: 0x%02X", serviceName, GetLastError());
    }

    CloseServiceHandle(hService);
    CloseServiceHandle(hSCManager);

    return success;
}

bool MyStartServiceW(LPCWSTR serviceName)
{
    SC_HANDLE hSCManager = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (hSCManager == NULL) {
        WcaLog(LOGMSG_STANDARD, "Failed to open Service Control Manager, error: 0x%02X", GetLastError());
        return false;
    }

    SC_HANDLE hService = OpenServiceW(hSCManager, serviceName, SERVICE_START);
    if (hService == NULL) {
        WcaLog(LOGMSG_STANDARD, "Failed to open service: %ls, error: 0x%02X", serviceName, GetLastError());
        CloseServiceHandle(hSCManager);
        return false;
    }

    bool success = StartServiceW(hService, 0, NULL);
    if (!success && GetLastError() == ERROR_SERVICE_ALREADY_RUNNING) {
        success = true;
    }
    if (!success) {
        WcaLog(LOGMSG_STANDARD, "Failed to start service: %ls, error: 0x%02X", serviceName, GetLastError());
    }

    CloseServiceHandle(hService);
    CloseServiceHandle(hSCManager);

    return success;
}

bool MyConfigureServiceRecoveryW(LPCWSTR serviceName)
{
    SC_HANDLE hSCManager = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (hSCManager == NULL) {
        WcaLog(LOGMSG_STANDARD, "Failed to open Service Control Manager for recovery configuration, error: 0x%02X", GetLastError());
        return false;
    }

    SC_HANDLE hService = OpenServiceW(
        hSCManager, serviceName, SERVICE_CHANGE_CONFIG | SERVICE_START);
    if (hService == NULL) {
        WcaLog(LOGMSG_STANDARD, "Failed to open service for recovery configuration: %ls, error: 0x%02X", serviceName, GetLastError());
        CloseServiceHandle(hSCManager);
        return false;
    }

    // Terminal SC_ACTION_NONE bounds retries: Windows repeats the last action
    // in the array for all subsequent failures within dwResetPeriod.
    SC_ACTION actions[4] = {
        { SC_ACTION_RESTART, 30000 },
        { SC_ACTION_RESTART, 60000 },
        { SC_ACTION_RESTART, 300000 },
        { SC_ACTION_NONE, 0 },
    };
    SERVICE_FAILURE_ACTIONSW failureActions = {};
    failureActions.dwResetPeriod = 86400;
    failureActions.cActions = ARRAYSIZE(actions);
    failureActions.lpsaActions = actions;

    BOOL success = ChangeServiceConfig2W(
        hService, SERVICE_CONFIG_FAILURE_ACTIONS, &failureActions);
    if (!success) {
        WcaLog(LOGMSG_STANDARD, "Failed to set service recovery actions: %ls, error: 0x%02X", serviceName, GetLastError());
    }
    else {
        SERVICE_FAILURE_ACTIONS_FLAG failureActionsFlag = {};
        failureActionsFlag.fFailureActionsOnNonCrashFailures = TRUE;
        success = ChangeServiceConfig2W(
            hService, SERVICE_CONFIG_FAILURE_ACTIONS_FLAG, &failureActionsFlag);
        if (!success) {
            WcaLog(LOGMSG_STANDARD, "Failed to enable service recovery for non-crash failures: %ls, error: 0x%02X", serviceName, GetLastError());
        }
    }

    CloseServiceHandle(hService);
    CloseServiceHandle(hSCManager);
    return success;
}

bool WaitForServiceRunningW(LPCWSTR serviceName, DWORD timeoutMs)
{
    const ULONGLONG deadline = GetTickCount64() + timeoutMs;
    do {
        if (IsServiceRunningW(serviceName)) {
            return true;
        }
        Sleep(250);
    } while (GetTickCount64() < deadline);
    return IsServiceRunningW(serviceName);
}

bool MyStopServiceW(LPCWSTR serviceName)
{
    SC_HANDLE hSCManager = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (hSCManager == NULL) {
        WcaLog(LOGMSG_STANDARD, "Failed to open Service Control Manager");
        return false;
    }

    SC_HANDLE hService = OpenServiceW(hSCManager, serviceName, SERVICE_STOP);
    if (hService == NULL) {
        WcaLog(LOGMSG_STANDARD, "Failed to open service: %ls", serviceName);
        CloseServiceHandle(hSCManager);
        return false;
    }

    SERVICE_STATUS serviceStatus;
    if (!ControlService(hService, SERVICE_CONTROL_STOP, &serviceStatus)) {
        WcaLog(LOGMSG_STANDARD, "Failed to stop service: %ls", serviceName);
        CloseServiceHandle(hService);
        CloseServiceHandle(hSCManager);
        return false;
    }

    CloseServiceHandle(hService);
    CloseServiceHandle(hSCManager);

    return true;
}

bool QueryServiceStatusExW(LPCWSTR serviceName, SERVICE_STATUS_PROCESS* status)
{
    SC_HANDLE hSCManager = OpenSCManagerW(NULL, NULL, SC_MANAGER_CONNECT);
    if (hSCManager == NULL) {
        WcaLog(LOGMSG_STANDARD, "Failed to open Service Control Manager");
        return false;
    }

    SC_HANDLE hService = OpenServiceW(hSCManager, serviceName, SERVICE_QUERY_STATUS);
    if (hService == NULL) {
        WcaLog(LOGMSG_STANDARD, "Failed to open service: %ls", serviceName);
        CloseServiceHandle(hSCManager);
        return false;
    }

    DWORD bytesNeeded;
    BOOL success = QueryServiceStatusEx(hService, SC_STATUS_PROCESS_INFO, reinterpret_cast<LPBYTE>(status), sizeof(*status), &bytesNeeded);
    if (!success) {
        WcaLog(LOGMSG_STANDARD, "Failed to query service: %ls", serviceName);
    }

    CloseServiceHandle(hService);
    CloseServiceHandle(hSCManager);

    return success;
}

bool IsServiceRunningW(LPCWSTR serviceName)
{
    SERVICE_STATUS_PROCESS serviceStatus = {};
    return QueryServiceStatusExW(serviceName, &serviceStatus) &&
        serviceStatus.dwCurrentState == SERVICE_RUNNING;
}
