// ============================================================
//  main.cpp  ─ エントリーポイント
//
//  【ゲームループ構造】
//
//    while (!WindowShouldClose())
//    {
//        game->updateWithChildren();   ← 更新フェーズ
//                                         Game::update()
//                                           ├─ checkCollisions()
//                                           └─ checkEndCondition()
//                                         ├─ Player::update()
//                                         ├─ Enemy::update()  (×18)
//                                         ├─ PlayerBullet::update() (×n)
//                                         └─ EnemyBullet::update()  (×m)
//
//        BeginDrawing();
//        game->renderWithChildren();  ← 描画フェーズ
//                                         Game::render()  (UI)
//                                         ├─ Player::render()
//                                         ├─ Enemy::render()  (×18)
//                                         ├─ PlayerBullet::render() (×n)
//                                         └─ EnemyBullet::render()  (×m)
//        EndDrawing();
//    }
//
//  【重要：static メンバの定義】
//    ci_ext::Object::uid_ は .cpp ファイルで1回だけ定義が必要
// ============================================================
#include "raylib.h"
#include "Game.hpp"

// Object::uid_ の実体定義（必須）
int ci_ext::Object::uid_ = 0;

int main()
{
    // ── RayLib 初期化 ────────────────────────────────────
    const int SCREEN_W = 800;
    const int SCREEN_H = 600;
    InitWindow(SCREEN_W, SCREEN_H, "Simple Shooting  [ci_ext + RayLib]");
    SetTargetFPS(60);

    // ── ルートオブジェクト（Game）を生成 ─────────────────
    // shared_ptr で所有権を持ち、setWeakPtr で selfPtr_ を設定
    auto game = std::make_shared<Game>();
    game->setWeakPtr(game);  // ← これがないと insertAsChild が assert 失敗
    game->init();            // ← ルートは自動 init されないので手動呼び出し

    // ── ゲームループ ──────────────────────────────────────
    while (!WindowShouldClose())
    {
        // 更新：Game と全子孫オブジェクトを再帰的に更新
        game->updateWithChildren();

        // 描画
        BeginDrawing();
            ClearBackground({ 8, 8, 20, 255 }); // 濃紺の宇宙背景
            game->renderWithChildren();
        EndDrawing();
    }

    // ── 後片付け ────────────────────────────────────────
    CloseWindow();
    // game の shared_ptr がスコープを抜けると自動的に全オブジェクトが破棄される
    return 0;
}
