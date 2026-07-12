#include "Game.hpp"
#include <string>
static constexpr float GRAVITY = 900.0f;
static constexpr float JUMP_POWER = -450.0f;
static constexpr float GROUND_Y = 520.0f;
// ============================================================
//  コンストラクタ
// ============================================================
Game::Game()
    : ci_ext::Object("game")
{}

// ============================================================
//  init  ─ ゲーム開始時の初期配置
//  ※ ルートオブジェクトなので main.cpp から手動で呼ぶ
// ============================================================
void Game::init()
{
    player_.pos = { 400,520 };
    player_.velocity = { 0,0 };

    player_.speed = 300;
    player_.radius = 20;
    player_.hp = 100;

    surviveTime_ = 0;
    spawnTimer_ = 0;

    for (int i = 0; i < MAX_ITEMS; i++)
        items_[i].active = false;
}
void Game::spawnItem()
{
    for (int i = 0; i < MAX_ITEMS; i++)
    {
        if (items_[i].active)
            continue;

        items_[i].active = true;
        items_[i].pos = { (float)GetRandomValue(20,780),-20 };
        items_[i].radius = 15;
        items_[i].speed = 180;

        if (GetRandomValue(0, 1) == 0)
            items_[i].type = HEAL;
        else
            items_[i].type = DAMAGE;

        break;
    }
}
void Game::updatePlayer(float dt)
{
    if (IsKeyDown(KEY_LEFT))
        player_.pos.x -= player_.speed * dt;

    if (IsKeyDown(KEY_RIGHT))
        player_.pos.x += player_.speed * dt;

    // 地面にいる時だけジャンプ
    if (player_.pos.y >= GROUND_Y && IsKeyPressed(KEY_SPACE))
    {
        player_.velocity.y = JUMP_POWER;
    }

    // 重力
    player_.velocity.y += GRAVITY * dt;

    // 移動
    player_.pos.y += player_.velocity.y * dt;

    // 地面
    if (player_.pos.y > GROUND_Y)
    {
        player_.pos.y = GROUND_Y;
        player_.velocity.y = 0;
    }

    // 左右の壁
    if (player_.pos.x < player_.radius)
        player_.pos.x = player_.radius;

    if (player_.pos.x > SCREEN_W - player_.radius)
        player_.pos.x = SCREEN_W - player_.radius;
}

void Game::updateItems(float dt)
{
    for (int i = 0; i < MAX_ITEMS; i++)
    {
        if (!items_[i].active)
            continue;

        items_[i].pos.y += items_[i].speed * dt;

        if (items_[i].pos.y > SCREEN_H + 20)
            items_[i].active = false;
    }
}

void Game::checkCollision()
{
    for (int i = 0; i < MAX_ITEMS; i++)
    {
        if (!items_[i].active)
            continue;

        float dx = player_.pos.x - items_[i].pos.x;
        float dy = player_.pos.y - items_[i].pos.y;

        float r = player_.radius + items_[i].radius;

        if (dx * dx + dy * dy < r * r)
        {
            if (items_[i].type == HEAL)
                player_.hp += 10;
            else
                player_.hp -= 15;

            if (player_.hp > 100)
                player_.hp = 100;

            items_[i].active = false;
        }
    }
}
// ============================================================
//  update  ─ 毎フレームの更新
//  呼び出し順：Game::update() → updateChildObjects()（子全員の更新）
// ============================================================
void Game::update()
{
    float dt = GetFrameTime();

    surviveTime_ += dt;

    spawnTimer_ += dt;

    player_.hp -= 8.0f * dt;

    if (spawnTimer_ >= 0.5f)
    {
        spawnItem();
        spawnTimer_ = 0;
    }

    updatePlayer(dt);
    updateItems(dt);
    checkCollision();

    if (player_.hp < 0)
        player_.hp = 0;
}

// ============================================================
//  render  ─ UI・ゲームオーバー画面を描画
//  ※ 子オブジェクトの描画は renderWithChildren() が自動的に行う
// ============================================================
void Game::render()
{
    // プレイヤー
    DrawCircleV(player_.pos, player_.radius, BLUE);

    // アイテム
    for (int i = 0; i < MAX_ITEMS; i++)
    {
        if (!items_[i].active)
            continue;

        if (items_[i].type == HEAL)
            DrawCircleV(items_[i].pos, items_[i].radius, GREEN);
        else
            DrawCircleV(items_[i].pos, items_[i].radius, RED);
    }

    // HPバー
    DrawRectangle(20, 20, 200, 20, GRAY);

    DrawRectangle(
        20,
        20,
        (int)(200 * player_.hp / 100.0f),
        20,
        GREEN);

    DrawRectangleLines(20, 20, 200, 20, WHITE);

    DrawText(TextFormat("HP %.0f", player_.hp),
        230, 18, 20, WHITE);

    // タイマー
    DrawText(
        TextFormat("TIME %.1f", surviveTime_),
        20,
        50,
        20,
        WHITE);

    // ゲームオーバー
    if (player_.hp <= 0)
    {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, { 0,0,0,180 });

        DrawText("GAME OVER",
            270,
            250,
            40,
            RED);

        DrawText(TextFormat("TIME %.1f", surviveTime_),
            320,
            310,
            24,
            WHITE);
    }
}