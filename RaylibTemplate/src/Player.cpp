#include "Player.hpp"
#include "Game.hpp"
#include "PlayerBullet.hpp"

// コンストラクタ：Game ポインタを保持（ライフ・スコア操作用）
Player::Player(Game* game)
    : ci_ext::Object("player")
    , game_(game)
    , pos_({ 400.0f, 540.0f })   // 画面下部中央からスタート
    , shootCooldown_(0)
{}

// ── init：子オブジェクト登録などはここで ──────────────────────
void Player::init()
{
    // 現在は子オブジェクトなし
}

// ── 毎フレームの更新 ────────────────────────────────────────
void Player::update()
{
    // ── 左右移動 ──
    if (IsKeyDown(KEY_LEFT)  && pos_.x > W / 2.0f)
        pos_.x -= SPEED;
    if (IsKeyDown(KEY_RIGHT) && pos_.x < 800.0f - W / 2.0f)
        pos_.x += SPEED;

    // ── 射撃（クールダウンが 0 の時に SPACE で発射）──
    if (shootCooldown_ > 0)
        --shootCooldown_;

    if (IsKeyDown(KEY_SPACE) && shootCooldown_ == 0)
    {
        shoot();
        shootCooldown_ = SHOOT_INTERVAL;
    }
}

// ── 射撃処理 ────────────────────────────────────────────────
void Player::shoot()
{
    // insertToParent → 自分の親(Game) の子として PlayerBullet を追加
    // ∴ PlayerBullet は Game のツリー直下に置かれ、
    //   Game::checkCollisions() からも簡単に取得できる
    insertToParent(new PlayerBullet({ pos_.x, pos_.y - H / 2.0f }));
}

// ── 通常描画 ─────────────────────────────────────────────────
void Player::render()
{
    // 空色の三角形で自機を表現
    DrawTriangle(
        { pos_.x,          pos_.y - H / 2.0f },  // 頂点（上）
        { pos_.x - W / 2.0f, pos_.y + H / 2.0f },// 左下
        { pos_.x + W / 2.0f, pos_.y + H / 2.0f } // 右下
        , SKYBLUE);

    // エンジン炎（小さな黄三角）
    DrawTriangle(
        { pos_.x - 6.0f, pos_.y + H / 2.0f },
        { pos_.x + 6.0f, pos_.y + H / 2.0f },
        { pos_.x,        pos_.y + H / 2.0f + 10.0f }
        , ORANGE);
}

// ── 無敵中の描画（点滅）────────────────────────────────────
// Status::sleep の間 renderSleep() が呼ばれる
void Player::renderSleep()
{
    // GetTime() * 8 の小数部が 0.5 以上の時だけ描画 → 点滅
    double t = GetTime() * 8.0;
    if (t - (long long)t > 0.5)
        render();
}

// ── 被弾コールバック ─────────────────────────────────────────
// Game::checkCollisions() が当たりを検出した後に呼ぶ
void Player::defenseHit(std::weak_ptr<ci_ext::Object>& /*attacker*/)
{
    // isSleeping() == true なら無敵中なので無視
    if (isSleeping()) return;

    game_->loseLife();               // ライフを 1 減らす
    sleep(INVINCIBLE_FRAMES);        // 無敵フレーム開始（Status::sleep）
}

// ── 当たり判定用矩形 ─────────────────────────────────────────
Rectangle Player::getRect() const
{
    return { pos_.x - W / 2.0f,
             pos_.y - H / 2.0f,
             W, H };
}
