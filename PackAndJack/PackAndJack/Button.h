#pragma once
#include "Component.h"
#include <functional>

enum class ButtonState
{
	Normal,
	Hovered,
	Pressed,
	Disabled
};

class Button : public Component
{
public:
	void Update() override;

	void SetInteractable(bool interactable);
	bool IsInteractable() const { return m_interactable; }

	ButtonState GetState() const { return m_state; }

	void SetClickCallback(const std::function<void()>& callback);
	float GetVisualScale() const { return m_visualScale;	 }
	void SetInputWindow(HWND window)
	{
		m_inputWindow = window;
	}
private:
	bool IsMouseInside() const;
	void UpdateVisualScale(bool clicked);
private:
	float m_visualScale = 1.f;
	ButtonState	m_state = ButtonState::Normal;
	bool m_interactable = true;
	bool m_pressStartedInside = false;

	std::function<void()> m_onClick;

	HWND m_inputWindow = nullptr;
};