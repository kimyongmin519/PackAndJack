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

	m_timer += fDT;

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
	bool isFlip = m_animator->GetFlipX();
	// 원본에서 읽을 곳: 지금 칸 = 첫 칸 + step × 몇 번째
	int sx = (int)(m_lt.x + m_step.x * m_frameIndex);
	int sy = (int)(m_lt.y + m_step.y * m_frameIndex);
	int sw = (int)m_size.x;
	int sh = (int)m_size.y;
	if (isFlip)
		sx = m_tex->GetWidth() - (sx + sw);
	RECT r = Utils::MakeRect(owner->GetPos(), owner->GetSize());
	::TransparentBlt(hdc, r.left, r.top, r.right - r.left, r.bottom - r.top,
		m_tex->GetTextureDC(isFlip), sx, sy, sw, sh, RGB(255, 0, 255));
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
