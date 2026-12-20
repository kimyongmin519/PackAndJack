#include "pch.h"
#include "CollisionManager.h"
#include "Collider.h"
#include "BoxCollider.h"
#include "CircleCollider.h"
#include "Object.h"
#include "Rigidbody.h"
#include "Raycast.h"

// AABB: 가로도 겹치고 세로도 겹치면
static bool AABB(Vec2 centerA, Vec2 halfA, Vec2 centerB, Vec2 halfB)
{
	return std::fabs(centerA.x - centerB.x) < halfA.x + halfB.x
		&& std::fabs(centerA.y - centerB.y) < halfA.y + halfB.y;
}

// 원끼리: 중심 거리 < 반지름 합
static bool CircleCircle(Vec2 centerA, float radiusA, Vec2 centerB, float radiusB)
{
	float r = radiusA + radiusB;
	return (centerA - centerB).LengthSquared() < r * r;
}
// 사각형-원: 원 중심을 사각형 기준 좌표로 (돌린 사각형이면 반대로 돌려서)
//    사각형 안에서 원 중심과 가장 가까운 점-> 그 점까지 거리 < 반지름
static bool BoxCircle(Vec2 centerBox, Vec2 halfBox, float rad, Vec2 circleCenter, float radius)
{
	Vec2 local = (circleCenter - centerBox).Rotated(-rad);
	Vec2 closest{ std::clamp(local.x, -halfBox.x, halfBox.x), std::clamp(local.y, -halfBox.y, halfBox.y) };
	return (local - closest).LengthSquared() < radius * radius;
}
// type먼지 확인했음. const 붙인건 const로 들어와서
static Vec2 GetBoxHalfSize(const Collider* c) { return static_cast<const BoxCollider*>(c)->GetSize() / 2.f; }
static float GetRadius(const Collider* c) { return static_cast<const CircleCollider*>(c)->GetRadius(); }

// 얼마나 잘 밀리냐?
static float GetMoveRatio(const Rigidbody* rb)
{
	// Rigidbody 가 없거나 키네마틱이면 안 밀린다
	if (rb == nullptr || rb->IsKinematic())
		return 0.f;
	// 1 / 질량. 무거울수록 작은 수.
	// ex. 무게 1 -> 1(잘밀림), 2-> 1/2(반만 밀림)
	return 1.f / rb->GetMass();
}

// 얼마나 어느쪽으로 침투해 있냐?
static bool Penetration(const Collider* a, const Collider* b, Vec2& normal, float& depth)
{
	// normal: a->b 벡터
	// depth: 침투한 픽셀(이만큼 겹침)

	// 사각형-원 하나로 체크하고 방향 뒤집기
	if (a->GetType() == ColliderType::Circle && b->GetType() == ColliderType::Box)
	{
		bool isHit = Penetration(b, a, normal, depth);
		normal = -normal;
		return isHit;
	}
	// a 중심 -> b 중심
	Vec2 aToB = b->GetCenter() - a->GetCenter();

	// 1. 원-원: 중심을 잇는 방향으로 (반지름 합 - 거리)
	if (a->GetType() == ColliderType::Circle)
	{
		float radiusSum = GetRadius(a) + GetRadius(b);
		float dist = aToB.Length();
		if (dist >= radiusSum)
			return false;
		// 완전히 같은 자리면 위로
		normal = (dist > 0.0001f) ? aToB / dist : Vec2{ 0.f, -1.f };
		depth = radiusSum - dist;
		return true;
	}

	Vec2 halfA = GetBoxHalfSize(a);
	// 2. 사각형-사각형: x 로 얼마나, y 로 얼마나 겹쳤나. 덜 겹친 쪽으로 민다
	if (b->GetType() == ColliderType::Box)
	{
		Vec2 halfB = GetBoxHalfSize(b);
		float overlapX = halfA.x + halfB.x - std::fabs(aToB.x);
		float overlapY = halfA.y + halfB.y - std::fabs(aToB.y);
		if (overlapX <= 0.f || overlapY <= 0.f)
			return false;
		if (overlapX < overlapY)
		{
			// 옆으로 (b 가 오른쪽이면 +x)
			normal = { aToB.x >= 0.f ? 1.f : -1.f, 0.f };
			depth = overlapX;
		}
		else
		{
			// 위아래로 (b 가 아래면 +y)
			normal = { 0.f, aToB.y >= 0.f ? 1.f : -1.f };
			depth = overlapY;
		}
		return true;
	}

	// 3. 사각형-원: 사각형 안에서 원 중심에 가장 가까운 점
	float radius = GetRadius(b);
	Vec2 closest{ std::clamp(aToB.x, -halfA.x, halfA.x), std::clamp(aToB.y, -halfA.y, halfA.y) };
	Vec2 diff = aToB - closest;
	float distSq = diff.LengthSquared();
	if (distSq > 0.0001f)
	{
		float dist = std::sqrt(distSq);
		if (dist >= radius)
			return false;
		normal = diff / dist;
		depth = radius - dist;
	}
	else
	{
		// 원 중심이 사각형 안: 가까운 변 쪽으로 빼낸다
		float edgeX = halfA.x - std::fabs(aToB.x), edgeY = halfA.y - std::fabs(aToB.y);
		if (edgeX < edgeY) { normal = { aToB.x >= 0.f ? 1.f : -1.f, 0.f }; depth = edgeX + radius; }
		else { normal = { 0.f, aToB.y >= 0.f ? 1.f : -1.f }; depth = edgeY + radius; }
	}
	return true;
}

