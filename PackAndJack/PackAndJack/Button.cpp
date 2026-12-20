#include "pch.h"
#include "Button.h"
#include "Object.h"
#include "Input.h"
#include "Core.h"
#include "SoundManager.h"

bool Button::IsMouseInside() const
{
	const Object* owner = GetOwner();

	const Vec2 center = owner->GetPos();
	const Vec2 harfSize = owner->GetSize() / 2.f;

	const Vec2 minPoint = center - harfSize;
	const Vec2 maxPoint = center + harfSize;

	Vec2 mousePos = Input::GetMousePos();

	if (m_inputWindow != nullptr)
	{
		POINT cursor = {};
		if (!::IsWindowVisible(m_inputWindow) ||
			!::GetCursorPos(&cursor) ||
			::WindowFromPoint(cursor) != m_inputWindow ||
			!::ScreenToClient(m_inputWindow, &cursor))
			return false;

		mousePos = { cursor.x, cursor.y };
	}

	return mousePos.x >= minPoint.x &&
		mousePos.x <= maxPoint.x &&
		mousePos.y >= minPoint.y &&
		mousePos.y <= maxPoint.y;
}

void Button::Update()
{
	if (!m_interactable)
	{
		m_pressStartedInside = false;
		m_state = ButtonState::Disabled;
		return;
	}

	//현재 활성화 (마우스 인풋 받는) 창 핸들
	const HWND foregroundWnd = ::GetForegroundWindow();

	const bool isGameActive =
		foregroundWnd != nullptr &&
		::GetAncestor(foregroundWnd, GA_ROOTOWNER) == GET_SINGLE(Core)->GetHwnd();

	//창이 비활성화되면 진행 중인 프레스를 취소.
	if (!isGameActive)
	{
		m_pressStartedInside = false;
		m_state = ButtonState::Normal;
		return;
	}

	const bool isInside = IsMouseInside();

	//누르는 순간, 이 버튼 안에서 시작해ㅆ는지 기록.
	if (Input::GetKeyDown(Key::LBUTTON))
		m_pressStartedInside = isInside;

	bool clicked = false;

	//이 버튼에서 누르기 시작하고, 안에서 떼야 클릭.
	if (Input::GetKeyUp(Key::LBUTTON))
	{
		clicked = m_pressStartedInside && isInside;
		m_pressStartedInside = false;
	}

	//현재 표시 상태 결정
	if (!isInside)
	{
		m_state = ButtonState::Normal;
	}
	else if (m_pressStartedInside && Input::GetKey(Key::LBUTTON))
	{
		m_state = ButtonState::Pressed;
	}
	else
	{
		m_state = ButtonState::Hovered;
	}

	UpdateVisualScale(clicked);

	if (clicked && m_onClick)
	{
		m_onClick();
		GET_SINGLE(SoundManager)->Play("Button");
	}
}

void Button::UpdateVisualScale(bool clicked)
{
	const bool highlighted =
		m_state == ButtonState::Hovered ||
		m_state == ButtonState::Pressed;

	const float targetScale = highlighted ? 1.075f : 1.f;

	if (clicked)
	{
		m_visualScale = 1.15f;
		return;
	}

	const float t = std::min(Time::GetUnscaledDT() * 14.f, 1.f);
	m_visualScale = std::lerp(m_visualScale, targetScale, t);
}

void Button::SetInteractable(bool interactable)
{
	if (m_interactable == interactable)
		return;

	m_interactable = interactable;
	m_pressStartedInside = false;

	m_state = interactable ?
		ButtonState::Normal : ButtonState::Disabled;
}

void Button::SetClickCallback(const std::function<void()>& callback)
{
	m_onClick = callback;
}


