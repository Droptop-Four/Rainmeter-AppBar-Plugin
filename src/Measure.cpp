#include "Plugin.h"
#include "Measure.h"
#include "String.h"
#include <cstdarg>

extern HINSTANCE MODULE_INSTANCE;
std::unordered_map<HWND,Measure*> Measure::measureList;
HHOOK Measure::hook = NULL;
HHOOK Measure::hook2 = NULL;
int Measure::ref = 0;
HWND Measure::primaryHwnd = NULL;
UINT Measure::APPBAR_CALLBACK = 0;
// broadcast to top-level windows when explorer.exe (re)creates the taskbar
UINT Measure::WM_TASKBARCREATED = 0;
UINT_PTR Measure::displayTimer = 0;
HWND Measure::displayTimerHwnd = NULL;

Measure::Measure(void* _rm):
	rm(_rm),
	skin(RmGetSkin(_rm)),
	hwnd(RmGetSkinWindow(_rm)),

	priorityList(),
	requiredSpace(0),
	edge(WEdge::TOP),
	registeredAsAppbar(false),
	positioned(false),
	appliedEdge(WEdge::TOP),
	appliedSpace(0),

	assignedRect(RECT{0}),
	assignedRectStr(RectStr{assignedRect}),

	usePrimaryMonitor(true),
	watchOnly(false),
	dpiAware(false),
	debug(false),
	hiddenForArrange(false)
{
	prevMonitor.isValid = false;
}

Measure::~Measure()
{}

#pragma region Plugin Functions

void Measure::Initialize()
{
	hwnd = RmGetSkinWindow(rm);
	watchOnly = RmReadInt(rm,L"WatchOnly",0) == 1;

	Update();
	ReadActions();

	AddRef();
	if(watchOnly)
	{
		prevMonitor = GetMonitor(priorityList,usePrimaryMonitor);
		// Explorer sends ABN_FULLSCREENAPP only to registered appbars
		if(!fullScreenActivateAction.empty() || !fullScreenDeactivatedAction.empty())
			RmLog(rm,LOG_WARNING,L"AppBar: FullScreen actions never run with WatchOnly=1 (they need a registered AppBar)");
		return;
	}
	RegisterAppBar(true);
	if(registeredAsAppbar)
		UpdateAppBarPos();
	else
		RmLog(rm,LOG_ERROR,L"Couldn't register appbar!");
}

// Actions are read in Reload too, so DynamicVariables=1 changes reach them
void Measure::ReadActions()
{
	displaySettingsUpdatedAction = RmReadString(rm,L"DisplaySettingsUpdatedAction",L"",FALSE);
	appBarPosSetAction = RmReadString(rm,L"AppBarPosSetAction",L"",FALSE);
	fullScreenActivateAction = RmReadString(rm,L"FullScreenActivateAction",L"",FALSE);
	fullScreenDeactivatedAction = RmReadString(rm,L"FullScreenDeactivateAction",L"",FALSE);
	monitorDetectedAction = RmReadString(rm,L"MonitorDetectedAction",L"",FALSE);
	monitorNotDetectedAction = RmReadString(rm,L"MonitorNotDetectedAction",L"",FALSE);
}

void Measure::Update()
{
	debug = RmReadInt(rm,L"Debug",0) == 1;
	requiredSpace = RmReadInt(rm,L"RequiredSpace",10);
	std::wstring edgeStr = RmReadString(rm,L"Edge",L"top");
	if(_wcsicmp(edgeStr.c_str(),L"left") == 0)
		edge = LEFT;
	else if(_wcsicmp(edgeStr.c_str(),L"right") == 0)
		edge = RIGHT;
	else if(_wcsicmp(edgeStr.c_str(),L"bottom") == 0)
		edge = BOTTOM;
	else
	{
		if(_wcsicmp(edgeStr.c_str(),L"top") != 0 && edgeStr != edgeOption)
			RmLogF(rm,LOG_WARNING,L"Invalid Edge=%s, using top",edgeStr.c_str());
		edge = TOP;
	}
	edgeOption = edgeStr;
	priorityList = split(RmReadString(rm,L"PriorityList",L""),L';');
	if(priorityList.empty())
		usePrimaryMonitor = true;
	else
		usePrimaryMonitor = RmReadInt(rm,L"UsePrimaryMonitorByDefault",0) == 1;
	dpiAware = RmReadInt(rm,L"DPIAware",0) == 1;
	// an unregistered (WatchOnly) measure never repositions, so track the monitor
	// here: the measure value, MonitorScale and the monitor fields stay current
	if(!registeredAsAppbar)
		prevMonitor = GetMonitor(priorityList,usePrimaryMonitor);
}

