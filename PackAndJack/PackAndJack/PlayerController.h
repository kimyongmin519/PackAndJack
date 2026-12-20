#pragma once
#include "Object.h"
#include "Camera.h"
#include "Enums.h"
#include <functional>

class Scene;
class Jack;
class Pack;
class PlayerController :  public Object
{
public:
	void Init(Scene& scene, Vec2 mapSize);
	void Update() override;

	void ChangeView(ViewMode mode);
	float GetCctvBattery() const { return m_cctvBattery; }
public:

	Jack* GetJack() const
	{
		return m_jack;
	}

	Pack* GetPack() const
	{
		return m_pack;
	}

	ViewMode GetMode() const
	{
		return m_viewMode;
	}

	Camera* GetActiveCam() const
	{
		return m_activeCam;
	}

	const Camera& GetJackCam() const
	{
		return m_jackCam;
	}

	void SetViewChangedCallback(const std::function<void()>& callback)
	{
		m_onViewChanged = callback;
	}

private:
	Jack* m_jack = nullptr;
	Pack* m_pack = nullptr;

	Camera m_jackCam;
	Camera m_packCam;

	Camera* m_activeCam = nullptr;

	ViewMode m_viewMode = ViewMode::Jack;

	std::function<void()> m_onViewChanged;


	float m_cctvBattery = 1.f;
};

