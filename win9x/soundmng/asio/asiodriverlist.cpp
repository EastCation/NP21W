/**
 * @file	asiodriverlist.cpp
 * @brief	ASIO ドライバ リスト クラスの動作の定義を行います
 */

#include "compiler.h"
#include "asiodriverlist.h"
#include <shlwapi.h>
#include "asiosdk.h"

#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "advapi32.lib")

/**
 * ドライバを列挙する
 */
void AsioDriverList::EnumerateDrivers()
{
	clear();
	HKEY hAsio = NULL;
	if (::RegOpenKeyEx(HKEY_LOCAL_MACHINE, TEXT("software\\asio"), 0, KEY_ENUMERATE_SUB_KEYS, &hAsio) != ERROR_SUCCESS)
	{
		return;
	}
	for (DWORD dwIndex = 0; ; dwIndex++)
	{
		TCHAR szKeyName[MAX_PATH];
		DWORD cchKeyName = _countof(szKeyName);
		if (::RegEnumKeyEx(hAsio, dwIndex, szKeyName, &cchKeyName, NULL, NULL, NULL, NULL) != ERROR_SUCCESS)
		{
			break;
		}

		AsioDriverInfo info;
		ZeroMemory(&info, sizeof(info));

		HKEY hDrv = NULL;
		if (::RegOpenKeyEx(hAsio, szKeyName, 0, KEY_READ, &hDrv) != ERROR_SUCCESS)
		{
			continue;
		}

		TCHAR szClsId[256];
		DWORD cbClsId = sizeof(szClsId);
		if (::RegQueryValueEx(hDrv, TEXT("clsid"), NULL, NULL, reinterpret_cast<LPBYTE>(szClsId), &cbClsId) != ERROR_SUCCESS)
		{
			::RegCloseKey(hDrv);
			continue;
		}
		if (!FindDrvPath(szClsId, info.szDllPath, _countof(info.szDllPath)))
		{
			::RegCloseKey(hDrv);
			continue;
		}

		CLSID clsid;
		if (CLSIDFromString(szClsId, &clsid) == S_OK)
		{
			info.clsid = clsid;
		}

		DWORD cbName = sizeof(info.szDriverName);
		if (::RegQueryValueEx(hDrv, TEXT("description"), NULL, NULL, reinterpret_cast<LPBYTE>(info.szDriverName), &cbName) != ERROR_SUCCESS)
		{
			::lstrcpyn(info.szDriverName, szKeyName, _countof(info.szDriverName));
		}
		::RegCloseKey(hDrv);
		push_back(info);
	}
	::RegCloseKey(hAsio);
}

bool AsioDriverList::FindDrvPath(LPCTSTR lpClsId, LPTSTR lpDllPath, UINT cchDllPath)
{
	TCHAR szPath[MAX_PATH];
	::wsprintf(szPath, TEXT("clsid\\%s\\InprocServer32"), lpClsId);

	HKEY hInproc = NULL;
	if (::RegOpenKeyEx(HKEY_CLASSES_ROOT, szPath, 0, KEY_READ, &hInproc) != ERROR_SUCCESS)
	{
		return false;
	}

	DWORD cbDllPath = cchDllPath * sizeof(TCHAR);
	if (::RegQueryValueEx(hInproc, NULL, NULL, NULL, reinterpret_cast<LPBYTE>(lpDllPath), &cbDllPath) != ERROR_SUCCESS)
	{
		::RegCloseKey(hInproc);
		return false;
	}
	::RegCloseKey(hInproc);

	if (!::PathFileExists(lpDllPath))
	{
		return false;
	}
	return true;
}
IASIO* AsioDriverList::OpenDriver(LPCTSTR lpDriverName)
{
	AsioDriverList::const_iterator it = begin();
	while ((it != end()) && (::lstrcmpi(it->szDriverName, lpDriverName) != 0))
	{
		++it;
	}
	if (it != end())
	{
		VOID* pAsio = NULL;
		if (::CoCreateInstance(it->clsid, 0, CLSCTX_INPROC_SERVER, it->clsid, &pAsio) == S_OK)
		{
			return static_cast<IASIO*>(pAsio);
		}
	}
	return NULL;
}