void Measure::Finalize()
{
	DeleteRef();
	RegisterAppBar(false);
}

#pragma endregion

#pragma region Measure Management and Hooking

void Measure::AddRef()
{
	auto found = measureList.find(hwnd);
	if(found != measureList.end())
		return;
	// before the hooks exist: they compare messages with these ids
	if(!APPBAR_CALLBACK)
		APPBAR_CALLBACK = RegisterWindowMessage(L"RainmeterAppbarCallback");
	if(!WM_TASKBARCREATED)
		WM_TASKBARCREATED = RegisterWindowMessage(L"TaskbarCreated");
	if(measureList.size() == 0)
		primaryHwnd = hwnd;
	measureList.emplace(hwnd,this);
	if(NULL == ref++) {
		if(!Hook(GetWindowThreadProcessId(hwnd,NULL)))
			RmLogF(rm,LOG_ERROR,L"Couldn't set message hook with error: %ld",GetLastError());
		else
			RmLog(rm,LOG_DEBUG,L"Hooked successfully!");
		UpdateMonitorsInfo();
		ScheduleDisplayUpdate(); // DisplaySettingsUpdatedAction once the skins have loaded
	}
}

bool Measure::Hook(DWORD threadId)
{
	if(hook && hook2)
		return true;
	if(!hook)
		hook = SetWindowsHookEx(WH_CALLWNDPROC,Measure::CallWndProc,MODULE_INSTANCE,threadId);
	if(!hook2)
		hook2 = SetWindowsHookEx(WH_GETMESSAGE,Measure::GetMsgProc,MODULE_INSTANCE,threadId);
	return (NULL != hook) && (NULL != hook2);
}

LRESULT Measure::CallWndProc(int nCode,WPARAM wParam,LPARAM lParam)
{
	if(nCode < 0)
		return CallNextHookEx(NULL,nCode,wParam,lParam);

	CWPSTRUCT* st = (CWPSTRUCT*)lParam;
	auto found = measureList.find(st->hwnd);
	if(found == measureList.end())
		return CallNextHookEx(NULL,nCode,wParam,lParam);

	if(st->message == WM_TASKBARCREATED)
	{
		found->second->Reregister();
		return CallNextHookEx(NULL,nCode,wParam,lParam);
	}

	switch(st->message) {
	case WM_ACTIVATE:
	case WM_WINDOWPOSCHANGED:
	APPBARDATA data;
	ZeroMemory(&data,sizeof(data));
	data.cbSize = sizeof(APPBARDATA);
	data.hWnd = st->hwnd;
	SHAppBarMessage(
		st->message == WM_ACTIVATE ? ABM_ACTIVATE : ABM_WINDOWPOSCHANGED,
		&data
	);
	break;
	case WM_DISPLAYCHANGE:
	case WM_DPICHANGED:
	ScheduleDisplayUpdate();
	break;
	case WM_SETTINGCHANGE:
	if(st->wParam == SPI_SETWORKAREA)
		ScheduleDisplayUpdate();
	break;
	default:
	break;
	}
	return CallNextHookEx(NULL,nCode,wParam,lParam);
}

