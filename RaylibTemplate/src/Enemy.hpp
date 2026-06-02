#pragma once
#include "object.hpp"
#include "raylib.h"

class Game; // 前方宣言

// ============================================================
//  Enemy  ─ 敵キャラクター
//
//  【親子関係】
//    Game (root)
//      └─ Enemy            ← Game::spawnEnemies() が insertAsChild() で追加
//
//  【動作パターン】
//    ・左右往復しながら少しずつ下降
//    ・一定間隔でランダムに EnemyBullet を発射
//
//  【ヒット処理】
//    defenseHit()  : 自機弾が当たったら スコア加算 → kill()
// ============================================================
class Enemy : public ci_ext::Object
{
public:
    Enemy(Game* game, Vector2 startPos);

    // --- ci_ext::Object オーバーライド ---
    void init()        override;
    void update()      override;
    void render()      override;

    // 自機弾が当たった時に Game 側から呼ばれる
    void defenseHit(std::weak_ptr<ci_ext::Object>& attacker) override;

    // 当たり判定用矩形 / 位置取得
    Rectangle getRect() const;
    Vector2   getPos()  const { return pos_; }

private:
    void shoot(); // 弾を発射（insertToParent で Game の子に追加）

    Game*   game_;       // スコア操作用
    Vector2 pos_;        // 中心座標
    float   dir_;        // 移動方向（+1.0: 右, -1.0: 左）
    int     shootTimer_; // 発射タイマー

    static constexpr float SPEED          =  1.8f;  // 移動速度
    static constexpr float W              = 36.0f;  // 敵の幅
    static constexpr float H              = 28.0f;  // 敵の高さ
    static constexpr float DESCENT_STEP   = 12.0f;  // 壁反転時の下降量
    static constexpr int   SHOOT_INTERVAL = 100;    // 発射間隔（フレーム）
    static constexpr int   SCORE_VALUE    = 100;    // 撃破スコア
};
