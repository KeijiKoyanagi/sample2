#pragma once
#include "object.hpp"
#include "raylib.h"

// ============================================================
//  PlayerBullet  ─ 自機が発射する弾
//
//  【親子関係】
//    Game (root)
//      └─ PlayerBullet  ← Player::shoot() が insertToParent() で追加
//
//  【役割】
//    ・毎フレーム上方向へ移動
//    ・画面外へ出たら kill()
//    ・敵に当たった時 offenseHit() → kill()
// ============================================================
class PlayerBullet : public ci_ext::Object
{
public:
    explicit PlayerBullet(Vector2 startPos);

    // --- ci_ext::Object オーバーライド ---
    void update()   override;
    void render()   override;

    // 攻撃が命中した時に Game 側から呼ばれる
    void offenseHit(std::weak_ptr<ci_ext::Object>& target) override;

    // 当たり判定用矩形
    Rectangle getRect() const;

private:
    Vector2 pos_;

    static constexpr float SPEED  = 12.0f;  // 移動速度（ピクセル/フレーム）
    static constexpr float W      =  4.0f;  // 弾の幅
    static constexpr float H      = 14.0f;  // 弾の高さ
};
