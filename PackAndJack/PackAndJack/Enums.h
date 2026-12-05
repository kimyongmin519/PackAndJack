#pragma once
enum class Layer
{
	BackGround,
	Default,
	Enemy,
	Player,
	PlayerBullet,
	EnemyBullet,
	Effect,
	Obstacle,
	END
};

enum class BrushType
{
	Hollow,
	Pink,
	BGBrush,
	END
};
enum class PenType
{
	Green,
	Red,
	Black,
	White,
	END
};
enum class FontType
{
	Title,
	Prompt,
	Body,
	END
};

enum class ViewMode
{
	Jack,
	Pack
};