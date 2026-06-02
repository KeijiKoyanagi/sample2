#pragma once
#include "object.hpp"
#include "raylib.h"

// ============================================================
//  EnemyBullet  ─ 敵が発射する弾
//
//  【親子関係】
//    Game (root)
//      └─ EnemyBullet  ← Enemy::shoot() が insertToParent() で追加
//
//  【役割】
//    ・毎フレーム下方向へ移動
//    ・画面外へ出たら kill()
//    ・自機に当たった時 offenseHit() → kill()
// ============================================================
class EnemyBullet : public ci_ext::Object
{
public:
    explicit EnemyBullet(Vector2 startPos);

    // --- ci_ext::Object オーバーライド ---
    void update()   override;
    void render()   override;

    // 攻撃が命中した時に Game 側から呼ばれる
    void offenseHit(std::weak_ptr<ci_ext::Object>& target) override;

    // 当たり判定用矩形
    Rectangle getRect() const;

private:
    Vector2 pos_;

    static constexpr float SPEED  =  6.0f;  // 移動速度（ピクセル/フレーム）
    static constexpr float W      =  5.0f;  // 弾の幅
    static constexpr float H      = 14.0f;  // 弾の高さ
};



