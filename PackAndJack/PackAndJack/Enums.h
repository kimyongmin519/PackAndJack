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
	Black,
	TitleBackground,
	Ground,
	END
};
enum class PenType
{
	Green,
	Red,
	Black,
	White,
	GroundOutline,
	END
};
enum class FontType
{
	Title,
	Prompt,
	Body,
	Default,
	DefaultSmall,
	END
};

enum class ViewMode
{
	Jack,
	Pack
};