LRESULT Measure::GetMsgProc(int nCode,WPARAM wParam,LPARAM lParam)
{
	if(nCode < 0)
		return CallNextHookEx(NULL,nCode,wParam,lParam);

	MSG* msg = (MSG*)lParam;
	bool found = measureList.find(msg->hwnd) != measureList.end();
	if(!found)
		return CallNextHookEx(NULL,nCode,wParam,lParam);

	if(msg->message == APPBAR_CALLBACK)
		measureList[msg->hwnd]->ProcessAppbarMessage((UINT)msg->wParam,msg->lParam);
	else if(msg->message == WM_TASKBARCREATED && wParam == PM_REMOVE)
		measureList[msg->hwnd]->Reregister();

	return CallNextHookEx(NULL,nCode,wParam,lParam);
}

void Measure::Unhook(void* rm)
{
	if(hook && !UnhookWindowsHookEx(hook))
		RmLogF(rm,LOG_WARNING,L"AppBar: UnhookWindowsHookEx(WH_CALLWNDPROC) failed: %lu",GetLastError());
	if(hook2 && !UnhookWindowsHookEx(hook2))
		RmLogF(rm,LOG_WARNING,L"AppBar: UnhookWindowsHookEx(WH_GETMESSAGE) failed: %lu",GetLastError());
	hook = NULL;
	hook2 = NULL;
}

void Measure::DeleteRef()
{
	auto found = measureList.find(hwnd);
	if(found == measureList.end())
		return;
	measureList.erase(found);
	bool movePendingUpdate = displayTimer && displayTimerHwnd == hwnd;
	if(movePendingUpdate)
		CancelDisplayUpdate();
	if(NULL == --ref)
	{
		CancelDisplayUpdate();
		Unhook(rm);
		return;
	}
	if(primaryHwnd == hwnd)
		for(auto listItem : measureList) {
			primaryHwnd = listItem.second->hwnd;
			listItem.second->Trace(
				L"AppBar: Primary measure changed to: %s [%s]",
				RmGetSkinName(listItem.second->rm),
				RmGetMeasureName(listItem.second->rm)
			);
			break;
		}
	if(movePendingUpdate)
		ScheduleDisplayUpdate();
}

void Measure::ScheduleDisplayUpdate()
{
	if(displayTimer || !primaryHwnd)
		return;
	displayTimerHwnd = primaryHwnd;
	displayTimer = SetTimer(displayTimerHwnd,DISPLAY_TIMER_ID,DISPLAY_TIMER_DELAY,DisplayTimerProc);
}

void Measure::CancelDisplayUpdate()
{
	if(displayTimer)
		KillTimer(displayTimerHwnd,DISPLAY_TIMER_ID);
	displayTimer = 0;
	displayTimerHwnd = NULL;
}

void CALLBACK Measure::DisplayTimerProc(HWND hwnd,UINT,UINT_PTR id,DWORD)
{
	KillTimer(hwnd,id);
	displayTimer = 0;
	displayTimerHwnd = NULL;
	if(measureList.empty())
		return;
	UpdateMonitorsInfo();
	measureList.begin()->second->Trace(L"AppBar: display or work area changed, monitors re-read");
	std::vector<std::pair<HWND,Measure*>> snapshot(measureList.begin(),measureList.end());
	for(auto& item : snapshot)
	{
		auto it = measureList.find(item.first);
		if(it == measureList.end() || it->second != item.second)
			continue;
		item.second->Execute(item.second->displaySettingsUpdatedAction.c_str());
		it = measureList.find(item.first);
		if(it == measureList.end() || it->second != item.second)
			continue;
		item.second->UpdateAppBarPos();
	}
}

#pragma endregion

#pragma region AppBar Functions

