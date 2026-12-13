#pragma once

#include <array>
#include <windows.h>

// Snapshot consumed once per game frame. Mouse deltas and wheel are accumulated
// from all messages since the previous ConsumeFrame() call.
struct InputFrame
{
	std::array<bool, 256> keysDown{};
	std::array<bool, 256> keysPressed{};
	std::array<bool, 256> keysReleased{};
	// Indexes 0..4 represent left, right, middle, X1, X2.
	std::array<bool, 5> mouseDown{};
	std::array<bool, 5> mousePressed{};
	std::array<bool, 5> mouseReleased{};
	int mouseDx{};
	int mouseDy{};
	int cursorX{-1}, cursorY{-1}; // Client coordinates in menu mode.
	int wheel{}; // Raw WHEEL_DELTA units: +120 per notch up.
};

// Window-local relative input for a Win32 game window.
//
// Integration:
//   1. Construct Input and call Initialize(hwnd) after creating the window.
//   2. Forward every WndProc message to HandleMessage before the app handles it:
//        LRESULT inputResult = 0;
//        if(input.HandleMessage(hwnd, msg, wParam, lParam, inputResult))
//            return inputResult;
//      Unhandled messages should continue through the app's normal WndProc.
//   3. After pumping the Windows message queue each frame, call ConsumeFrame().
//   4. On shutdown call Shutdown().
//
// WM_ACTIVATE is handled internally: the cursor is hidden/clipped and raw mouse
// input is registered only in focused gameplay. Menus use the system cursor.
// The module reports input only; it never changes camera or gameplay state.
class Input final
{
public:
	Input() = default;
	~Input();
	Input(const Input &) = delete;
	Input &operator=(const Input &) = delete;

	bool Initialize(HWND hwnd);
	void Shutdown();
	void SetGameplayCapture(bool enabled);

	// Returns true when the message has been fully handled. WM_INPUT is passed to
	// DefWindowProc internally after reading its payload, as required by Win32.
	bool HandleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam, LRESULT &result);

	// Return current held states and edge events, then clear edge/delta accumulators.
	InputFrame ConsumeFrame();

	bool IsActive() const { return m_Active; }

private:
	void SetActive(bool active);
	bool RegisterRawMouse(bool enable);
	void UpdateClipRect();
	void CenterCursor(InputFrame *frame = nullptr);
	void RestoreCursor();
	void ResetInputs();
	void SetKey(UINT key, bool down, bool repeated);
	void SetMouseButton(int index, bool down);

	HWND m_Hwnd{};
	bool m_Initialized{};
	bool m_Active{};
	bool m_WantsCapture{true};
	bool m_RawRegistered{};
	bool m_AbsoluteMouse{};
	bool m_ClipApplied{};
	POINT m_Click{};
	int m_CursorHideCalls{};
	std::array<bool, 256> m_KeysDown{};
	std::array<bool, 256> m_KeysPressed{};
	std::array<bool, 256> m_KeysReleased{};
	std::array<bool, 5> m_MouseDown{};
	std::array<bool, 5> m_MousePressed{};
	std::array<bool, 5> m_MouseReleased{};
	int m_MouseDx{};
	int m_MouseDy{};
	int m_Wheel{};
};