void CollisionManager::Resolve(Collider* a, Collider* b)
{
	// 트리거는 알림만
	if (a->IsTrigger() || b->IsTrigger())
		return;
	Rigidbody* rbA = a->GetOwner()->GetComponent<Rigidbody>();
	Rigidbody* rbB = b->GetOwner()->GetComponent<Rigidbody>();

	// 얼마나 잘 밀리나
	float moveA = GetMoveRatio(rbA), moveB = GetMoveRatio(rbB);

	// 둘 다 안 움직이는 것은 리턴ㅇ
	if (moveA + moveB <= 0.f)
		return;

	Vec2 normal; // a콜라이더에서 b 콜라이더
	float depth = 0.f;
	if (!Penetration(a, b, normal, depth))
		return;

	// 위치 보정: ( 겹침 - 허용치) × 80% 를 가벼운 쪽이 더 많이
	float push = std::max(depth - CONTACT_SLOP, 0.f) * CORRECTION / (moveA + moveB);
	a->GetOwner()->Translate(normal * (-push * moveA)); // a는 반대쪽으로
	b->GetOwner()->Translate(normal * (push * moveB)); // b는 n쪽으로


	// 속도 보정 - n방향으로 b가 a에서 멀어지는 속도(음수면 다가가는ㄴ중인거)
	Vec2 velocityA = rbA ? rbA->GetVelocity() : Vec2{};
	Vec2 velocityB = rbB ? rbB->GetVelocity() : Vec2{};
	float approach = (velocityB - velocityA).Dot(normal);
	if (approach < 0.f)
	{
		float bounce = std::max(rbA ? rbA->GetBounce() : 0.f, rbB ? rbB->GetBounce() : 0.f);
		// 느리게 닿으면 안 튄다 (바닥에 서 있을 때 중력만큼 떨리는 것 방지)
		if (-approach < BOUNCE_MIN_SPEED)
			bounce = 0.f;
		// 얼마나 세게 떼[어 놓냐임 위치보정처럼 양쪽에다가 줌
		float impulse = -(1.f + bounce) * approach / (moveA + moveB);       // 충격량 크기
		if (moveA > 0.f) rbA->SetVelocity(velocityA - normal * (impulse * moveA));
		if (moveB > 0.f) rbB->SetVelocity(velocityB + normal * (impulse * moveB));
	}

	// 바닥 판정 ↓cos45정도값임, 상대가 내 발밑이면 서있는거
	if (normal.y > 0.7f && rbA) rbA->SetGrounded(true);
	if (normal.y < -0.7f && rbB) rbB->SetGrounded(true);
}
void CollisionManager::Update()
{
	// 충돌 모양 보기 켜기/끄기
	/*if (GET_KEYDOWN(Key::F1))
		Collider::ToggleShow();*/

	// 1. 이번 프레임 검사할 것만 레이어별 통에 (꺼진 것 빼고)
	for (vector<Collider*>& list : m_byLayer)
		list.clear();
	for (Collider* collider : m_colliders)
	{
		Object* owner = collider->GetOwner();
		if (owner->IsActive())
			m_byLayer[(UINT)owner->GetLayer()].push_back(collider);
	}

	for (auto iter = m_contacts.begin(); iter != m_contacts.end(); ++iter)
		iter->second.isTouch = false;

	// 2. 켜진 레이어 쌍만 검사 (표가 대칭이라 col 은 row 부터)
	for (UINT row = 0; row < (UINT)Layer::END; ++row)
	{
		for (UINT col = row; col < (UINT)Layer::END; ++col)
		{
			if (m_layerMask[row] & (1 << col))
				CollisionLayerUpdate((Layer)row, (Layer)col);
		}
	}

	// 3. 안닿은거 -> Exit
	ProcessExit();
}


