#include "Enemy.hpp"
#include "Game.hpp"
#include "EnemyBullet.hpp"
#include <cstdlib>  // std::rand

// コンストラクタ
Enemy::Enemy(Game* game, Vector2 startPos)
    : ci_ext::Object("enemy")
    , game_(game)
    , pos_(startPos)
    , dir_(1.0f)
    , shootTimer_(std::rand() % SHOOT_INTERVAL)  // 発射タイミングをずらす
{}

// ── init ──────────────────────────────────────────────────
void Enemy::init()
{
    // 現在は子オブジェクトなし
}

// ── 毎フレームの更新 ────────────────────────────────────────
void Enemy::update()
{
    // ── 左右移動 ──
    pos_.x += SPEED * dir_;

    // 壁に当たったら方向転換 + 少し下降（インベーダー風）
    if (pos_.x > 800.0f - W / 2.0f - 10.0f || pos_.x < W / 2.0f + 10.0f)
    {
        dir_ = -dir_;
        pos_.y += DESCENT_STEP;
    }

    // ── 射撃タイマー ──
    if (++shootTimer_ >= SHOOT_INTERVAL)
    {
        shootTimer_ = 0;
        // 全敵が同フレームに一斉射撃しないよう確率で間引く
        if (std::rand() % 4 == 0)
            shoot();
    }
}

// ── 射撃処理 ────────────────────────────────────────────────
void Enemy::shoot()
{
    // insertToParent → 自分の親(Game) の子として EnemyBullet を追加
    insertToParent(new EnemyBullet({ pos_.x, pos_.y + H / 2.0f }));
}

// ── 描画 ─────────────────────────────────────────────────────
void Enemy::render()
{
    // 胴体（赤い矩形）
    DrawRectangleRec(getRect(), RED);

    // ── 目（白い丸 + 黒い瞳）──
    DrawCircle((int)(pos_.x - 9), (int)(pos_.y - 5), 5, WHITE);
    DrawCircle((int)(pos_.x + 9), (int)(pos_.y - 5), 5, WHITE);
    DrawCircle((int)(pos_.x - 9), (int)(pos_.y - 5), 2, BLACK);
    DrawCircle((int)(pos_.x + 9), (int)(pos_.y - 5), 2, BLACK);

    // 口（にやり）
    DrawLine((int)(pos_.x - 7), (int)(pos_.y + 5),
             (int)(pos_.x + 7), (int)(pos_.y + 5), BLACK);
    DrawLine((int)(pos_.x - 7), (int)(pos_.y + 5),
             (int)(pos_.x - 9), (int)(pos_.y + 3), BLACK);
    DrawLine((int)(pos_.x + 7), (int)(pos_.y + 5),
             (int)(pos_.x + 9), (int)(pos_.y + 3), BLACK);
}

// ── 被弾コールバック ─────────────────────────────────────────
void Enemy::defenseHit(std::weak_ptr<ci_ext::Object>& /*attacker*/)
{
    game_->addScore(SCORE_VALUE);   // スコア加算
    kill();                         // 自分を破壊
}

// ── 当たり判定用矩形 ─────────────────────────────────────────
Rectangle Enemy::getRect() const
{
    return { pos_.x - W / 2.0f,
             pos_.y - H / 2.0f,
             W, H };
}
