#include "pch.h"
#include "Valuable.h"
#include "Jack.h"
#include "Camera.h"
#include "ResourceManager.h"
#include "Core.h"
#include <functional>

void Valuable::Init(ValuableType type)
{
    ResourceManager* resourceManager = GET_SINGLE(ResourceManager);

    switch (type)
    {
    case ValuableType::Money:
        m_texture = resourceManager->GetTexture(L"Money_Item");
        m_outlineTexture = resourceManager->GetTexture(L"Money_Item_Outline");
        m_value = 50;
        break;
    case ValuableType::Ramen:
        m_texture = resourceManager->GetTexture(L"Ramen_Item");
        m_outlineTexture = resourceManager->GetTexture(L"Ramen_Item_Outline");
        m_value = 20;
        break;
    case ValuableType::Snack:
        m_texture = resourceManager->GetTexture(L"Snack_Item");
        m_outlineTexture = resourceManager->GetTexture(L"Snack_Item_Outline");
        m_value = 10;
        break;
    }
}

void Valuable::Update()
{
	if (m_collected)
		return;

	if (!CanInteract() || !GET_KEY(Key::LBUTTON))
	{
		m_collectElapsed = 0.f;
		return;
	}

	m_collectElapsed += fDT;

	if (m_collectElapsed >= COLLECT_DURATION)
	{
		m_collectElapsed = COLLECT_DURATION;
		m_collected = true;

		if (m_onCollected != nullptr)
			m_onCollected(this);
	}
}

void Valuable::Render(HDC hdc)
{
	if (m_collected || m_camera == nullptr)
		return;

	bool isPackMode = GET_SINGLE(Core)->GetisPackMode();

	const Vec2 screenPosition = m_camera->WorldToScreen(GetPos());
	const Vec2 screenSize = GetSize() * m_camera->GetZoom();
	const Texture* texture = (IsMouseOver() && CanInteract()) || isPackMode ? m_outlineTexture : m_texture;
	Utils::DrawTexture(hdc, texture, screenPosition, screenSize);
}

void Valuable::RenderUI(HDC hdc)
{
	if (m_collected || m_camera == nullptr)
		return;

	RenderProgressBar(hdc);
}

void Valuable::SetCollectedCallback(const std::function<void(Valuable*)>& callback)
{
	m_onCollected = callback;
}

void Valuable::RenderProgressBar(HDC hdc)
{
	if (m_collectElapsed <= 0.f)
		return;

	//귀중품의 위쪽 중앙을 화면 좌표로 변환
	const Vec2 worldTop = GetPos() - Vec2{ 0.f, GetSize().y * 0.5f };

	const Vec2 screenTop =m_camera->WorldToScreen(worldTop);
	const LONG left = static_cast<LONG>(std::lround(screenTop.x - PROGRESS_BAR_WIDTH * 0.5f));
	const LONG top = static_cast<LONG>(std::lround(screenTop.y - PROGRESS_BAR_GAP - PROGRESS_BAR_HEIGHT));
	const LONG width =static_cast<LONG>(PROGRESS_BAR_WIDTH); 
	const LONG height =static_cast<LONG>(PROGRESS_BAR_HEIGHT);

	RECT backgroundArea = {
		left, top, left + width, top + height
	};
	HBRUSH backgroundBrush =::CreateSolidBrush(RGB(40, 40, 40));

	::FillRect(hdc, &backgroundArea, backgroundBrush);
	::DeleteObject(backgroundBrush);

	const float progress = std::clamp(
		m_collectElapsed / COLLECT_DURATION, 0.f, 1.f);

	RECT fillArea = backgroundArea;
	fillArea.right = left + static_cast<LONG>(
		std::lround(width * progress));

	HBRUSH progressBrush = ::CreateSolidBrush(RGB(255, 210, 0));

	::FillRect(hdc, &fillArea, progressBrush);
	::DeleteObject(progressBrush);
}

bool Valuable::CanInteract() const
{
	if (m_collected || m_jack == nullptr || m_camera == nullptr)
		return false;

	if (!m_jack->CanCollectValuables()) //여기서 잭이 가방을 들고 있고 움직일 수 있는 상태인가? 를 본다.
		return false;

	const Vec2 position = GetPos();
	const Vec2 halfSize = GetSize() / 2.f;

	const Vec2 leftTop = position - halfSize;
	const Vec2 rightBottom = position + halfSize;

	//귀중품 영역에서 잭과 가장 가까운 점.
	const Vec2 jackPosition = m_jack->GetPos();

	//잭의 x,y좌표를 귀중품의 좌우 범위 안으로 제한시키면 가장 가까운 점이 나온다.
	const Vec2 closestPoint = {
		std::clamp(jackPosition.x, leftTop.x, rightBottom.x),
		std::clamp(jackPosition.y, leftTop.y, rightBottom.y)
	};

	const Vec2 difference = jackPosition - closestPoint;

	if (difference.LengthSquared() > INTERACT_DISTANCE * INTERACT_DISTANCE)
	{
		return false;
	}

	return IsMouseOver();
}

bool Valuable::IsMouseOver() const
{
	if (m_collected || m_camera == nullptr)
		return false;

	const Vec2 halfSize = GetSize() / 2.f;
	const Vec2 leftTop = GetPos() - halfSize;
	const Vec2 rightBottom = GetPos() + halfSize;

	// 마우스도 월드 좌표로 변환해서 비교.
	const Vec2 mouseWorldPosition = m_camera->ScreenToWorld(Input::GetMousePos());

	return mouseWorldPosition.x >= leftTop.x &&
		mouseWorldPosition.x <= rightBottom.x &&
		mouseWorldPosition.y >= leftTop.y &&
		mouseWorldPosition.y <= rightBottom.y;
}