void Measure::RegisterAppBar(bool add)
{
	APPBARDATA data;
	ZeroMemory(&data,sizeof(APPBARDATA));
	data.cbSize = sizeof(APPBARDATA);
	data.hWnd = hwnd;
	if(add) {
		data.uCallbackMessage = APPBAR_CALLBACK;
		registeredAsAppbar = SHAppBarMessage(ABM_NEW,&data);
	} else {
		// called twice because calling once doesn't seem to work (cause unknown);
		// the results are traced to help find out why
		UINT_PTR first = SHAppBarMessage(ABM_REMOVE,&data);
		UINT_PTR second = SHAppBarMessage(ABM_REMOVE,&data);
		Trace(L"AppBar: ABM_REMOVE returned %u, then %u",(UINT)first,(UINT)second);
		registeredAsAppbar = false;
	}
}

void Measure::Reregister()
{
	if(watchOnly)
		return;
	RmLog(rm,LOG_NOTICE,L"AppBar: taskbar recreated, registering the appbar again");
	RegisterAppBar(false);
	RegisterAppBar(true);
	positioned = false;
	if(registeredAsAppbar)
		UpdateAppBarPos(true);
	else
		RmLog(rm,LOG_ERROR,L"Couldn't register appbar!");
}

void Measure::UpdateAppBarPos(bool force)
{
	MonitorInfo monitor = GetMonitor(priorityList,usePrimaryMonitor);
	if(!monitor.isValid) {
		Execute(monitorNotDetectedAction.c_str());
		return;
	} else {
		Execute(monitorDetectedAction.c_str());
	}
	if(!registeredAsAppbar)
		return;

	int space = (int)ceil(requiredSpace * (dpiAware ? monitor.scale : 1.0));
	bool changed =
		!positioned
		|| !EqualRect(&monitor.rcMon,&prevMonitor.rcMon)
		|| monitor.id != prevMonitor.id
		|| monitor.scale != prevMonitor.scale
		|| edge != appliedEdge
		|| space != appliedSpace;
	if(!changed && !force)
		return;
	prevMonitor = monitor;
	if(!SetAppBarPos(!changed))
		return;
	positioned = true;
	appliedEdge = edge;
	appliedSpace = space;
	assignedRectStr = RectStr{assignedRect};
	Execute(ReplaceValuesInBang(appBarPosSetAction).c_str());
}

bool Measure::SetAppBarPos(bool skipIfUnchanged)
{
	APPBARDATA data;
	ZeroMemory(&data,sizeof(APPBARDATA));
	data.cbSize = sizeof(APPBARDATA);
	data.hWnd = hwnd;
	data.uEdge = edge;
	int actualRequiredSpace = (int)ceil(requiredSpace * (dpiAware ? prevMonitor.scale : 1.0));
	switch(edge)
	{
	case LEFT:
	data.rc.left = prevMonitor.rcMon.left;
	data.rc.top = prevMonitor.rcMon.top;
	data.rc.right = prevMonitor.rcMon.left + actualRequiredSpace;
	data.rc.bottom = prevMonitor.rcMon.bottom;
	break;
	case TOP:
	data.rc.left = prevMonitor.rcMon.left;
	data.rc.top = prevMonitor.rcMon.top;
	data.rc.right = prevMonitor.rcMon.right;
	data.rc.bottom = prevMonitor.rcMon.top + actualRequiredSpace;
	break;
	case RIGHT:
	data.rc.left = prevMonitor.rcMon.right - actualRequiredSpace;
	data.rc.top = prevMonitor.rcMon.top;
	data.rc.right = prevMonitor.rcMon.right;
	data.rc.bottom = prevMonitor.rcMon.bottom;
	break;
	case BOTTOM:
	data.rc.left = prevMonitor.rcMon.left;
	data.rc.top = prevMonitor.rcMon.bottom - actualRequiredSpace;
	data.rc.right = prevMonitor.rcMon.right;
	data.rc.bottom = prevMonitor.rcMon.bottom;
	break;
	}
	SHAppBarMessage(ABM_QUERYPOS,&data);
	switch(edge)
	{
	case LEFT:
	data.rc.right = data.rc.left + actualRequiredSpace;
	break;
	case TOP:
	data.rc.bottom = data.rc.top + actualRequiredSpace;
	break;
	case RIGHT:
	data.rc.left = data.rc.right - actualRequiredSpace;
	break;
	case BOTTOM:
	data.rc.top = data.rc.bottom - actualRequiredSpace;
	break;
	}
	if(skipIfUnchanged && EqualRect(&data.rc,&assignedRect))
	{
		Trace(L"AppBar: re-query kept %ld,%ld,%ld,%ld, nothing to do",
			data.rc.left,data.rc.top,data.rc.right,data.rc.bottom);
		return false;
	}
	SHAppBarMessage(ABM_SETPOS,&data);
	assignedRect = data.rc;
	Trace(L"AppBar: asked %d px, granted %ld,%ld,%ld,%ld",
		actualRequiredSpace,data.rc.left,data.rc.top,data.rc.right,data.rc.bottom);
	return true;
}

