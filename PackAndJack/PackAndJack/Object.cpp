#include "pch.h"
#include "Object.h"

Object::Object()
	: m_pos{}
	, m_size{}
	, m_active(true)
{
}

Object::~Object()
{
	m_components.clear();
}

void Object::ComponentUpdate()
{
	for (auto& com : m_components)
		com->Update();
}

void Object::ComponentRender(HDC hdc)
{
	for (auto& com : m_components)
		com->Render(hdc);
}

void Object::ComponentFixedUpdate(float dt)
{
	for (auto& comp : m_components)
		comp->FixedUpdate(dt);
}

//void Object::Render(HDC hdc)
//{
//	Utils::DrawRect(hdc, m_pos, m_size);
//}
