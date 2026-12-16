#pragma once
class Measure
{
public:
	static std::unordered_map<HWND,Measure*> measureList;
	static HHOOK hook;
	static HHOOK hook2;
	static int ref;
	static HWND primaryHwnd;
	static UINT APPBAR_CALLBACK;
	static UINT WM_TASKBARCREATED;
	static bool displaySettingsChanged;
	// deferred, coalesced display / work area / DPI update (timer on primaryHwnd)
	static const UINT_PTR DISPLAY_TIMER_ID = 0x41504252; // 'APBR', clear of Rainmeter's skin timer ids
	static const UINT DISPLAY_TIMER_DELAY = 100; // ms
	static UINT_PTR displayTimer;
	static HWND displayTimerHwnd;
	static void ScheduleDisplayUpdate();
	static void CancelDisplayUpdate();
	static void CALLBACK DisplayTimerProc(HWND hwnd,UINT msg,UINT_PTR id,DWORD time);

	void* rm; // measure instance
	void* skin; // skin instance
	HWND hwnd; // skin window handle

	WEdge edge;
	std::wstring edgeOption; // last Edge= string read, to warn once per invalid value
	int requiredSpace;
	bool registeredAsAppbar;
	bool positioned;     // SETPOS done at least once since registering
	WEdge appliedEdge;   // edge and thickness (px) of the last SETPOS
	int appliedSpace;
	RECT assignedRect;
	RectStr assignedRectStr;
	MonitorInfo prevMonitor;
	std::wstring scale;
	std::vector<std::wstring> priorityList;

	bool usePrimaryMonitor;
	bool watchOnly;
	bool dpiAware;
	bool debug;            // Debug=1: trace lines at LOG_NOTICE instead of LOG_DEBUG
	bool hiddenForArrange; // hidden by ABN_WINDOWARRANGE, to show again afterwards

	std::wstring displaySettingsUpdatedAction;
	std::wstring appBarPosSetAction;
	std::wstring fullScreenActivateAction;
	std::wstring fullScreenDeactivatedAction;
	std::wstring monitorDetectedAction;
	std::wstring monitorNotDetectedAction;

	Measure(void* _rm);
	~Measure();

	void Initialize();
	void Finalize();
	void Update();
	void ReadActions();
	void UpdateAppBarPos(bool force = false);
	void Execute(LPCWSTR bang);
	void Trace(LPCWSTR format,...);

private:
	// Measure Management and Hooking
	void AddRef();
	static bool Hook(DWORD threadId);
	static LRESULT CALLBACK CallWndProc(int nCode,WPARAM wParam,LPARAM lParam);
	static LRESULT CALLBACK GetMsgProc(int nCode,WPARAM wParam,LPARAM lParam);
	static void Unhook(void* rm);
	void DeleteRef();

	// AppBar Functions
	void RegisterAppBar(bool);
	void Reregister();
	bool SetAppBarPos(bool skipIfUnchanged);
	void ProcessAppbarMessage(UINT message,LPARAM lParam);

	std::wstring ReplaceValuesInBang(std::wstring bang);
};