void Measure::ProcessAppbarMessage(UINT message,LPARAM lParam)
{
	Trace(L"AppBar: notification %u (lParam %ld)",message,(long)lParam);
	switch(message)
	{
	case ABN_FULLSCREENAPP:
	Execute(
		(BOOL)lParam ?
		fullScreenActivateAction.c_str() :
		fullScreenDeactivatedAction.c_str()
	);
	break;
	case ABN_POSCHANGED:
	case ABN_STATECHANGE: // taskbar or another appbar moved, resized or toggled autohide
	UpdateAppBarPos(true);
	break;
	// https://docs.microsoft.com/en-us/windows/win32/shell/application-desktop-toolbars#appbar-notification-messages	
	/*
	* An appbar can use ABN_WINDOWARRANGE messages to exclude itself from the cascade or tile operation.
	* To exclude itself, the appbar should hide itself when lParam is TRUE and show itself when lParam is FALSE.
	* If an appbar hides itself in response to this message, it does not need to send
	* the ABM_QUERYPOS and ABM_SETPOS messages in response to the cascade or tile operation.
	*/
	case ABN_WINDOWARRANGE:
	// hide only a visible skin, and show it again without activating it, so a
	// skin hidden with !Hide stays hidden and focus doesn't move
	if((BOOL)lParam)
	{
		hiddenForArrange = IsWindowVisible(hwnd) != FALSE;
		if(hiddenForArrange)
			ShowWindow(hwnd,SW_HIDE);
	}
	else if(hiddenForArrange)
	{
		hiddenForArrange = false;
		ShowWindow(hwnd,SW_SHOWNA);
	}
	break;
	// do not process any other messages
	default:
	break;
	}
}

#pragma endregion

std::wstring Measure::ReplaceValuesInBang(const std::wstring& bang) const
{
	// the granted rect excludes a taskbar or AppBar on a side edge, so width
	// and height can be smaller than the monitor (e.g. taskbar on the left)
	return ReplaceDollarTokens(bang,{
		{ L"left",std::to_wstring(assignedRect.left) },
		{ L"top",std::to_wstring(assignedRect.top) },
		{ L"right",std::to_wstring(assignedRect.right) },
		{ L"bottom",std::to_wstring(assignedRect.bottom) },
		{ L"width",std::to_wstring(assignedRect.right - assignedRect.left) },
		{ L"height",std::to_wstring(assignedRect.bottom - assignedRect.top) },
	});
}

void Measure::Execute(LPCWSTR bang)
{
	RmExecute(skin,RmReplaceVariables(rm,bang));
}

// Diagnostic line: LOG_DEBUG (shown only in Rainmeter's debug mode), or LOG_NOTICE
// with Debug=1 so it can be read without switching Rainmeter to debug mode.
void Measure::Trace(LPCWSTR format,...)
{
	WCHAR buffer[512];
	va_list args;
	va_start(args,format);
	_vsnwprintf_s(buffer,_countof(buffer),_TRUNCATE,format,args);
	va_end(args);
	RmLog(rm,debug ? LOG_NOTICE : LOG_DEBUG,buffer);
}
