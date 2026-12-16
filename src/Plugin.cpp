#include "Plugin.h"
#include "Measure.h"
#include "String.h"
#include <mutex>
#include <ShellScalingApi.h>

HINSTANCE MODULE_INSTANCE = NULL;

std::mutex mt;
static std::wstring primaryMonitorId;
static std::wstring availableMonitors;
static std::unordered_map<std::wstring,MonitorInfo> monitors;

BOOL WINAPI DllMain(HINSTANCE hinstDLL,DWORD fdwReason,LPVOID lpvReserved)  // reserved
{
	switch(fdwReason)
	{
	case DLL_PROCESS_ATTACH:
	MODULE_INSTANCE = hinstDLL;
	DisableThreadLibraryCalls(hinstDLL); // disable thread library calls, for performance improvement
	default:
	break;
	}
	return TRUE;
}

MonitorInfo GetMonitor(std::vector<std::wstring>& priorities,bool returnPrimary)
{
	for(size_t i = 0; i < priorities.size(); i++) {
		auto iter = monitors.find(priorities[i]);
		if(iter != monitors.end())
			return iter->second;
	}
	if(!returnPrimary)
		return MonitorInfo{false};
	auto primary = monitors.find(primaryMonitorId);
	if(primary != monitors.end())
		return primary->second;
	for(auto& monitor : monitors)
		if(monitor.second.isPrimary)
			return monitor.second;
	return MonitorInfo{false};
}

double GetScaleForMonitor(HMONITOR hMon)
{
	// GetDpiForMonitor (shcore.dll) exists from Windows 8.1: look it up at run time
	// instead of linking shcore.lib, so the DLL still loads on Windows 7 and 8.0,
	// which Rainmeter 4.5 supports. Resolved on first use, not in DllMain.
	typedef HRESULT(WINAPI* GetDpiForMonitorFn)(HMONITOR,MONITOR_DPI_TYPE,UINT*,UINT*);
	static GetDpiForMonitorFn getDpiForMonitor = []() -> GetDpiForMonitorFn {
		HMODULE shcore = LoadLibraryW(L"shcore.dll"); // kept loaded for the process
		return shcore ? (GetDpiForMonitorFn)GetProcAddress(shcore,"GetDpiForMonitor") : nullptr;
	}();
	UINT dpiX,dpiY;
	if(getDpiForMonitor && SUCCEEDED(getDpiForMonitor(hMon,MDT_DEFAULT,&dpiX,&dpiY)))
		return (double)dpiY / 96.0;
	// older Windows: one system DPI for every monitor
	HDC dc = GetDC(NULL);
	if(dc)
	{
		int dpi = GetDeviceCaps(dc,LOGPIXELSY);
		ReleaseDC(NULL,dc);
		if(dpi > 0)
			return (double)dpi / 96.0;
	}
	return 1.0;
}


/*
The device interface name looks like \\?\DISPLAY#GSM5B7F#5&2d3a2b8c&0&UID4352#{e6f07b5f-ee97-4a90-b076-33f57bf4eaa7} and the id is what follows the last 'D' between the "\\?\DISPLAY" prefix and the "#{guid}" suffix ("4352" above), the same value the fixed-offset parser returned.
Anything shorter or shaped differently falls back to the GDI device name (\\.\DISPLAYn) instead of throwing std::out_of_range inside the enum callback.
*/
std::wstring ExtractUniqueMonitorID(const std::wstring& rawId,const std::wstring& fallback)
{
	const size_t prefixLen = 11; // \\?\DISPLAY
	size_t end = rawId.rfind(L"#{");
	if(end == std::wstring::npos)
		end = rawId.size();
	if(end > prefixLen)
	{
		std::wstring core = rawId.substr(prefixLen,end - prefixLen);
		size_t j = core.find_last_of(L'D');
		std::wstring id = (j == std::wstring::npos) ? core : core.substr(j + 1);
		if(!id.empty())
			return id;
	}
	return fallback;
}

