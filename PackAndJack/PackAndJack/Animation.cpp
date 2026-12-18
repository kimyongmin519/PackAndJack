#include "pch.h"
#include "Animation.h"
#include "Animator.h"
#include "Object.h"
#include "Texture.h"
Animation::Animation(Animator* animator, Texture* tex,
	Vec2 lt, Vec2 size, Vec2 step,
	int count, float frameTime, bool loop)
	: m_animator(animator)
	, m_tex(tex)
	, m_lt(lt)
	, m_size(size)
	, m_step(step)
	, m_count(std::max(count, 1))
	, m_frameTime(std::max(frameTime, 0.001f))
	, m_loop(loop)
{
	//m_frameEvents.reserve(m_count);
	m_frameEvents.resize(m_count);
}
void Animation::Reset()
{
	m_frameIndex = 0;
	m_timer = 0.f;
	m_finished = false;
	if (m_startEvent)
		m_startEvent();
	if (IsCurrent())
		EnterFrame(0);
}


void Animation::Update()
{
	if (m_finished || m_frameTime <= 0.f)
		return;

	m_timer += fDT * m_playbackSpeed;

	while (m_timer >= m_frameTime)
	{
		m_timer -= m_frameTime;

		if (m_frameIndex + 1 < m_count)
		{
			++m_frameIndex;
		}
		else
		{
			if (!m_loop)
				m_finished = true;
			if (m_endEvent)
				m_endEvent();
			if (m_finished || !IsCurrent())
				return;
			m_frameIndex = 0;
		}

		EnterFrame(m_frameIndex);

		if (!IsCurrent())
			return;
	}
}


void Animation::Render(HDC hdc)
{
	if (m_tex == nullptr)
		return;
	Object* owner = m_animator->GetOwner();
	Render(hdc,owner->GetPos(), owner->GetSize(), 0.f);
}

void Animation::Render(HDC hdc, Vec2 pos, Vec2 size, float angle)
{
	if (m_tex == nullptr)
		return;

	const bool isFlip = m_animator->GetFlipX();

	// 원본에서 읽을 곳: 지금 칸 = 첫 칸 + step × 몇 번째
	int sx = static_cast<int>(m_lt.x + m_step.x * m_frameIndex);
	int sy = static_cast<int>(m_lt.y + m_step.y * m_frameIndex);
	int sw = static_cast<int>(m_size.x);
	int sh = static_cast<int>(m_size.y);

	if (isFlip)
		sx = m_tex->GetWidth() - (sx + sw);

	if (angle == 0.f)
	{
		RECT r = Utils::MakeRect(pos, size);
		::TransparentBlt(hdc, r.left, r.top, r.right - r.left, r.bottom - r.top,
			m_tex->GetTextureDC(isFlip), sx, sy, sw, sh, RGB(255, 0, 255));

		return;
	}
	
	const float radian = DegToRad(angle);
	const Vec2 halfSize = size / 2.f;

	const Vec2 leftTop =
		pos + Vec2{ -halfSize.x, -halfSize.y }.Rotated(radian);
	const Vec2 rightTop =
		pos + Vec2{ halfSize.x, -halfSize.y }.Rotated(radian);
	const Vec2 leftBottom =
		pos + Vec2{ -halfSize.x, halfSize.y }.Rotated(radian);

	POINT points[3] = {
		{ std::lround(leftTop.x), std::lround(leftTop.y) },
		{ std::lround(rightTop.x), std::lround(rightTop.y) },
		{ std::lround(leftBottom.x), std::lround(leftBottom.y) }
	};

	//0더, 180도처럼 변이 수평으로 그릴 때만 
	if (points[0].y == points[1].y &&
		points[0].x == points[2].x)
	{
		points[2].x += 1;
	}

	::PlgBlt(hdc, points,
		m_tex->GetTextureDC(),
		sx, sy, sw, sh,
		m_tex->GetMask(), sx, sy);
}


void Animation::AddFrameEvent(int frame, std::function<void()> fn)
{
	if (frame < 0 || frame >= m_count)
		return;
	m_frameEvents[frame] = std::move(fn);
}

void Animation::EnterFrame(int frame)
{
	if (m_frameEvents[frame])
		m_frameEvents[frame]();
}

bool Animation::IsCurrent() const
{
	return m_animator->GetCurrent() == this;
}
