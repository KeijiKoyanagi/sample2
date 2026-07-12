#pragma once
#include "object.hpp"
#include "raylib.h"

class Game : public ci_ext::Object
{
public:
    Game();

    void init() override;
    void update() override;
    void render() override;

private:

    static constexpr int SCREEN_W = 800;
    static constexpr int SCREEN_H = 600;

    static constexpr int MAX_ITEMS = 50;

    enum ItemType
    {
        HEAL,
        DAMAGE
    };

    struct Player
    {
        Vector2 pos;
        Vector2 velocity;

        float speed;
        float radius;

        float hp;
    };

    struct Item
    {
        bool active;
        Vector2 pos;
        float speed;
        float radius;
        ItemType type;
    };

    Player player_;
    Item items_[MAX_ITEMS];

    float surviveTime_;
    float spawnTimer_;

    void spawnItem();
    void updatePlayer(float dt);
    void updateItems(float dt);
    void checkCollision();
};