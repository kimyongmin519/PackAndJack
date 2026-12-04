#include "pch.h"
#include "Animator.h"
#include "Animation.h"
#include "ResourceManager.h"
void Animator::Update()
{
	if (m_cur != nullptr)
		m_cur->Update();
}

void Animator::Render(HDC hdc)
{
	if (m_cur != nullptr)
		m_cur->Render(hdc);
}

void Animator::Play(const wstring& name)
{
	Animation* next = FindAnimation(name);
	if (next == nullptr)
		return;
	if (next == m_cur && !m_cur->IsFinished())
		return;
	m_cur = next;
	m_cur->Reset();
}

Animation* Animator::AddAnimation(const wstring& name, const wstring& texKey, Vec2 lt, Vec2 size, Vec2 step, int count, float frameTime, bool loop)
{
	Texture* tex = GET_SINGLE(ResourceManager)->GetTexture(texKey);
	if (tex == nullptr)
		return nullptr;
	auto anim = std::make_unique<Animation>(this, tex, lt, size, step, count, frameTime, loop);
	Animation* raw = anim.get();
	m_anims[name] = std::move(anim);
	return raw;
}

Animation* Animator::FindAnimation(const wstring& name) const
{
	auto iter = m_anims.find(name);
	if (iter == m_anims.end())
		return nullptr;
	return iter->second.get();
}
