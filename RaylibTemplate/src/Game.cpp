#include "Game.hpp"
#include "Player.hpp"
#include "Enemy.hpp"
#include "PlayerBullet.hpp"
#include "EnemyBullet.hpp"
#include <string>

// ============================================================
//  コンストラクタ
// ============================================================
Game::Game()
    : ci_ext::Object("game")
    , score_(0)
    , lives_(INITIAL_LIVES)
    , gameOver_(false)
    , stageClear_(false)
{}

// ============================================================
//  init  ─ ゲーム開始時の初期配置
//  ※ ルートオブジェクトなので main.cpp から手動で呼ぶ
// ============================================================
void Game::init()
{
    insertAsChild(new Player(this)); // 自機を子として追加
    spawnEnemies();                  // 敵を格子状に配置
}

// ============================================================
//  spawnEnemies  ─ 敵を ENEMY_ROWS × ENEMY_COLS の格子状に配置
// ============================================================
void Game::spawnEnemies()
{
    for (int row = 0; row < ENEMY_ROWS; ++row)
    {
        for (int col = 0; col < ENEMY_COLS; ++col)
        {
            float x = ENEMY_START_X + col * ENEMY_SPACE_X;
            float y = ENEMY_START_Y + row * ENEMY_SPACE_Y;
            insertAsChild(new Enemy(this, { x, y }));
        }
    }
}

// ============================================================
//  update  ─ 毎フレームの更新
//  呼び出し順：Game::update() → updateChildObjects()（子全員の更新）
// ============================================================
void Game::update()
{
    // ── ゲームオーバー / クリア画面 ──────────────────────
    if (gameOver_ || stageClear_)
    {
        if (IsKeyPressed(KEY_R))
            restart();
        return; // 子の更新は続けるが Game のロジックはここで止める
    }

    // ── 当たり判定（子の更新前に前フレーム位置で判定）──
    checkCollisions();

    // ── ゲーム終了条件チェック ─────────────────────────
    checkEndCondition();
}

// ============================================================
//  checkCollisions  ─ 全オブジェクト間の当たり判定
//
//  ① 自機弾(player_bullet) vs 敵(enemy)
//  ② 敵弾(enemy_bullet)   vs 自機(player)
//
//  【設計ポイント】
//    ・名前ベース検索で疎結合を維持
//    ・当たり後は offenseHit / defenseHit に委譲
//    ・isDestroy() チェックで多重判定を防ぐ
// ============================================================
void Game::checkCollisions()
{
    // ── ① 自機弾 vs 敵 ──────────────────────────────────
    auto playerBullets = getObjectsFromChildren({ "player_bullet" });
    auto enemies       = getObjectsFromChildren({ "enemy" });

    for (auto& bWeak : playerBullets)
    {
        // weak_ptr → PlayerBullet* に安全にキャスト
        auto bullet = ci_ext::weak_to_shared<PlayerBullet>(bWeak);
        if (!bullet || bullet->isDestroy()) continue; // 既に消滅済みはスキップ

        for (auto& eWeak : enemies)
        {
            auto enemy = ci_ext::weak_to_shared<Enemy>(eWeak);
            if (!enemy || enemy->isDestroy()) continue;

            if (CheckCollisionRecs(bullet->getRect(), enemy->getRect()))
            {
                // 当たり処理を各クラスに委譲
                std::weak_ptr<ci_ext::Object> eObj = eWeak;
                std::weak_ptr<ci_ext::Object> bObj = bWeak;
                bullet->offenseHit(eObj); // 弾：命中 → kill()
                enemy->defenseHit(bObj);  // 敵：被弾 → スコア加算 → kill()
                break; // 1発の弾は1体の敵にしか当たらない
            }
        }
    }

    // ── ② 敵弾 vs 自機 ──────────────────────────────────
    auto enemyBullets = getObjectsFromChildren({ "enemy_bullet" });
    auto players      = getObjectsFromChildren({ "player" });

    for (auto& bWeak : enemyBullets)
    {
        auto bullet = ci_ext::weak_to_shared<EnemyBullet>(bWeak);
        if (!bullet || bullet->isDestroy()) continue;

        for (auto& pWeak : players)
        {
            auto player = ci_ext::weak_to_shared<Player>(pWeak);
            if (!player || player->isDestroy()) continue;

            // 無敵中（Status::sleep）は当たり判定をスキップ
            if (player->isSleeping()) continue;

            if (CheckCollisionRecs(bullet->getRect(), player->getRect()))
            {
                std::weak_ptr<ci_ext::Object> pObj = pWeak;
                std::weak_ptr<ci_ext::Object> bObj = bWeak;
                bullet->offenseHit(pObj);   // 弾：命中 → kill()
                player->defenseHit(bObj);   // 自機：被弾 → ライフ減 → 無敵
                break;
            }
        }
    }
}

