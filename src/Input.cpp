#include "Input.h"

#include <algorithm>
#include <cstddef>
#include <vector>
#include <windowsx.h>

Input::~Input()
{
	Shutdown();
}

bool Input::Initialize(HWND hwnd)
{
	if(!hwnd || !IsWindow(hwnd))
		return false;

	if(m_Initialized)
		Shutdown();

	m_Hwnd = hwnd;
	m_Initialized = true;
	SetActive(IsWindowVisible(m_Hwnd) && GetForegroundWindow() == m_Hwnd);
	return true;
}

void Input::Shutdown()
{
	if(!m_Initialized)
		return;

	SetActive(false);
	m_Hwnd = nullptr;
	m_Initialized = false;
	ReleaseHeldInputs();
}

bool Input::RegisterRawMouse(bool enable)
{
	if(enable == m_RawRegistered)
		return true;

	RAWINPUTDEVICE device{};
	device.usUsagePage = 0x01; // Generic Desktop Controls.
	device.usUsage = 0x02;     // Mouse.
	if(enable)
	{
		device.dwFlags = 0; // Foreground window only; no legacy input is suppressed.
		device.hwndTarget = m_Hwnd;
	}
	else
	{
		device.dwFlags = RIDEV_REMOVE;
		device.hwndTarget = nullptr;
	}

	if(!RegisterRawInputDevices(&device, 1, sizeof(device)))
		return false;

	m_RawRegistered = enable;
	return true;
}

void Input::SetActive(bool active)
{
	if(!m_Initialized || active == m_Active)
		return;

	m_Active = active;
	if(m_Active)
	{
		RegisterRawMouse(true);

		// ShowCursor is counter based, so remember every decrement and undo exactly
		// those calls later instead of assuming the process started with a visible cursor.
		m_CursorHideCalls = 0;
		while(ShowCursor(FALSE) >= 0)
			++m_CursorHideCalls;
		++m_CursorHideCalls;

		UpdateClipRect();
		CenterCursor();
	}
	else
	{
		RegisterRawMouse(false);
		if(m_ClipApplied)
		{
			ClipCursor(nullptr);
			m_ClipApplied = false;
		}
		RestoreCursor();
		ReleaseHeldInputs();
	}
}

void Input::UpdateClipRect()
{
	if(!m_Active || !m_Hwnd || !IsWindow(m_Hwnd))
		return;

	RECT rect{};
	if(!GetClientRect(m_Hwnd, &rect))
		return;

	POINT topLeft{rect.left, rect.top};
	POINT bottomRight{rect.right, rect.bottom};
	if(!ClientToScreen(m_Hwnd, &topLeft) || !ClientToScreen(m_Hwnd, &bottomRight))
		return;

	RECT screenRect{topLeft.x, topLeft.y, bottomRight.x, bottomRight.y};
	if(ClipCursor(&screenRect))
		m_ClipApplied = true;
}

