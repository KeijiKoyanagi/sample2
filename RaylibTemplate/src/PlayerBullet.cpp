#include "PlayerBullet.hpp"

// コンストラクタ：発射位置を受け取る
PlayerBullet::PlayerBullet(Vector2 startPos)
    : ci_ext::Object("player_bullet")
    , pos_(startPos)
{}

// ── 毎フレームの更新 ────────────────────────────────────────
void PlayerBullet::update()
{
    pos_.y -= SPEED;            // 上方向へ移動

    // 画面外（上）へ出たら消滅
    if (pos_.y < -H)
        kill();
}

// ── 描画 ────────────────────────────────────────────────────
void PlayerBullet::render()
{
    // 黄色い細長い矩形
    DrawRectangleRec(getRect(), YELLOW);
}

// ── 攻撃命中コールバック ─────────────────────────────────────
// Game::checkCollisions() が当たりを検出した後に呼ぶ
void PlayerBullet::offenseHit(std::weak_ptr<ci_ext::Object>& /*target*/)
{
    kill();     // 弾は消える
}

// ── 当たり判定用矩形 ─────────────────────────────────────────
Rectangle PlayerBullet::getRect() const
{
    return { pos_.x - W / 2.0f,
             pos_.y - H / 2.0f,
             W, H };
}
