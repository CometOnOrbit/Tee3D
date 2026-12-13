#include "Game.h"

namespace tee {

App *gApp{};

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp)
{
	if(gApp)
	{
		LRESULT inputResult = 0;
		if(gApp->input.HandleMessage(hwnd, msg, wp, lp, inputResult))
			return inputResult;
	}

	switch(msg)
	{
	case WM_SIZE:
		if(gApp && gApp->r.dev && wp != SIZE_MINIMIZED)
			gApp->r.Resize(LOWORD(lp), HIWORD(lp));
		return 0;
	case WM_SETCURSOR:
		if(gApp && gApp->input.IsActive())
		{
			SetCursor(nullptr);
			return TRUE;
		}
		break;
	case WM_CLOSE:
		DestroyWindow(hwnd);
		return 0;
	case WM_DESTROY:
		PostQuitMessage(0);
		return 0;
	default:
		break;
	}
	return DefWindowProcW(hwnd, msg, wp, lp);
}

} // namespace tee

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show)
{
	using namespace tee;

	App app;
	gApp = &app;
	app.InitWorld();

	WNDCLASSEXW windowClass{};
	windowClass.cbSize = sizeof(windowClass);
	windowClass.style = CS_HREDRAW | CS_VREDRAW;
	windowClass.lpfnWndProc = WndProc;
	windowClass.hInstance = instance;
	windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
	windowClass.lpszClassName = L"Tee3DWindow";
	if(!RegisterClassExW(&windowClass))
	{
		gApp = nullptr;
		return 1;
	}

	RECT rect{0, 0, 1440, 900};
	AdjustWindowRect(&rect, WS_OVERLAPPEDWINDOW, FALSE);
	app.hwnd = CreateWindowExW(0, windowClass.lpszClassName, L"Tee 3D - Vanilla Combat Demo",
		WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
		rect.right - rect.left, rect.bottom - rect.top,
		nullptr, nullptr, instance, nullptr);
	if(!app.hwnd)
	{
		gApp = nullptr;
		return 1;
	}

	RECT client{};
	GetClientRect(app.hwnd, &client);
	HRESULT hr = app.r.Init(app.hwnd, client.right, client.bottom);
	if(FAILED(hr))
	{
		MessageBoxW(app.hwnd, L"Direct3D 11 initialization failed.", L"Tee 3D", MB_ICONERROR);
		DestroyWindow(app.hwnd);
		gApp = nullptr;
		return 2;
	}

	// Initialize before showing. WM_ACTIVATE will acquire relative mouse input
	// on the first foreground transition and release it whenever focus is lost.
	if(!app.input.Initialize(app.hwnd))
	{
		MessageBoxW(app.hwnd, L"Could not initialize mouse/keyboard input.", L"Tee 3D", MB_ICONERROR);
		app.r.Shutdown();
		DestroyWindow(app.hwnd);
		gApp = nullptr;
		return 3;
	}

	ShowWindow(app.hwnd, show);
	UpdateWindow(app.hwnd);
	app.UpdateCamera();
	app.SetMessage("READY - ELIMINATE THE BOTS");

	LARGE_INTEGER frequency{}, last{}, now{};
	QueryPerformanceFrequency(&frequency);
	QueryPerformanceCounter(&last);
	MSG msg{};
	bool running = true;
	while(running)
	{
		while(PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
		{
			if(msg.message == WM_QUIT)
			{
				running = false;
				break;
			}
			TranslateMessage(&msg);
			DispatchMessageW(&msg);
		}
		if(!running)
			break;

		QueryPerformanceCounter(&now);
		float dt = static_cast<float>(double(now.QuadPart - last.QuadPart) / frequency.QuadPart);
		last = now;
		app.Frame(dt);
	}

	app.input.Shutdown();
	app.r.Shutdown();
	gApp = nullptr;
	return 0;
}