// ============================================================
//  checkEndCondition  ─ ゲームオーバー / クリア判定
// ============================================================
void Game::checkEndCondition()
{
    // ライフが 0 以下 → ゲームオーバー
    if (lives_ <= 0)
    {
        gameOver_ = true;
        return;
    }

    // 自機が存在しない → ゲームオーバー（念のため）
    if (getObjectsFromChildren({ "player" }).empty())
    {
        gameOver_ = true;
        return;
    }

    // 敵が全滅 → ステージクリア
    if (getObjectsFromChildren({ "enemy" }).empty())
        stageClear_ = true;
}

// ============================================================
//  restart  ─ ゲームをリセットして最初からやり直す
// ============================================================
void Game::restart()
{
    // 全子オブジェクト（Player / Enemy / 弾類）を破壊
    for (auto& child : getChildren())
        if (!child.expired()) child.lock()->kill();

    // ゲーム状態をリセット
    score_      = 0;
    lives_      = INITIAL_LIVES;
    gameOver_   = false;
    stageClear_ = false;

    // 新しいオブジェクトを再配置
    // ※ kill() した子は次フレームの updateChildObjects() で削除され、
    //   insertAsChild() で追加した子が代わりに入る
    insertAsChild(new Player(this));
    spawnEnemies();
}

// ============================================================
//  loseLife  ─ 自機がダメージを受けた時にライフを減らす
// ============================================================
void Game::loseLife()
{
    --lives_;
}

// ============================================================
//  render  ─ UI・ゲームオーバー画面を描画
//  ※ 子オブジェクトの描画は renderWithChildren() が自動的に行う
// ============================================================
void Game::render()
{
    // ── スコア表示 ──
    std::string scoreStr = "SCORE: " + std::to_string(score_);
    DrawText(scoreStr.c_str(), 10, 10, 20, WHITE);

    // ── ライフ表示（ハート風）──
    for (int i = 0; i < lives_; ++i)
        DrawText("<3", 10 + i * 30, 35, 18, RED);

    // ── ゲームオーバー画面 ──
    if (gameOver_)
    {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, { 0, 0, 0, 160 }); // 半透明オーバーレイ
        DrawText("GAME OVER",
                 SCREEN_W / 2 - MeasureText("GAME OVER", 48) / 2,
                 220, 48, RED);
        DrawText("Press  R  to Restart",
                 SCREEN_W / 2 - MeasureText("Press  R  to Restart", 22) / 2,
                 290, 22, LIGHTGRAY);
        DrawText(("Final Score: " + std::to_string(score_)).c_str(),
                 SCREEN_W / 2 - MeasureText(("Final Score: " + std::to_string(score_)).c_str(), 20) / 2,
                 330, 20, YELLOW);
    }

    // ── ステージクリア画面 ──
    if (stageClear_)
    {
        DrawRectangle(0, 0, SCREEN_W, SCREEN_H, { 0, 0, 0, 160 });
        DrawText("STAGE CLEAR!",
                 SCREEN_W / 2 - MeasureText("STAGE CLEAR!", 48) / 2,
                 220, 48, YELLOW);
        DrawText("Press  R  to Restart",
                 SCREEN_W / 2 - MeasureText("Press  R  to Restart", 22) / 2,
                 290, 22, LIGHTGRAY);
        DrawText(("Score: " + std::to_string(score_)).c_str(),
                 SCREEN_W / 2 - MeasureText(("Score: " + std::to_string(score_)).c_str(), 20) / 2,
                 330, 20, GREEN);
    }

    // ── 操作説明（ゲーム中のみ）──
    if (!gameOver_ && !stageClear_)
    {
        DrawText("← → : Move    SPACE : Shot", 10, SCREEN_H - 24, 16, DARKGRAY);
    }
}
