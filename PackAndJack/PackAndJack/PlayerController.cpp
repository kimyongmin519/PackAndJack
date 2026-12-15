#include "pch.h"
#include "PlayerController.h"
#include "Scene.h"
#include "Jack.h"
#include "Pack.h"
#include "Core.h"

const float JACK_CAM_WIDTH = 960.f;
const float JACK_CAM_HEIGHT = 540.f;

void PlayerController::Init(Scene& scene, Vec2 mapSize)
{
	//잭 부분
	m_jack = scene.AddObject<Jack>(Layer::Player);
	m_jack->SetPos({ mapSize.x / 2.f, mapSize.y / 10.f});

	m_jackCam.SetMapSize(mapSize);
	m_jackCam.SetTarget(m_jack);
	m_jackCam.SetViewSize({ JACK_CAM_WIDTH, JACK_CAM_HEIGHT });

	//팩 부분
	m_pack = scene.AddObject<Pack>(Layer::Default);

	m_packCam.SetMapSize(mapSize);
	m_packCam.SetTarget(nullptr);
	m_packCam.SetPos(mapSize / 2.f); //맵 중심으로

	const float zoomX = WINDOW_WIDTH / mapSize.x;
	const float zoomY = WINDOW_HEIGHT / mapSize.y;
	const float fitZoom = std::min(zoomX, zoomY);

	m_packCam.SetViewSize({ WINDOW_WIDTH / fitZoom, WINDOW_HEIGHT / fitZoom }); //맵 전체가 화면에 들어오도록 팩 시점 크기를 조정.
	m_pack->SetCamera(&m_packCam);

	ChangeView(ViewMode::Jack);
}

void PlayerController::Update()
{
	if (m_jack == nullptr || m_pack == nullptr)
		return;

	if (GET_KEYDOWN(Key::TAB))
	{
		const ViewMode nextMode =
			m_viewMode == ViewMode::Jack ? ViewMode::Pack : ViewMode::Jack;

		ChangeView(nextMode);

		GET_SINGLE(Core)->PlayViewSwitchNoise();
	}
}

void PlayerController::ChangeView(ViewMode mode)
{
	if (m_jack == nullptr || m_pack == nullptr)
		return;

	m_viewMode = mode;

	const bool isPack = m_viewMode == ViewMode::Pack;

	m_activeCam = isPack ? &m_packCam : & m_jackCam;
	
	m_jack->SetCamera(m_activeCam);
	//조작할 녀석 선택
	m_jack->SetMoveEnabled(!isPack);
	m_pack->SetControlEnabled(isPack);

	GET_SINGLE(Core) -> SetPackMode(isPack); //뭐로 메인창 렌더할지도 설정해주기

	if (m_onViewChanged != nullptr) //포인터는 아니지만 명시적으로 표현하기 위해
	{
		m_onViewChanged();
	}
}