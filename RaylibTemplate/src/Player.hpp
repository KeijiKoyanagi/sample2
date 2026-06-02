#pragma once
#include "object.hpp"
#include "raylib.h"

class Game; // 循環 include を避けるため前方宣言

// ============================================================
//  Player  ─ 自機
//
//  【親子関係】
//    Game (root)
//      └─ Player           ← Game::init() が insertAsChild() で追加
//
//  【操作】
//    ← →  : 左右移動
//    SPACE : 弾を発射（兄弟として PlayerBullet を追加）
//
//  【ヒット処理】
//    defenseHit()  : 敵弾が当たったら Game にライフ減を通知 → 無敵状態へ
//
//  【無敵状態】
//    sleep(N) を使って N フレーム間 Status::sleep にする
//    renderSleep() をオーバーライドして点滅描画
// ============================================================
class Player : public ci_ext::Object
{
public:
    explicit Player(Game* game);

    // --- ci_ext::Object オーバーライド ---
    void init()        override;
    void update()      override;
    void render()      override;
    void renderSleep() override; // 無敵中の点滅描画

    // 敵弾が当たった時に Game 側から呼ばれる
    void defenseHit(std::weak_ptr<ci_ext::Object>& attacker) override;

    // 当たり判定用矩形 / 位置取得
    Rectangle getRect() const;
    Vector2   getPos()  const { return pos_; }

private:
    void shoot(); // 弾を発射（insertToParent で Game の子に追加）

    Game*   game_;          // スコア・ライフ操作用（循環参照にならないよう生ポインタ）
    Vector2 pos_;           // 自機の中心座標
    int     shootCooldown_; // 発射クールダウンカウンタ

    static constexpr float SPEED            = 5.0f;  // 移動速度
    static constexpr float W                = 32.0f; // 自機の幅
    static constexpr float H                = 32.0f; // 自機の高さ
    static constexpr int   SHOOT_INTERVAL   = 12;    // 発射間隔（フレーム）
    static constexpr int   INVINCIBLE_FRAMES= 120;   // 無敵フレーム数
};
