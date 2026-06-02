#pragma once
#include "object.hpp"
#include "raylib.h"

// ============================================================
//  Game  ─ ゲーム全体を管理するルートオブジェクト
//
//  【親子関係（ツリー全体像）】
//
//    Game  ← ルート（main.cpp が shared_ptr で保持）
//     ├─ Player
//     ├─ Enemy  (× 18体)
//     ├─ PlayerBullet  (← Player が insertToParent で追加)
//     └─ EnemyBullet   (← Enemy  が insertToParent で追加)
//
//  【主な責務】
//    ・init()        : Player と Enemy を配置
//    ・update()      : 当たり判定 / ゲームオーバー・クリア判定
//    ・render()      : スコア/ライフ UI / ゲームオーバー画面
//    ・checkCollisions() : 全当たり判定（4パターン）を処理
//
//  【当たり判定の流れ】
//    ① 自機弾(player_bullet) vs 敵(enemy)
//       → bullet->offenseHit()  enemy->defenseHit()
//    ② 敵弾(enemy_bullet) vs 自機(player)
//       → bullet->offenseHit()  player->defenseHit()
// ============================================================
class Game : public ci_ext::Object
{
public:
    Game();

    // --- ci_ext::Object オーバーライド ---
    void init()   override;
    void update() override;
    void render() override;

    // ライフ・スコア操作（Player / Enemy から呼ばれる）
    void loseLife();
    void addScore(int value)  { score_ += value; }
    int  getScore() const     { return score_; }
    int  getLives() const     { return lives_; }

private:
    // ── 内部処理 ──────────────────────────────────────────
    void checkCollisions();  // 全オブジェクト間の当たり判定
    void spawnEnemies();     // 敵を格子状に配置
    void checkEndCondition();// ゲームオーバー / ステージクリア判定
    void restart();          // リスタート処理

    // ── ゲーム状態 ────────────────────────────────────────
    int  score_;
    int  lives_;
    bool gameOver_;
    bool stageClear_;

    // ── 画面サイズ（定数）────────────────────────────────
    static constexpr int SCREEN_W = 800;
    static constexpr int SCREEN_H = 600;

    // ── 敵配置パラメータ ─────────────────────────────────
    static constexpr int   ENEMY_COLS    = 6;
    static constexpr int   ENEMY_ROWS    = 3;
    static constexpr float ENEMY_START_X = 100.0f;
    static constexpr float ENEMY_START_Y =  70.0f;
    static constexpr float ENEMY_SPACE_X = 110.0f;
    static constexpr float ENEMY_SPACE_Y =  70.0f;

    // ── 初期ライフ数 ─────────────────────────────────────
    static constexpr int INITIAL_LIVES = 3;
};
