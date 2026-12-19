#pragma once

enum class eCollisionType : uint8
{
    CollisionWithPlayer1,
    CollisionWithPlayer2,
    CollisionWithTopWall,
    CollisionWithBottomWall,
    CollisionWithGoalZone,
    NoCollision
};