BOOL MonitorEnumProc(HMONITOR hMon,HDC hDc,LPRECT rect,LPARAM lParam)
{
	std::pair<std::unordered_map<std::wstring,MonitorInfo>,std::wstring>* pair
		= (std::pair<std::unordered_map<std::wstring,MonitorInfo>,std::wstring>*)lParam;
	MonitorInfo monInfo;
	MONITORINFOEX monInfoEx;
	ZeroMemory(&monInfoEx,sizeof(monInfoEx));
	monInfoEx.cbSize = sizeof(MONITORINFOEX);
	try {
		if(GetMonitorInfo(hMon,&monInfoEx))
		{
			monInfo.hMon = hMon;
			monInfo.name = monInfoEx.szDevice;
			monInfo.num = TrailingNumber(monInfo.name); // all digits: DISPLAY12 is 12, not 2
			monInfo.rcMon = monInfoEx.rcMonitor;
			monInfo.rcWork = monInfoEx.rcWork;
			if(monInfoEx.dwFlags & MONITORINFOF_PRIMARY)
				monInfo.isPrimary = true;
			DISPLAY_DEVICE dDevice;
			ZeroMemory(&dDevice,sizeof(dDevice));
			dDevice.cb = sizeof(DISPLAY_DEVICE);
			if(EnumDisplayDevices(monInfo.name.c_str(),0,&dDevice,EDD_GET_DEVICE_INTERFACE_NAME))
				monInfo.id = ExtractUniqueMonitorID(dDevice.DeviceID,monInfo.name);
			else
				monInfo.id = monInfo.name; // no monitor child (RDP, virtual or indirect displays)
			if(monInfo.isPrimary)
				primaryMonitorId = monInfo.id;
			monInfo.scale = GetScaleForMonitor(hMon);
			monInfo.scaleStr = std::to_wstring(monInfo.scale);
			// x|y|w|h|id, then the work area, scale and primary flag (readers that
			// only take the first five fields, like Droptop's SelectMonitor.lua, are unaffected)
			pair->second.append(
				std::to_wstring(monInfo.rcMon.left) + L"|" + std::to_wstring(monInfo.rcMon.top) +
				L"|" +
				std::to_wstring(monInfo.rcMon.right - monInfo.rcMon.left) + L"|" + std::to_wstring(monInfo.rcMon.bottom - monInfo.rcMon.top) +
				L"|" +
				monInfo.id +
				L"|" +
				std::to_wstring(monInfo.rcWork.left) + L"|" + std::to_wstring(monInfo.rcWork.top) +
				L"|" +
				std::to_wstring(monInfo.rcWork.right - monInfo.rcWork.left) + L"|" + std::to_wstring(monInfo.rcWork.bottom - monInfo.rcWork.top) +
				L"|" +
				monInfo.scaleStr +
				L"|" +
				(monInfo.isPrimary ? L"1" : L"0") +
				L";"
			);
			pair->first.emplace(monInfo.id,monInfo);
		}
	} catch(...) {
	}
	return TRUE;
}

void UpdateMonitorsInfo()
{
	std::pair<std::unordered_map<std::wstring,MonitorInfo>,std::wstring> pair;
	primaryMonitorId.clear(); // set again by the enumeration if a primary exists
	EnumDisplayMonitors(NULL,NULL,(MONITORENUMPROC)MonitorEnumProc,(LPARAM)&pair);
	{
		std::unique_lock<std::mutex> lk(mt);
		monitors.clear();
		monitors = pair.first;
		availableMonitors.clear();
		availableMonitors = pair.second.substr(0,pair.second.size() - 1);
	}
}

PLUGIN_EXPORT void Initialize(void** data,void* rm)
{
	Measure* measure = new Measure(rm);
	*data = measure;
	measure->Initialize();
}

PLUGIN_EXPORT void Reload(void* data,void* rm,double* maxValue)
{
	Measure* measure = (Measure*)data;
	measure->ReadActions();
}

PLUGIN_EXPORT double Update(void* data)
{
	Measure* measure = (Measure*)data;
	measure->Update();
	if(measure->prevMonitor.isValid) {
		return measure->prevMonitor.num;
	}
	return 0.0;
}

PLUGIN_EXPORT void ExecuteBang(void* data,LPCWSTR args)
{
	Measure* measure = (Measure*)data;
	std::wstring command = trim(args ? args : L"");
	if(measure->watchOnly)
	{
		RmLogF(measure->rm,LOG_WARNING,L"AppBar: command \"%s\" not supported in watch only mode",command.c_str());
		return;
	}
	if(_wcsicmp(command.c_str(),L"UpdatePosition") == 0)
	{
		measure->Update();
		measure->UpdateAppBarPos(true);
	} else
	{
		RmLogF(measure->rm,LOG_ERROR,L"Invalid command: %s",command.c_str());
	}
}

PLUGIN_EXPORT void Finalize(void* data)
{
	Measure* measure = (Measure*)data;
	measure->Finalize();
	delete measure;
}

PLUGIN_EXPORT LPCWSTR AvailableMonitors(void* data,const int argc,WCHAR* argv[])
{
	return availableMonitors.c_str();
}

// argument: left, top, right or bottom (case-insensitive), or 0-3 in that order
PLUGIN_EXPORT LPCWSTR RectValue(void* data,const int argc,WCHAR* argv[])
{
	if(argc <= 0)
		return L"0";
	Measure* measure = (Measure*)data;
	std::wstring arg = trim(argv[0]);
	int type = -1;
	static const WCHAR* names[] = { L"left", L"top", L"right", L"bottom" }; // WEdge order
	for(int i = 0; i < 4; i++)
		if(_wcsicmp(arg.c_str(),names[i]) == 0)
			type = i;
	// a bare _wtoi made any name read as 0, so RectValue(Top) returned left
	if(type < 0 && arg.size() == 1 && arg[0] >= L'0' && arg[0] <= L'3')
		type = arg[0] - L'0';
	switch(type)
	{
	case LEFT:
	return measure->assignedRectStr.left.c_str();
	case TOP:
	return measure->assignedRectStr.top.c_str();
	case RIGHT:
	return measure->assignedRectStr.right.c_str();
	case BOTTOM:
	return measure->assignedRectStr.bottom.c_str();
	default:
	RmLogF(
		measure->rm,LOG_ERROR,
		L"Invalid edge \"%s\". Values: left (0), top (1), right (2), bottom (3)",
		arg.c_str()
	);
	break;
	}
	return L"0";
}

// real scale of the monitor in use; DPIAware only decides whether RequiredSpace is scaled
PLUGIN_EXPORT LPCWSTR MonitorScale(void* data,const int argc,WCHAR* argv[])
{
	Measure* measure = (Measure*)data;
	return measure->prevMonitor.scaleStr.c_str();
}