void CollisionManager::Clear()
{
	// 씬이 통째로 사라지니 Exit 없이 비운다
	m_contacts.clear();
	// 레이어 표는 씬마다 Init 에서 다시
	for (UINT& mask : m_layerMask)
		mask = 0;
}

void CollisionManager::SetLayerCollision(Layer a, Layer b, bool on)
{
	UINT row = (UINT)a, col = (UINT)b;
	if (row > col)
		std::swap(row, col);          // 작은 쪽을 행으로
	if (on)
		m_layerMask[row] |= (1 << col);
	else
		m_layerMask[row] &= ~(1 << col);
}

bool CollisionManager::IsLayerCollision(Layer a, Layer b) const
{
	UINT row = (UINT)a, col = (UINT)b;
	if (row > col)
		std::swap(row, col);          // 읽을 때도 똑같이
	return (m_layerMask[row] & (1 << col)) != 0;
}

void CollisionManager::Register(Collider* collider)
{
	m_colliders.push_back(collider);
}

void CollisionManager::Unregister(Collider* collider)
{
	///*for (auto it = m_colliders.begin(); it != m_colliders.end();)
	//{
	//	if (it -> ? ? ? )
	//		it = m_colliders.erase(it);
	//	else
	//		++it;
	//}*/
	//// erase remove 패턴
	//m_colliders.erase
	//(std::remove(m_colliders.begin(), m_colliders.end(), collider));

	// 이 값과 같은 것을 vector 에서 지운다 (C++20)
	std::erase(m_colliders, collider);
	// 닿아 있던 상대에게 Exit.
	for (auto it = m_contacts.begin(); it != m_contacts.end(); )
	{
		Contact ct = it->second;
		if (ct.a != collider && ct.b != collider)
		{
			++it;
			continue;
		}
		// 기록도 지운다
		it = m_contacts.erase(it);
		Collider* other = (ct.a == collider) ? ct.b : ct.a;
		// todo: 같이 죽는 중이면 알리지않음
		other->AddTouch(-1);
		if (!other->GetOwner()->IsDead())
			other->GetOwner()->OnCollisionExit(collider);
	}
}
bool CollisionManager::Raycast(Vec2 origin, Vec2 dir, float maxDistance, RaycastHit& hit, UINT layerMask, const Collider* ignore) const
{
	hit = {};

	if (maxDistance <= 0 || dir.LengthSquared() <= 0.0001f)
		return false;

	bool found = false;
	float closestDistance = maxDistance;

	for (Collider* collider : m_colliders)
	{
		//ignore로 지정한 콜라이더면 겟아웃
		if (collider == ignore)
			continue;

		Object* owner = collider->GetOwner();

		//비활성이거나 삭제 예정이면 제외
		if (!owner->IsActive() || owner->IsDead())
			continue;

		//레이어 SwordMan(검사 엌ㅋㅋㅋ)
		const UINT layerIndex = static_cast<UINT>(owner->GetLayer());
		if ((layerMask & (1u << layerIndex)) == 0) //1u는 부호없는 1
			continue;

		const Vec2 centerDelta = collider->GetCenter() - origin;
		float colliderExtent = 0.f;
		if (collider->GetType() == ColliderType::Box)
		{
			const Vec2 halfSize = GetBoxHalfSize(collider);
			colliderExtent = halfSize.x + halfSize.y;
		}
		else
		{
			colliderExtent = GetRadius(collider);
		}

		const float candidateRange = closestDistance + colliderExtent;
		if (std::abs(centerDelta.x) > candidateRange ||
			std::abs(centerDelta.y) > candidateRange)
			continue;

		RaycastHit realHit;
		bool isHit = false;

		switch (collider->GetType())
		{
			case ColliderType::Box:
				isHit = Raycast::RayCastBox(
					origin, dir, closestDistance,
					static_cast<BoxCollider*>(collider), realHit);
				break;
			case ColliderType::Circle:
				isHit = ::Raycast::RayCastCircle(
					origin, dir, closestDistance,
					static_cast<CircleCollider*>(collider), realHit);
				break;
		}

		if (!isHit)
			continue;

		//첫 충돌이거나 가장 가까운걸 저장
		if (!found || realHit.distance < closestDistance)
		{
			found = true;
			closestDistance = realHit.distance;
			hit = realHit;
		}
	}

	return found;
}
bool CollisionManager::IsOverlap(const Collider* a, const Collider* b) const
{
	// 사각형-원 한 가지 순서로 맞춘다
	if (a->GetType() == ColliderType::Circle && b->GetType() == ColliderType::Box)
		std::swap(a, b);

	Vec2 ca = a->GetCenter(), cb = b->GetCenter();
	bool aBox = a->GetType() == ColliderType::Box;
	bool bBox = b->GetType() == ColliderType::Box;

	// 사각형-사각형
	if (aBox && bBox)
	{
		float ra = DegToRad(a->GetAngle()), rb = DegToRad(b->GetAngle());
		if (ra == 0.f && rb == 0.f)
			return AABB(ca, GetBoxHalfSize(a), cb, GetBoxHalfSize(b));
		return false; // OBB충돌자리
	}
	if (!aBox && !bBox)                        // 원-원
		return CircleCircle(ca, GetRadius(a), cb, GetRadius(b));

	return BoxCircle(ca, GetBoxHalfSize(a), DegToRad(a->GetAngle()), cb, GetRadius(b));   // 남은 건 a=사각형, b=원
}
void CollisionManager::CollisionLayerUpdate(Layer left, Layer right)
{
	const vector<Collider*>& lefts = m_byLayer[(UINT)left];
	const vector<Collider*>& rights = m_byLayer[(UINT)right];
	for (size_t i = 0; i < lefts.size(); ++i)
	{
		// 같은 레이어끼리면 (i, j) 와 (j, i) 를 두 번 보지 않게 i + 1 부터
		for (size_t j = (left == right ? i + 1 : 0); j < rights.size(); ++j)
			CollisionColliderUpdate(lefts[i], rights[j]);
	}
}
void CollisionManager::CollisionColliderUpdate(Collider* a, Collider* b)
{
	// 한 오브젝트의 콜라이더끼리는 안 본다
	if (a->GetOwner() == b->GetOwner())
		return;
	// 안 닿으면 얼리 리턴 Exit 는 exit에서
	if (!IsOverlap(a, b))
		return;

	Resolve(a, b);
	ULONGLONG key = MakeKey(a, b);
	auto iter = m_contacts.find(key);
	// 이제 닿았으니 ENTER
	if (iter == m_contacts.end())
	{
		m_contacts[key] = Contact{ a, b, true };
		a->AddTouch(1);
		b->AddTouch(1);
		a->GetOwner()->OnCollisionEnter(b);
		b->GetOwner()->OnCollisionEnter(a);
	}
	// 전에 닿았으면 STAY
	else
	{
		iter->second.isTouch = true;
		a->GetOwner()->OnCollisionStay(b);
		b->GetOwner()->OnCollisionStay(a);
	}
}

void CollisionManager::ProcessExit()
{
	for (auto iter = m_contacts.begin(); iter != m_contacts.end(); )
	{
		if (iter->second.isTouch)
		{
			++iter;
			continue;
		}
		Contact ct = iter->second;
		// contacts에서 쌓이지 않게 지움.
		iter = m_contacts.erase(iter);
		ct.a->AddTouch(-1);
		ct.b->AddTouch(-1);
		ct.a->GetOwner()->OnCollisionExit(ct.b);
		ct.b->GetOwner()->OnCollisionExit(ct.a);
	}

}
ULONGLONG CollisionManager::MakeKey(const Collider* a, const Collider* b)
{
	// 비트연산으로 키 만들기
	ULONGLONG lo = a->GetId(), hi = b->GetId();
	if (lo > hi)
		std::swap(lo, hi);
	return (lo << 32) | hi;
}

