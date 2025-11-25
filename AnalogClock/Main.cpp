#include "wtaRectangle.hpp"

#include <ctime>
#include <string>

constexpr auto TIMER_ID(1);
constexpr auto PEN_WIDTH(5);
constexpr auto HOUR_LENGTH(.5);
constexpr auto MINUTE_LENGTH(.75);
constexpr auto SECOND_LENGTH(.9);

LRESULT CALLBACK WindowProc(HWND, UINT, WPARAM, LPARAM);

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE, PWSTR, int nCmdShow)
{
	auto szClassName(L"AnalogClock");

	const WNDCLASSEXW wc
	{
		.cbSize{sizeof(WNDCLASSEXW)},
		.style{CS_HREDRAW | CS_VREDRAW},
		.lpfnWndProc{WindowProc},
		.cbClsExtra{},
		.cbWndExtra{},
		.hInstance{hInstance},
		.hIcon{LoadIconW(nullptr, IDI_APPLICATION)},
		.hCursor{LoadCursorW(nullptr, IDC_ARROW)},
		.hbrBackground{static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH))},
		.lpszMenuName{nullptr},
		.lpszClassName{szClassName},
		.hIconSm{nullptr}
	};

	const auto regClass(RegisterClassExW(&wc));

	if(!regClass)
	{
		return FALSE;
	}

	const wta::iPoint_t dimensions(600);
	auto hwnd(CreateWindowExW(0, szClassName, L"Analog Clock", WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
		dimensions.getx(), dimensions.gety(), nullptr, nullptr, hInstance, nullptr));

	ShowWindow(hwnd, nCmdShow);
	UpdateWindow(hwnd);

	MSG msg{};

	while(GetMessageW(&msg, nullptr, 0, 0))
	{
		TranslateMessage(&msg);
		DispatchMessageW(&msg);
	}

	return static_cast<int>(msg.wParam);
}

void DrawClock(const wta::Rectangle_t& rect)
{
	const auto width(rect.getRECT().right - rect.getRECT().left);
	const auto height(rect.getRECT().bottom - rect.getRECT().top);
	const auto size(std::min(width, height));
	const auto centerX(rect.getRECT().left + width / 2);
	const auto centerY(rect.getRECT().top + height / 2);
	const auto radius(size / 2 - 10);

	SelectObject(rect.getHDC(), GetStockObject(WHITE_PEN));
	SelectObject(rect.getHDC(), GetStockObject(NULL_BRUSH));
	Ellipse(rect.getHDC(), centerX - radius, centerY - radius, centerX + radius, centerY + radius);

	for(int i(1); i <= 12; ++i)
	{
		const auto angle(static_cast<double>(i) * std::numbers::pi / 6.);
		const auto textRadius(radius - 30);
		const auto x(centerX + static_cast<int>(textRadius * std::sin(angle)));
		const auto y(centerY - static_cast<int>(textRadius * std::cos(angle)));
		auto text(std::to_wstring(i));
		SetTextColor(rect.getHDC(), wta::WHITE);
		SetBkMode(rect.getHDC(), TRANSPARENT);
		TextOutW(rect.getHDC(), x - 10, y - 10, text.c_str(), static_cast<int>(text.length()));
	}

	const auto now(std::time(nullptr));
	std::tm localTime{};
	localtime_s(&localTime, &now);

	const auto secondAngle(static_cast<double>(localTime.tm_sec) * std::numbers::pi / 30.);
	const auto minuteAngle((static_cast<double>(localTime.tm_min) + static_cast<double>(localTime.tm_sec) / 60.) * std::numbers::pi / 30.);
	const auto hourAngle((localTime.tm_hour % 12 + static_cast<double>(localTime.tm_min) / 60.) * std::numbers::pi / 6.);

	auto penHour(CreatePen(PS_SOLID, PEN_WIDTH, wta::WHITE));
	auto penMinute(CreatePen(PS_SOLID, PEN_WIDTH, wta::WHITE));
	auto penSecond(CreatePen(PS_SOLID, 1, wta::WHITE));
	auto oldPen(SelectObject(rect.getHDC(), penHour));

	MoveToEx(rect.getHDC(), centerX, centerY, nullptr);
	LineTo(rect.getHDC(),
		centerX + static_cast<int>(radius * HOUR_LENGTH * std::sin(hourAngle)),
		centerY - static_cast<int>(radius * HOUR_LENGTH * std::cos(hourAngle)));

	SelectObject(rect.getHDC(), penMinute);
	MoveToEx(rect.getHDC(), centerX, centerY, nullptr);
	LineTo(rect.getHDC(),
		centerX + static_cast<int>(radius * MINUTE_LENGTH * std::sin(minuteAngle)),
		centerY - static_cast<int>(radius * MINUTE_LENGTH * std::cos(minuteAngle)));

	SelectObject(rect.getHDC(), penSecond);
	MoveToEx(rect.getHDC(), centerX, centerY, nullptr);
	LineTo(rect.getHDC(),
		centerX + static_cast<int>(radius * SECOND_LENGTH * std::sin(secondAngle)),
		centerY - static_cast<int>(radius * SECOND_LENGTH * std::cos(secondAngle)));

	SelectObject(rect.getHDC(), oldPen);
	DeleteObject(penHour);
	DeleteObject(penMinute);
	DeleteObject(penSecond);
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	LRESULT ret{};

	switch(msg)
	{
	case WM_CREATE:
		SetTimer(hwnd, TIMER_ID, 1000, nullptr);
		break;

	case WM_DESTROY:
		KillTimer(hwnd, TIMER_ID);
		PostQuitMessage(0);
		break;

	case WM_KEYDOWN:
		if(wParam == VK_ESCAPE)
		{
			PostMessageW(hwnd, WM_CLOSE, wParam, lParam);
		}
		break;

	case WM_PAINT:
	{
		const wta::Paint_t pnt(hwnd);
		DrawClock(pnt);
		break;
	}

	case WM_TIMER:
		if(wParam == TIMER_ID)
		{
			InvalidateRect(hwnd, nullptr, TRUE);
		}
		break;

	default:
		ret = DefWindowProcW(hwnd, msg, wParam, lParam);
	}

	return ret;
}
