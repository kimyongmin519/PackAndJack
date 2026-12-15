#include "pch.h"
#include "Button.h"
#include "StageScene.h"
#include "ResourceManager.h"
#include "SceneManager.h"

void StageScene::Init()
{
	Object* btnObj = AddObject<Object>(Layer::Default);

	btnObj->SetPos({WINDOW_WIDTH * 0.5f,WINDOW_HEIGHT * 0.75f});
	btnObj->SetSize({ 260.f, 90.f });

	m_startBtnTex = GET_SINGLE(ResourceManager)->GetTexture(L"Rob_Start_Btn");
	m_startBtn = btnObj->AddComponent<Button>();
	m_startBtn->SetClickCallback([]()
		{
			GET_SINGLE(SceneManager)->TransitionTo(L"MainGame");
		});
}

void StageScene::OnRender(HDC hdc)
{
	if (m_startBtn == nullptr)
		return;
	
	const Object* owner = m_startBtn->GetOwner();
	const Vec2 pos = owner->GetPos();
	const Vec2 size = owner->GetSize() * m_startBtn->GetVisualScale();

	Utils::DrawTexture(hdc,m_startBtnTex,pos,size);
}

void StageScene::OnRelease()
{
	m_startBtn = nullptr;
	m_startBtnTex = nullptr;
}
