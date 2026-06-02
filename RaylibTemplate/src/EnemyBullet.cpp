#include "EnemyBullet.hpp"

// コンストラクタ：発射位置を受け取る
EnemyBullet::EnemyBullet(Vector2 startPos)
    : ci_ext::Object("enemy_bullet")
    , pos_(startPos)
{}

// ── 毎フレームの更新 ────────────────────────────────────────
void EnemyBullet::update()
{
    pos_.y += SPEED;            // 下方向へ移動

    // 画面外（下）へ出たら消滅
    if (pos_.y > 600.0f + H)
        kill();
}

// ── 描画 ────────────────────────────────────────────────────
void EnemyBullet::render()
{
    // オレンジ色の細長い矩形
    DrawRectangleRec(getRect(), ORANGE);
}

// ── 攻撃命中コールバック ─────────────────────────────────────
// Game::checkCollisions() が当たりを検出した後に呼ぶ
void EnemyBullet::offenseHit(std::weak_ptr<ci_ext::Object>& /*target*/)
{
    kill();     // 弾は消える
}

// ── 当たり判定用矩形 ─────────────────────────────────────────
Rectangle EnemyBullet::getRect() const
{
    return { pos_.x - W / 2.0f,
             pos_.y - H / 2.0f,
             W, H };
}