void Input::CenterCursor()
{
	if(!m_Active || !m_Hwnd || !m_ClipApplied)
		return;

	RECT rect{};
	if(!GetClientRect(m_Hwnd, &rect))
		return;

	POINT center{(rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2};
	if(!ClientToScreen(m_Hwnd, &center))
		return;

	POINT cursor{};
	if(GetCursorPos(&cursor) && (cursor.x != center.x || cursor.y != center.y))
		SetCursorPos(center.x, center.y);
}

void Input::RestoreCursor()
{
	while(m_CursorHideCalls > 0)
	{
		ShowCursor(TRUE);
		--m_CursorHideCalls;
	}
}

void Input::ReleaseHeldInputs()
{
	for(size_t i = 0; i < m_KeysDown.size(); ++i)
	{
		if(m_KeysDown[i])
			m_KeysReleased[i] = true;
		m_KeysDown[i] = false;
	}
	for(size_t i = 0; i < m_MouseDown.size(); ++i)
	{
		if(m_MouseDown[i])
			m_MouseReleased[i] = true;
		m_MouseDown[i] = false;
	}
}

void Input::SetKey(UINT key, bool down, bool repeated)
{
	if(key >= m_KeysDown.size())
		return;

	const bool wasDown = m_KeysDown[key];
	if(down)
	{
		m_KeysDown[key] = true;
		if(!wasDown && !repeated)
			m_KeysPressed[key] = true;
	}
	else
	{
		m_KeysDown[key] = false;
		if(wasDown)
			m_KeysReleased[key] = true;
	}
}

void Input::SetMouseButton(int index, bool down)
{
	if(index < 0 || index >= static_cast<int>(m_MouseDown.size()))
		return;

	const bool wasDown = m_MouseDown[index];
	m_MouseDown[index] = down;
	if(down && !wasDown)
		m_MousePressed[index] = true;
	else if(!down && wasDown)
		m_MouseReleased[index] = true;
}

bool Input::HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT &result)
{
	if(!m_Initialized || hwnd != m_Hwnd)
		return false;

	switch(message)
	{
	case WM_ACTIVATE:
		SetActive(LOWORD(wParam) != WA_INACTIVE && !IsIconic(m_Hwnd));
		return false; // Let the host window process activation too.

	case WM_SIZE:
		if(wParam == SIZE_MINIMIZED)
			SetActive(false);
		else if(GetForegroundWindow() == m_Hwnd && !m_Active)
			SetActive(true);
		UpdateClipRect();
		return false;

	case WM_KILLFOCUS:
		SetActive(false);
		return false;

	case WM_SETFOCUS:
		if(GetForegroundWindow() == m_Hwnd && !IsIconic(m_Hwnd))
			SetActive(true);
		return false;

	case WM_INPUT:
		if(m_Active && m_RawRegistered)
		{
			UINT size = 0;
			if(GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, nullptr, &size, sizeof(RAWINPUTHEADER)) == 0 && size >= sizeof(RAWINPUTHEADER))
			{
				std::vector<std::byte> storage(size);
				if(GetRawInputData(reinterpret_cast<HRAWINPUT>(lParam), RID_INPUT, storage.data(), &size, sizeof(RAWINPUTHEADER)) == size)
				{
					const RAWINPUT *raw = reinterpret_cast<const RAWINPUT *>(storage.data());
					if(raw->header.dwType == RIM_TYPEMOUSE && !(raw->data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE))
					{
						m_MouseDx += raw->data.mouse.lLastX;
						m_MouseDy += raw->data.mouse.lLastY;
					}
				}
			}
		}
		// Required cleanup for foreground RIM_INPUT messages.
		result = DefWindowProcW(hwnd, message, wParam, lParam);
		return true;

	case WM_KEYDOWN:
		SetKey(static_cast<UINT>(wParam), true, (lParam & (1LL << 30)) != 0);
		return true;

	case WM_KEYUP:
		SetKey(static_cast<UINT>(wParam), false, false);
		return true;

	case WM_SYSKEYDOWN:
		SetKey(static_cast<UINT>(wParam), true, (lParam & (1LL << 30)) != 0);
		return false; // Preserve system shortcuts such as Alt+F4.

	case WM_SYSKEYUP:
		SetKey(static_cast<UINT>(wParam), false, false);
		return false;

	case WM_LBUTTONDOWN: SetMouseButton(0, true); return true;
	case WM_LBUTTONUP: SetMouseButton(0, false); return true;
	case WM_RBUTTONDOWN: SetMouseButton(1, true); return true;
	case WM_RBUTTONUP: SetMouseButton(1, false); return true;
	case WM_MBUTTONDOWN: SetMouseButton(2, true); return true;
	case WM_MBUTTONUP: SetMouseButton(2, false); return true;
	case WM_XBUTTONDOWN: SetMouseButton(GET_XBUTTON_WPARAM(wParam) == XBUTTON1 ? 3 : 4, true); return true;
	case WM_XBUTTONUP: SetMouseButton(GET_XBUTTON_WPARAM(wParam) == XBUTTON1 ? 3 : 4, false); return true;
	case WM_MOUSEWHEEL:
		if(m_Active)
		{
			m_Wheel += GET_WHEEL_DELTA_WPARAM(wParam);
			return true;
		}
		return false;
	default:
		return false;
	}
}

InputFrame Input::ConsumeFrame()
{
	InputFrame frame{};
	frame.keysDown = m_KeysDown;
	frame.keysPressed = m_KeysPressed;
	frame.keysReleased = m_KeysReleased;
	frame.mouseDown = m_MouseDown;
	frame.mousePressed = m_MousePressed;
	frame.mouseReleased = m_MouseReleased;
	frame.mouseDx = m_MouseDx;
	frame.mouseDy = m_MouseDy;
	frame.wheel = m_Wheel;

	m_KeysPressed.fill(false);
	m_KeysReleased.fill(false);
	m_MousePressed.fill(false);
	m_MouseReleased.fill(false);
	m_MouseDx = 0;
	m_MouseDy = 0;
	m_Wheel = 0;
	CenterCursor();
	return frame;
}
