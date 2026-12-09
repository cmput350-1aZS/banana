// The store game: loads the maps, builds the scenes and runs the engine.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <vector>
#include <array>

#include "BananaBagComponent.h"
#include "CatchSystem.h"
#include "ChaseDustSystem.h"
#include "DashAfterimageSystem.h"
#include "BananaProjectileComponent.h"
#include "BananaProjectileSystem.h"
#include "BananaRespawnSystem.h"
#include "BananaThrowSystem.h"
#include "BananaTimerComponent.h"
#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "EmployeeChaseSystem.h"
#include "EmployeeComponent.h"
#include "EmployeeSpawnSystem.h"
#include "ECSEngine.h"
#include "EntityManager.h"
#include "FacingComponent.h"
#include "FacingSystem.h"
#include "GrabSystem.h"
#include "HitBlinkSystem.h"
#include "GravityComponent.h"
#include "GravitySystem.h"
#include "HudSystem.h"
#include "InputComponent.h"
#include "InputSystem.h"
#include "KeyboardSystem.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "MovementComponent.h"
#include "MovementSystem.h"
#include "NavGrid.h"
#include "RespawnComponent.h"
#include "RunClockSystem.h"
#include "RunComponent.h"
#include "ScoreComponent.h"
#include "ScoreSystem.h"
#include "ShaderClockSystem.h"
#include "ShopperComponent.h"
#include "ShopperSpawnSystem.h"
#include "ParticleComponent.h"
#include "ParticleSystem.h"
#include "StunComponent.h"
#include "StunSystem.h"
#include "VisionConeSystem.h"
#include "WalkSystem.h"
#include "WalkerComponent.h"
#include "SpawnComponent.h"
#include "SpawnSystem.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SpriteSystem.h"
#include <SFML/Graphics/Image.hpp>
#include <SFML/Window/Keyboard.hpp>

// Folder of the PNGs and map files, relative to the working directory (build/store).
std::string gResourcePath = "../../assets/";

ECSEngine::SpriteID gMenuBackgroundTexture;
bool gReturnToMainMenu = false;


#define COMPONENTS                                                                             \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent, \
        ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,     \
        ECSEngine::CameraFollower, ECSEngine::InputComponent, ECSEngine::GravityComponent,     \
        ECSEngine::CameraShake, ECSEngine::ScoreComponent, ECSEngine::RespawnComponent,        \
        BananaBagComponent, BananaTimerComponent, ECSEngine::FacingComponent,                  \
        ECSEngine::BananaProjectileComponent, ShopperComponent, WalkerComponent, EmployeeComponent, \
        ECSEngine::StunComponent, RunComponent, ECSEngine::ParticleComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;

ECSEngine::SpriteID RegisterTextureOnce(
    Engine& engine,
    const std::string& path,
    const ECSEngine::Rect& rect) {
    static std::unordered_map<std::string, ECSEngine::SpriteID> registeredSprites;

    const std::string key =
        path + "|" +
        std::to_string(rect.topLeft.x) + "|" +
        std::to_string(rect.topLeft.y) + "|" +
        std::to_string(rect.width) + "|" +
        std::to_string(rect.height);

    auto found = registeredSprites.find(key);
    if (found != registeredSprites.end()) {
        return found->second;
    }

    ECSEngine::SpriteID sprite =
        engine.GetSpriteManager().RegisterTexture(path, rect);
    registeredSprites.emplace(key, sprite);
    return sprite;
}


// Reads the dictionary at the start of a level file: one line per letter (letter, PNG name, x, y,
// width, height) up to the word endWord. Returns the sprite for each letter.
std::unordered_map<std::string, ECSEngine::SpriteID> LoadDictionary(Engine& engine,
                                                                    std::ifstream& in,
                                                                    const std::string& path,
                                                                    const std::string& endWord) {
    std::string word;
    int dictionaryType;
    in >> word >> dictionaryType;  // Header "dictionary 1"; the number is unused.

    std::unordered_map<std::string, ECSEngine::SpriteID> sprites;
    std::string texturePath;
    float sx, sy, sw, sh;
    while (in >> word) {
        if (word == endWord) {
            break;
        }
        in >> texturePath >> sx >> sy >> sw >> sh;
        sprites[word] = RegisterTextureOnce(engine, 
            path + texturePath, ECSEngine::Rect{{sx, sy}, sw, sh});
    }
    return sprites;
}

// Reads the map file path + file and adds one entity per letter in its grid: a dictionary ending
// with "map", then "map origin X Y tile W H size COLS ROWS", then ROWS lines of COLS letters
// ('.' is empty). Tiles go on layer; solid tiles get a static collision box the size of the tile.
void LoadMap(Engine& engine, ECSEngine::SceneView<COMPONENTS>& scene, const std::string& path,
             const std::string& file, std::uint8_t layer, bool solid) {
    std::ifstream in(path + file);
    if (!in) {
        std::cerr << "cannot open " << path + file << "\n";
        return;
    }

    auto sprites = LoadDictionary(engine, in, path, "map");

    // The keywords between the numbers ("origin", "tile", "size") are read into word and dropped.
    std::string word;
    float ox, oy, tw, th;
    int gw, gh;
    in >> word >> ox >> oy >> word >> tw >> th >> word >> gw >> gh;

    auto& em = scene.GetEntityManager();
    for (int row = 0; row < gh; row++) {
        in >> word;
        if (word.size() < static_cast<std::size_t>(gw)) {
            std::cerr << file << ": row " << row << " has fewer than " << gw << " letters\n";
            return;
        }

        for (int col = 0; col < gw; col++) {
            char letter = word[static_cast<std::size_t>(col)];
            if (letter == '.') {
                continue;
            }

            ECSEngine::EntityID tile = em.CreateEntity("tile");
            em.AddComponent(tile, ECSEngine::LocationComponent{{ox + col * tw, oy + row * th}});
            // at() throws on an unknown letter instead of silently drawing sprite 0.
            em.AddComponent(
                tile, ECSEngine::SpriteComponent(sprites.at(std::string(1, letter)),
                                                 ECSEngine::Rect{{0, 0}, tw, th}, true, layer));
            if (solid) {
                ECSEngine::CollisionComponent box;
                box.staticEntity = 1;
                box.collisionBox = ECSEngine::Rect{{0, 0}, tw, th};
                em.AddComponent(tile, box);
            }
        }
    }
}

// Reads the piece file path + file and adds one furniture entity per piece. The file holds a
// dictionary ending with "pieces", the piece count, then one "letter x y" line per piece, where
// (x, y) is its top-left corner in the world.
void LoadPieces(Engine& engine, ECSEngine::SceneView<COMPONENTS>& scene, const std::string& path,
                const std::string& file, std::uint8_t layer) {
    std::ifstream in(path + file);
    if (!in) {
        std::cerr << "cannot open " << path + file << "\n";
        return;
    }

    auto sprites = LoadDictionary(engine, in, path, "pieces");

    int count;
    if (!(in >> count)) {
        std::cerr << file << ": no piece count after the dictionary\n";
        return;
    }

    auto& em = scene.GetEntityManager();
    for (int i = 0; i < count; i++) {
        std::string letter;
        float x, y;
        if (!(in >> letter >> x >> y)) {
            std::cerr << file << ": expected " << count << " pieces, found " << i << "\n";
            return;
        }

        // The piece is drawn at the size it was cut from its PNG, so the file needn't list sizes.
        ECSEngine::SpriteID sprite = sprites.at(letter);
        auto size = engine.GetSpriteManager().GetSprite(sprite).getTextureRect().size;
        ECSEngine::Rect bounds{{0, 0}, static_cast<float>(size.x), static_cast<float>(size.y)};

        ECSEngine::EntityID piece = em.CreateEntity("furniture");
        em.AddComponent(piece, ECSEngine::LocationComponent{{x, y}});
        em.AddComponent(piece, ECSEngine::SpriteComponent(sprite, bounds, true, layer));
        // ECSEngine::CollisionComponent box;
        // box.staticEntity = 1;
        // box.collisionBox = bounds;
        // em.AddComponent(piece, box);
    }
}
// loads pink rectangles from an image and turns them into static collision boxes
void LoadCollisionImage(ECSEngine::SceneView<COMPONENTS>& scene,
                        const std::string& path, const std::string& file) {
    sf::Image image;

    if (!image.loadFromFile(path + file)) {
        std::cerr << "cannot open " << path + file << "\n";
        return;
    }

    const auto imageSize = image.getSize();
    const unsigned int width = imageSize.x;
    const unsigned int height = imageSize.y;

    // remember which pixels have already been checked
    std::vector<bool> visited(width * height, false);

    auto isPink = [&](unsigned int x, unsigned int y) {
        sf::Color color = image.getPixel({x, y});

        return color.a > 200 && color.r > 120 && color.g < 100 && color.b > 40 && color.b < 150;
    };

    auto& em = scene.GetEntityManager();

    // find each separate pink rectangle
    for (unsigned int y = 0; y < height; y++) {
        for (unsigned int x = 0; x < width; x++) {
            std::size_t startIndex = y * width + x;

            if (visited[startIndex] || !isPink(x, y)) {
                continue;
            }

            // explore every connected pink pixel
            std::vector<std::pair<unsigned int, unsigned int>> stack;
            stack.push_back({x, y});
            visited[startIndex] = true;

            unsigned int minX = x;
            unsigned int maxX = x;
            unsigned int minY = y;
            unsigned int maxY = y;

            while (!stack.empty()) {
                auto [px, py] = stack.back();
                stack.pop_back();

                minX = std::min(minX, px);
                maxX = std::max(maxX, px);
                minY = std::min(minY, py);
                maxY = std::max(maxY, py);

                const int dx[] = {-1, 1, 0, 0};
                const int dy[] = {0, 0, -1, 1};

                for (int i = 0; i < 4; i++) {
                    int nx = static_cast<int>(px) + dx[i];
                    int ny = static_cast<int>(py) + dy[i];

                    if (nx < 0 || ny < 0 || nx >= static_cast<int>(width) ||
                        ny >= static_cast<int>(height)) {
                        continue;
                    }

                    unsigned int ux = static_cast<unsigned int>(nx);
                    unsigned int uy = static_cast<unsigned int>(ny);

                    std::size_t index = uy * width + ux;

                    if (!visited[index] && isPink(ux, uy)) {
                        visited[index] = true;
                        stack.push_back({ux, uy});
                    }
                }
            }

            // calculate rectangle dimensions
            float rectX = static_cast<float>(minX);
            float rectY = static_cast<float>(minY);
            float rectWidth = static_cast<float>(maxX - minX + 1);
            float rectHeight = static_cast<float>(maxY - minY + 1);

            // keep collision boxes inside the game world
            rectHeight = std::min(rectHeight, 2016.0f - rectY);

            if (rectHeight <= 0) {
                continue;
            }

            // create an invisible static collision entity
            ECSEngine::EntityID obstacle = em.CreateEntity("furniture collision");

            em.AddComponent(obstacle, ECSEngine::LocationComponent{{rectX, rectY}});

            ECSEngine::CollisionComponent box;
            box.staticEntity = 1;
            box.collisionBox = ECSEngine::Rect{{0, 0}, rectWidth, rectHeight};

            em.AddComponent(obstacle, box);
        }
    }
};

// Builds the NPC route-finding grid once, after the walls and collision rectangles are loaded.
// Squares under static collision boxes are blocked.
NavGrid BuildNavGrid(ECSEngine::SceneView<COMPONENTS>& scene) {
    NavGrid grid;
    grid.blocked.assign(grid.cols * grid.rows, false);

    auto& em = scene.GetEntityManager();
    for (auto& e : em) {
        auto id = e.GetID();
        // Only static boxes (walls, shelves) block squares, not movers like the player.
        if (!em.IsValid(id) || !em.HasComponent<ECSEngine::LocationComponent>(id) ||
            !em.HasComponent<ECSEngine::CollisionComponent>(id) ||
            !em.GetComponent<ECSEngine::CollisionComponent>(id).staticEntity) {
            continue;
        }
        // Box edges in world px; right and bottom are the last pixels inside the box.
        const auto& loc = em.GetComponent<ECSEngine::LocationComponent>(id).loc;
        const auto& box = em.GetComponent<ECSEngine::CollisionComponent>(id).collisionBox;
        float left = loc.x + box.topLeft.x;
        float top = loc.y + box.topLeft.y;
        float right = left + box.width - 1;
        float bottom = top + box.height - 1;

        // std::floor, not a cast, so edges left of or above the board give -1 instead of 0.
        int firstCol = static_cast<int>(std::floor((left - grid.originX) / grid.tile));
        int lastCol = static_cast<int>(std::floor((right - grid.originX) / grid.tile));
        int firstRow = static_cast<int>(std::floor((top - grid.originY) / grid.tile));
        int lastRow = static_cast<int>(std::floor((bottom - grid.originY) / grid.tile));

        for (int row = firstRow; row <= lastRow; row++) {
            for (int col = firstCol; col <= lastCol; col++) {
                // Wall boxes lie outside the floor, so skip squares that aren't on the board.
                if (col >= 0 && col < grid.cols && row >= 0 && row < grid.rows) {
                    grid.blocked[row * grid.cols + col] = true;
                }
            }
        }
    }

    for (int i = 0; i < grid.cols * grid.rows; i++) {
        if (!grid.blocked[i]) {
            grid.open.push_back(i);
        }
    }
    std::cout << grid.open.size() << " open squares\n";

    for (int row = 0; row < grid.rows; row++) {
        for (int col = 0; col < grid.cols; col++) {
            std::cout << (grid.blocked[row * grid.cols + col] ? '#' : '.');
        }
        std::cout << '\n';
    }

    return grid;
}

// How many random spots start with a banana, besides spots 1 and 4.
const std::size_t kRandomStartBananas = 5;


// banana sprite types
enum class BananaType {
    SHELF,
    LAYING_FREEZER,
    BASKET,
    STANDING_FREEZER
};

// Reads the banana spots from path + file: the spot count, then one "x y" line per spot (the
// banana's top-left corner), in spot order. Every spot is an entity that always exists; it holds a
// banana while it has a SpriteComponent. Spots 1 and 4 start full, plus kRandomStartBananas others.
// Returns the IDs and pictures of every spot made, in spot order, so the respawn system knows which
// picture belongs to each spot.
std::vector<BananaSpot> LoadBananaSpots(
    ECSEngine::SceneView<COMPONENTS>& scene,
    const std::string& path,
    const std::string& file,
    const std::array<ECSEngine::SpriteID, 4>& bananaPictures,
    std::uint8_t layer) {
    std::ifstream in(path + file);
    if (!in) {
        std::cerr << "cannot open " << path + file << "\n";
        return {};
    }

    int count;
    if (!(in >> count)) {
        std::cerr << file << ": no spot count\n";
        return {};
    }

    // Assign a banana picture to each spot, in the same order as store-bananas.map.
    const std::array<BananaType, 12> spotTypes = {
        BananaType::BASKET, // spot 1
        BananaType::BASKET, // spot 2
        BananaType::BASKET, // spot 3
        BananaType::SHELF, // spot 4
        BananaType::SHELF, // spot 5
        BananaType::SHELF, // spot 6
        BananaType::SHELF, // spot 7
        BananaType::BASKET, // spot 8
        BananaType::SHELF, // spot 9
        BananaType::STANDING_FREEZER, // spot 10
        BananaType::LAYING_FREEZER, // spot 11
        BananaType::SHELF // spot 12
    };

    auto& em = scene.GetEntityManager();

    std::vector<BananaSpot> spots;
    std::vector<std::size_t> others;

    for (int i = 0; i < count; i++) {
        float x, y;
        if (!(in >> x >> y)) {
            std::cerr << file << ": expected " << count << " spots, found " << i << "\n";
            return spots;
        }

        if (i >= static_cast<int>(spotTypes.size())) {
            std::cerr << file << ": no sprite type assigned to spot " << i + 1 << "\n";
            return spots;
        }

        std::size_t spriteIndex = static_cast<std::size_t>(spotTypes[i]);

        // Pictures are cut 1 px bigger on every side so the outline shader has see-through pixels
        // to draw on; the -1 offsets below keep the banana itself on (x, y).
        const std::array<ECSEngine::Rect, 4> bananaBounds = {
            ECSEngine::Rect{{0, 0}, 54, 46},
            ECSEngine::Rect{{0, 0}, 46, 46},
            ECSEngine::Rect{{0, 0}, 66, 58},
            ECSEngine::Rect{{0, 0}, 46, 30}
        };
        float yOffset = spotTypes[i] == BananaType::SHELF ? -1.0f : 0.0f;

        ECSEngine::SpriteComponent banana(
            bananaPictures[spriteIndex],
            ECSEngine::Rect{
                {-1.0f, yOffset - 1.0f},
                bananaBounds[spriteIndex].width,
                bananaBounds[spriteIndex].height
            },
            true,
            layer
        );
        banana.isCollectibleBanana = true;

        ECSEngine::EntityID spot = em.CreateEntity("banana spot");
        em.AddComponent(spot, ECSEngine::LocationComponent{{x, y}});

        spots.push_back({spot, banana});

        if (i == 0 || i == 3) {  // spots 1 and 4
            em.AddComponent(spot, banana);
        } else {
            others.push_back(static_cast<std::size_t>(i));
        }
    }

    std::mt19937 generator(std::random_device{}());
    std::shuffle(others.begin(), others.end(), generator);

    for (std::size_t i = 0; i < kRandomStartBananas && i < others.size(); i++) {
        const BananaSpot& spot = spots[others[i]];
        em.AddComponent(spot.id, spot.banana);
    }

    return spots;
}


// Player walking speed, in px/s.
const float kWalkSpeed = 300;
const float kDashSpeed = 1100;        // Player dash speed, in px/s.
const int kDashFrames = 15;           // Frames a dash lasts.
const int kDashCooldownFrames = 180;  // Frames from one dash to the next (3 s at 60 fps).

// One step in each FacingComponent direction: down, left, right, up, up-left, up-right,
// down-left, down-right.
const ECSEngine::Point2D kFacingDirections[8] = {{0, 1},   {-1, 0}, {1, 0},  {0, -1},
                                                 {-1, -1}, {1, -1}, {-1, 1}, {1, 1}};

// Sets the velocity and facing of every entity with an InputComponent and a MovementComponent from
// WASD or the arrow keys, and starts a dash on a fresh Space press. MovementSystem applies the
// velocity. KeyboardSystem must run before it, because it fills in keydown.
template <typename... Components>
class TopDownInputSystem : public ECSEngine::System<Components...> {
public:
    const std::string& GetName() const override {
        static const std::string name("TopDownInputSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(ECSEngine::EngineView<Components...>* /*engine*/,
                                 ECSEngine::SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();

        for (auto& e : em) {
            auto id = e.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<ECSEngine::InputComponent>(id) ||
                !em.template HasComponent<ECSEngine::MovementComponent>(id)) {
                continue;
            }

            auto& input = em.template GetComponent<ECSEngine::InputComponent>(id);
            const auto& keys = input.keydown;
            auto& velocity = em.template GetComponent<ECSEngine::MovementComponent>(id).velocity;

            // During a dash the dash velocity is kept, so walking must not overwrite it.
            bool dashing = input.lastDash < kDashFrames;
            if (!dashing) {
                // Rebuilt from the held keys every frame. Diagonals come out about 1.4x faster
                // than straight; dividing by the vector length would fix it.
                velocity = {0, 0};
                if (keys[ECSEngine::Key::D] || keys[ECSEngine::Key::Right]) velocity.x += kWalkSpeed;
                if (keys[ECSEngine::Key::A] || keys[ECSEngine::Key::Left]) velocity.x -= kWalkSpeed;
                // Screen y points down.
                if (keys[ECSEngine::Key::S] || keys[ECSEngine::Key::Down])
                    velocity.y += kWalkSpeed;
                if (keys[ECSEngine::Key::W] || keys[ECSEngine::Key::Up]) velocity.y -= kWalkSpeed;
            }

            input.lastDash += 1;
            bool spaceJustPressed =
                keys[ECSEngine::Key::Space] && !input.lastKeydown[ECSEngine::Key::Space];
            if (spaceJustPressed && input.lastDash >= kDashCooldownFrames) {
                // Dash the way the keys point; with none held, the way the player faces.
                ECSEngine::Point2D direction = velocity;
                if (direction.x == 0 && direction.y == 0) {
                    int facingNow = 0;
                    if (em.template HasComponent<ECSEngine::FacingComponent>(id)) {
                        facingNow = em.template GetComponent<ECSEngine::FacingComponent>(id).facing;
                    }
                    direction = kFacingDirections[facingNow];
                }
                // Dividing by the length gives every direction, diagonals too, the same speed.
                float length = std::hypot(direction.x, direction.y);
                velocity = {direction.x / length * kDashSpeed, direction.y / length * kDashSpeed};
                input.lastDash = 0;
            }

            // Must stay after the checks above, which compare against last frame's keys.
            input.lastKeydown = input.keydown;

            // Facing numbers are FacingComponent's; with no key held the last facing is kept.
            if (!em.template HasComponent<ECSEngine::FacingComponent>(id)) {
                continue;
            }
            int& facing = em.template GetComponent<ECSEngine::FacingComponent>(id).facing;
            bool left = velocity.x < 0;
            bool right = velocity.x > 0;
            bool up = velocity.y < 0;
            bool down = velocity.y > 0;
            if (up && left)
                facing = 4;
            else if (up && right)
                facing = 5;
            else if (down && left)
                facing = 6;
            else if (down && right)
                facing = 7;
            else if (left)
                facing = 1;
            else if (right)
                facing = 2;
            else if (up)
                facing = 3;
            else if (down)
                facing = 0;
        }

        return ECSEngine::kContinue;
    }
};


std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> CreateGameScene(
    Engine& engine,
    std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> mainMenuScene);

template <typename... Components>
class MainMenuSystem : public ECSEngine::System<Components...> {
public:
    explicit MainMenuSystem(
        Engine& gameEngine,
        std::weak_ptr<ECSEngine::SceneView<Components...>> mainMenuScene)
        : mGameEngine(&gameEngine), mMainMenuScene(std::move(mainMenuScene)) {}

    const std::string& GetName() const override {
        static const std::string name("MainMenuSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(
        ECSEngine::EngineView<Components...>* engine,
        ECSEngine::SceneView<Components...>* /*scene*/) override {

        const auto& keys = engine->GetKeys();
        const auto enterIndex =
            static_cast<std::size_t>(sf::Keyboard::Scancode::Enter);

        bool enterDown = keys[enterIndex];

        if (enterDown && !mEnterWasDown) {
            // removes main screen and starts gme
            engine->PopScene();

            auto mainMenuScene = mMainMenuScene.lock();
            if (mainMenuScene) {
                auto newGameScene = CreateGameScene(*mGameEngine, mainMenuScene);
                engine->AddScene(newGameScene);
            }
        }

        mEnterWasDown = enterDown;
        return ECSEngine::kContinue;
    }

private:
    Engine* mGameEngine;
    std::weak_ptr<ECSEngine::SceneView<Components...>> mMainMenuScene;
    bool mEnterWasDown = false;
};


template <typename... Components>
class PauseMenuSystem : public ECSEngine::System<Components...> {
public:
    explicit PauseMenuSystem(
        std::shared_ptr<ECSEngine::SceneView<Components...>> mainMenuScene)
        : mMainMenuScene(mainMenuScene) {}

    const std::string& GetName() const override {
        static const std::string name("PauseMenuSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(
        ECSEngine::EngineView<Components...>* engine,
        ECSEngine::SceneView<Components...>*) override {

        const auto& keys = engine->GetKeys();
        const auto escapeIndex =
            static_cast<std::size_t>(sf::Keyboard::Scancode::Escape);
        const auto qIndex =
            static_cast<std::size_t>(sf::Keyboard::Scancode::Q);

        bool escapePressed = keys[escapeIndex];
        bool qPressed = keys[qIndex];

        if (qPressed && !mQWasDown) {
            gReturnToMainMenu = true;
            engine->PopScene(); // remove pause scene
            mQWasDown = true;
            return ECSEngine::kContinue;
        }

        if (escapePressed && !mEscapeWasDown) {
            engine->PopScene();
        }

        mEscapeWasDown = escapePressed;
        mQWasDown = qPressed;

        return ECSEngine::kContinue;
    }

private:
    std::shared_ptr<ECSEngine::SceneView<Components...>> mMainMenuScene;
    bool mEscapeWasDown = true;
    bool mQWasDown = false;
};


template <typename... Components>
class GamePauseSystem : public ECSEngine::System<Components...> {
public:
    explicit GamePauseSystem(
        Engine& gameEngine,
        std::shared_ptr<ECSEngine::SceneView<Components...>> mainMenuScene)
        : mGameEngine(&gameEngine), mMainMenuScene(mainMenuScene) {}

    const std::string& GetName() const override {
        static const std::string name("GamePauseSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(
        ECSEngine::EngineView<Components...>* engine,
        ECSEngine::SceneView<Components...>* /*scene*/) override {

        if (gReturnToMainMenu) {
            gReturnToMainMenu = false;
            engine->PopScene();
            engine->AddScene(mMainMenuScene);
            return ECSEngine::kContinue;
        }

        const auto& keys = engine->GetKeys();
        const auto escapeIndex =
            static_cast<std::size_t>(sf::Keyboard::Scancode::Escape);

        bool escapeDown = keys[escapeIndex];

        if (escapeDown && !mEscapeWasDown) {
            auto pauseScene = CreatePauseMenuScene(*mGameEngine, mMainMenuScene);
            engine->AddScene(pauseScene);
        }

        mEscapeWasDown = escapeDown;
        return ECSEngine::kContinue;
    }

private:
    Engine* mGameEngine;
    std::shared_ptr<ECSEngine::SceneView<Components...>> mMainMenuScene;
    bool mEscapeWasDown = false;
};

template <typename... Components>
class GameOverSystem : public ECSEngine::System<Components...> {
public:
    explicit GameOverSystem(
        Engine& gameEngine,
        std::shared_ptr<ECSEngine::SceneView<Components...>> mainMenuScene)
        : mGameEngine(&gameEngine), mMainMenuScene(mainMenuScene) {}

    const std::string& GetName() const override {
        static const std::string name("GameOverSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(
        ECSEngine::EngineView<Components...>* engine,
        ECSEngine::SceneView<Components...>* scene) override {

        if (mGameOver) {
            return ECSEngine::kContinue;
        }

        auto& em = scene->GetEntityManager();

        for (auto& e : em) {
            auto id = e.GetID();

            if (!em.IsValid(id) || !em.template HasComponent<RunComponent>(id)) {
                continue;
            }

            const auto& run = em.template GetComponent<RunComponent>(id);

            if (run.lives <= 0 || run.timeLeft <= 0.0f) {
                mGameOver = true;

                auto gameOverScene = CreateGameOverScene(
                    *mGameEngine, run.score, mMainMenuScene);

                engine->AddScene(gameOverScene);
                break;
            }
        }

        return ECSEngine::kContinue;
    }

private:
    Engine* mGameEngine;
    std::shared_ptr<ECSEngine::SceneView<Components...>> mMainMenuScene;
    bool mGameOver = false;
};

template <typename... Components>
class GameOverMenuSystem : public ECSEngine::System<Components...> {
public:
    explicit GameOverMenuSystem(
        std::shared_ptr<ECSEngine::SceneView<Components...>> mainMenuScene)
        : mMainMenuScene(mainMenuScene) {}

    const std::string& GetName() const override {
        static const std::string name("GameOverMenuSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(
        ECSEngine::EngineView<Components...>* engine,
        ECSEngine::SceneView<Components...>*) override {

        const auto& keys = engine->GetKeys();
        const auto enterIndex =
            static_cast<std::size_t>(sf::Keyboard::Scancode::Enter);

        bool enterDown = keys[enterIndex];

        if (enterDown && !mEnterWasDown) {
            // remove game over and game scenes, then return to the menu
            engine->PopScene();
            engine->PopScene();
            engine->AddScene(mMainMenuScene);
        }

        mEnterWasDown = enterDown;

        return ECSEngine::kContinue;
    }

private:
    std::shared_ptr<ECSEngine::SceneView<Components...>> mMainMenuScene;
    bool mEnterWasDown = false;
};

template <typename... Components>
class TitleImageSystem : public ECSEngine::System<Components...> {
public:
    explicit TitleImageSystem(const std::string& path) {
        if (!mTitleTexture.loadFromFile(path)) {
            throw std::runtime_error("failed to load title image: " + path);
        }

        mTitleSprite = std::make_unique<sf::Sprite>(mTitleTexture);

        auto size = mTitleTexture.getSize();

        // fit the title inside a 1200x650 area
        float scaleX = 1200.0f / static_cast<float>(size.x);
        float scaleY = 650.0f / static_cast<float>(size.y);
        float scale = std::min(scaleX, scaleY);

        mTitleSprite->setScale({scale, scale});

        // center the title horizontally and place its top at y = 80
        float scaledWidth = size.x * scale;

        mTitleSprite->setPosition({
            (1024.0f - scaledWidth) / 2.0f,
            80.0f
        });
    }

    const std::string& GetName() const override {
        static const std::string name("TitleImageSystem");
        return name;
    }

    ECSEngine::tSystemReturn Run(
        ECSEngine::EngineView<Components...>* /*engine*/,
        ECSEngine::SceneView<Components...>* scene) override {

        auto window = scene->GetWindowManager().GetWindow();

        if (window && window->isOpen() && mTitleSprite) {
            window->draw(*mTitleSprite);
        }

        return ECSEngine::kContinue;
    }

private:
    sf::Texture mTitleTexture;
    std::unique_ptr<sf::Sprite> mTitleSprite;
};

std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> CreateMainMenuScene(
    Engine& engine) {

    auto scene = engine.MakeScene();
    auto& em = scene->GetEntityManager();
    
    
    sf::Image backgroundCheck;

    if (!backgroundCheck.loadFromFile(gResourcePath + "Background Screen.png")) {
        throw std::runtime_error("failed to load Background Screen.png from: " + gResourcePath);
    }

    auto backgroundSize = backgroundCheck.getSize();

    std::cout << "background size: "
            << backgroundSize.x << " x "
            << backgroundSize.y << "\n";

    gMenuBackgroundTexture = RegisterTextureOnce(engine, 
        gResourcePath + "Background Screen.png",
        ECSEngine::Rect{
            {0.0f, 0.0f},
            static_cast<float>(backgroundSize.x),
            static_cast<float>(backgroundSize.y)
        });

    
    // background image
    auto background = em.CreateEntity("menu background");
    em.AddComponent(background, ECSEngine::LocationComponent{{0, 0}});
    em.AddComponent(background, ECSEngine::SpriteComponent(
        gMenuBackgroundTexture,
        ECSEngine::Rect{{0, 0}, 1024, 768},
        false,
        0));


    auto& systems = scene->GetSystemManager();

    systems.AddSystem(
        std::make_unique<MainMenuSystem<COMPONENTS>>(engine, scene));

    systems.AddSystem(
        std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());

    // draw the title after the background
    systems.AddSystem(
        std::make_unique<TitleImageSystem<COMPONENTS>>(
            gResourcePath + "Title.png"));

    return scene;
}

std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> CreatePauseMenuScene(
    Engine& engine,
    std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> mainMenuScene) {

    auto scene = engine.MakeScene();
    auto& em = scene->GetEntityManager();

    // background image
    auto background = em.CreateEntity("pause background");
    em.AddComponent(background, ECSEngine::LocationComponent{{0, 0}});
    em.AddComponent(background, ECSEngine::SpriteComponent(
        gMenuBackgroundTexture,
        ECSEngine::Rect{{0, 0}, 1024, 768},
        false,
        0));

    auto& systems = scene->GetSystemManager();

    // escape and q
    systems.AddSystem(std::make_unique<PauseMenuSystem<COMPONENTS>>(mainMenuScene));

    // draw the background first
    systems.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());

    // draw the pause title over the background
    systems.AddSystem(std::make_unique<TitleImageSystem<COMPONENTS>>(gResourcePath + "Pause Title.png"));

    return scene;
}

std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> CreateGameOverScene(
    Engine& engine,
    int finalScore,
    std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> mainMenuScene) {

    auto scene = engine.MakeScene();
    auto& em = scene->GetEntityManager();

    // background image
    auto background = em.CreateEntity("game over background");
    em.AddComponent(background, ECSEngine::LocationComponent{{0, 0}});
    em.AddComponent(background, ECSEngine::SpriteComponent(
        gMenuBackgroundTexture,
        ECSEngine::Rect{{0, 0}, 1024, 768},
        false,
        0));

    // load the digit pictures used by the HUD
    std::vector<ECSEngine::SpriteID> digitPictures;
    for (int i = 0; i < 10; i++) {
        digitPictures.push_back(RegisterTextureOnce(
            engine,
            gResourcePath + "hud-digits.png",
            ECSEngine::Rect{{24.0f * i, 0.0f}, 24.0f, 32.0f}));
    }

    // display the final score as three digits
    int score = std::clamp(finalScore, 0, 999);
    int digits[3] = {score / 100, (score / 10) % 10, score % 10};

    float digitWidth = 72.0f;
    float digitHeight = 96.0f;

    float startX = (1024.0f - 3.0f * digitWidth) / 2.0f;
    float y = 450.0f;

    for (int i = 0; i < 3; i++) {
        auto digit = em.CreateEntity("final score digit");

        em.AddComponent(digit, ECSEngine::LocationComponent{
            {startX + digitWidth * i, y}
        });

        em.AddComponent(digit, ECSEngine::SpriteComponent(
            digitPictures[digits[i]],
            ECSEngine::Rect{{0, 0}, digitWidth, digitHeight},
            false,
            251));
    }

    auto& systems = scene->GetSystemManager();

    systems.AddSystem(
        std::make_unique<GameOverMenuSystem<COMPONENTS>>(mainMenuScene));

    systems.AddSystem(
        std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());

    systems.AddSystem(
        std::make_unique<TitleImageSystem<COMPONENTS>>(
            gResourcePath + "game over score.png"));

    return scene;
}

std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> CreateGameScene(
    Engine& engine,
    std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> mainMenuScene) {
    auto scene = engine.MakeScene();
    auto& em = scene->GetEntityManager();

    // The outside scenery is drawn behind the store as two strips of Window.png. The far skyline
    // moves slower than the street just outside, giving two parallax layers. Both are layer 0;
    // the street is made second so it is drawn over the skyline.
    const std::array<ECSEngine::Rect, 2> sceneryRects = {
        ECSEngine::Rect{{0, 0}, 2048, 152},   // sky and skyline
        ECSEngine::Rect{{0, 152}, 2048, 104}  // road and sidewalk
    };
    const std::array<float, 2> sceneryFactors = {0.1f, 0.4f};

    for (std::size_t i = 0; i < sceneryRects.size(); i++) {
        ECSEngine::SpriteID sceneryPicture =
            RegisterTextureOnce(engine, gResourcePath + "Window.png", sceneryRects[i]);

        ECSEngine::EntityID scenery = em.CreateEntity("outside scenery");
        em.AddComponent(scenery, ECSEngine::LocationComponent{{0, 0}});

        ECSEngine::SpriteComponent scenerySprite(sceneryPicture, sceneryRects[i], true, 0);
        scenerySprite.parallaxFactor = sceneryFactors[i];
        scenerySprite.parallaxXOnly = true;

        em.AddComponent(scenery, scenerySprite);
    }

    scene->GetShaderManager().RegisterShader(gResourcePath + "hit.frag", "hit");
    scene->GetShaderManager().RegisterShader(gResourcePath + "outline.frag", "outline");
    scene->GetShaderManager().RegisterShader(gResourcePath + "ghost.frag", "ghost");
    // The outline shader samples one atlas pixel away; the atlas size is fixed, so set it once.
    sf::Vector2u atlasSize = engine.GetSpriteManager().GetTexture().getSize();
    scene->GetShaderManager().GetShader("outline")->setUniform(
        "texel",
        sf::Vector2f(1.f / static_cast<float>(atlasSize.x), 1.f / static_cast<float>(atlasSize.y)));

    // The store background is cut into four pieces, one map file each. They don't overlap, and
    // all go on layer 1, the second lowest, so everything added later is drawn on top of them. Only the
    // floor is walkable; the wall and borders are solid, so together they fence in the store.
    LoadMap(engine, *scene, gResourcePath, "store.map", 1, false);       // floor: 31x26 tiles of 64
    LoadMap(engine, *scene, gResourcePath, "store-wall.map", 1, true);   // wall: one 2048x256 piece
    LoadMap(engine, *scene, gResourcePath, "store-side.map", 1, true);   // left and right borders
    LoadMap(engine, *scene, gResourcePath, "store-bottom.map", 1, true); // bottom row and border

    // Furniture goes on layer 10, above the background.
    // SpriteSystem now depth-sorts foreground sprites by their bottom Y-coordinate across layers.
    LoadPieces(engine, *scene, gResourcePath, "store-furniture.map", 10);

    // The hanging signs are separate sprites so each one can depth-sort against the shelves.
    // Their source rectangles also define their positions in the original 2048x2048 image.
    const std::array<ECSEngine::Rect, 6> signRects = {
        ECSEngine::Rect{{1204, 720}, 164, 84},
        ECSEngine::Rect{{1204, 976}, 164, 84},
        ECSEngine::Rect{{1200, 1232}, 164, 84},
        ECSEngine::Rect{{688, 1488}, 164, 84},
        ECSEngine::Rect{{688, 1744}, 164, 84},
        ECSEngine::Rect{{112, 1816}, 164, 84}
    };

    for (std::size_t i = 0; i < signRects.size(); i++) {
        ECSEngine::SpriteID signPicture =
            RegisterTextureOnce(engine, 
                gResourcePath + "Grocery Store Signs.png",
                signRects[i]);

        ECSEngine::EntityID sign = em.CreateEntity("hanging sign");
        em.AddComponent(sign, ECSEngine::LocationComponent{{0, 0}});

        ECSEngine::SpriteComponent signSprite(
            signPicture,
            signRects[i],
            true,
            30);
        signSprite.parallaxFactor = 0.975f; // to make it move nooot that much
        signSprite.isParallaxSign = true;

        em.AddComponent(sign, signSprite);
    }

    LoadCollisionImage(*scene, gResourcePath, "store-collision.png");
    NavGrid grid = BuildNavGrid(*scene);
    // The player is the monkey: the 80 x 112 box at column 2, row 1 of characters.png (standing,
    // facing down), drawn at its own size so the pixels stay sharp, centred on its location.
    ECSEngine::EntityID player = em.CreateEntity("player");
    em.AddComponent(player, ECSEngine::LocationComponent{kEntrance});
    em.AddComponent(player, ECSEngine::MovementComponent{{0, 0}});
    // 3 walking pictures for each of the 8 facings (FacingComponent's order). Spots 0-3 start at
    // x = 0 in the sheet and spots 4-7 at x = 240; pictures are 80 px apart, rows 112 px apart.
    ECSEngine::FacingComponent playerFacing;
    for (std::size_t spot = 0; spot < 8; spot++) {
        int left = spot < 4 ? 0 : 240;
        int y = static_cast<int>(spot % 4) * 112;
        for (std::size_t column = 0; column < 3; column++) {
            int x = left + static_cast<int>(column) * 80;
            playerFacing.pictures[spot][column] = RegisterTextureOnce(engine, 
                gResourcePath + "characters.png", ECSEngine::Rect{{x, y}, 80, 112});
        }
    }
    ECSEngine::SpriteComponent playerSprite(
        playerFacing.pictures[0][1],
        ECSEngine::Rect{{-40, -56}, 80, 112},
        true,
        10);
    playerSprite.isPlayer = true;
    em.AddComponent(player, playerSprite);
    em.AddComponent(player, playerFacing);
    ECSEngine::InputComponent playerInput(player);
    // As if the last dash was long ago, so the run doesn't start mid-dash or on cooldown.
    playerInput.lastDash = kDashCooldownFrames;
    em.AddComponent(player, playerInput);
    // The box covers only the feet (bottom 28 px, centred), so the head may overlap the shelf
    // behind it in the top-down view. 44 px wide fits the 64 px aisles.
    ECSEngine::CollisionComponent playerBox;
    playerBox.collisionBox = ECSEngine::Rect{{-22, 24}, 44, 28};
    em.AddComponent(player, playerBox);
    em.AddComponent(player, BananaBagComponent{});
    em.AddComponent(player, RunComponent{});

    // The 4 looks: red, yellow and purple hair (shoppers) and blue hair (employees); lookX is where
    // each block starts in characters.png. They are cut here so the sprite sheet is finished
    // before the game starts. Rows are down, left, right, up (FacingComponent's spots 0-3); people
    // never walk diagonally, so spots 4-7 (up-left, up-right, down-left, down-right) reuse left and
    // right.
    std::array<ECSEngine::FacingComponent, 4> personLooks;
    const int lookX[4] = {752, 1008, 1260, 496};
    for (std::size_t look = 0; look < 4; look++) {
        for (std::size_t spot = 0; spot < 4; spot++) {
            int y = static_cast<int>(spot) * 112;
            for (std::size_t column = 0; column < 3; column++) {
                int x = lookX[look] + static_cast<int>(column) * 80;
                personLooks[look].pictures[spot][column] =
                    RegisterTextureOnce(engine, gResourcePath + "characters.png",
                                                              ECSEngine::Rect{{x, y}, 80, 112});
            }
        }
        personLooks[look].pictures[4] = personLooks[look].pictures[1];
        personLooks[look].pictures[5] = personLooks[look].pictures[2];
        personLooks[look].pictures[6] = personLooks[look].pictures[1];
        personLooks[look].pictures[7] = personLooks[look].pictures[2];
    }
    std::array<ECSEngine::FacingComponent, 3> shopperLooks{personLooks[0], personLooks[1],
                                                           personLooks[2]};
    const ECSEngine::FacingComponent& employeeLook = personLooks[3];

    // create camera entity
    ECSEngine::EntityID cameraEntity = em.CreateEntity("camera");

    ECSEngine::CameraComponent camera;

    camera.position = {1024.0f, 1008.0f};
    camera.worldUnitsPerPixel = 1.0f;

    camera.worldWidth = 2048.0f;
    camera.worldHeight = 2016.0f;

    camera.speed = 1.0f;

    em.AddComponent(cameraEntity, camera);

    // make camera follow the player
    ECSEngine::CameraFollower follower;
    follower.entityID = player;

    em.AddComponent(cameraEntity, follower);

    // foreground image of furniture all stocked
    //ECSEngine::SpriteID foregroundPicture = engine.GetSpriteManager().RegisterTexture(gResourcePath + "Grocery Store Stocked.png", ECSEngine::Rect{{0, 0}, 2048, 2016});
    // The banana pictures: the whole 48 x 48 file, drawn at its own size so the pixels stay sharp.
    // The four collectible banana pictures, one for each type of furniture.
    std::array<ECSEngine::SpriteID, 4> bananaPictures = {
        RegisterTextureOnce(engine, 
            gResourcePath + "CollectibleBananas.png",
            ECSEngine::Rect{{107, 323}, 54, 46}),

        RegisterTextureOnce(engine, 
            gResourcePath + "CollectibleBananas.png",
            ECSEngine::Rect{{167, 303}, 46, 46}),

        RegisterTextureOnce(engine, 
            gResourcePath + "CollectibleBananas.png",
            ECSEngine::Rect{{223, 291}, 66, 58}),

        RegisterTextureOnce(engine, 
            gResourcePath + "CollectibleBananas.png",
            ECSEngine::Rect{{291, 299}, 46, 30})
    };


    ECSEngine::SpriteID ghostPicture = RegisterTextureOnce(engine, 
        gResourcePath + "banana-ghost.png", ECSEngine::Rect{{0, 0}, 48, 48});
    ECSEngine::SpriteID panelPicture = RegisterTextureOnce(engine, 
        gResourcePath + "hud-panel.png", ECSEngine::Rect{{0, 0}, 136, 100});
    // The HUD's full slots need an ID outside bananaPictures, which GrabSystem treats as bananas
    // to grab. The HUD needs no outline, so it takes only the 48 x 48 banana inside the border.
    ECSEngine::SpriteID hudBananaPicture = RegisterTextureOnce(engine, 
        gResourcePath + "banana.png", ECSEngine::Rect{{2, 2}, 48, 48});
    ECSEngine::SpriteID thrownBananaPicture = RegisterTextureOnce(engine, 
        gResourcePath + "banana.png", ECSEngine::Rect{{2, 2}, 48, 48});
    ECSEngine::SpriteID heartPicture = RegisterTextureOnce(engine,
        gResourcePath + "heart.png", ECSEngine::Rect{{0, 0}, 32, 32});
    ECSEngine::SpriteID emptyHeartPicture = RegisterTextureOnce(engine,
        gResourcePath + "heart-empty.png", ECSEngine::Rect{{0, 0}, 32, 32});
    // An employee's sight cone: a see-through 90-degree wedge, 320 px long, pointing right from
    // the picture's centre. VisionConeSystem rotates it to the employee's facing.
    ECSEngine::SpriteID conePicture = RegisterTextureOnce(engine,
        gResourcePath + "vision-cone.png", ECSEngine::Rect{{0, 0}, 640, 640});
    ECSEngine::SpriteID starPicture = RegisterTextureOnce(engine,
        gResourcePath + "star.png", ECSEngine::Rect{{0, 0}, 16, 16});
    // The puff a chasing employee kicks up at its feet.
    ECSEngine::SpriteID dustPicture = RegisterTextureOnce(engine,
        gResourcePath + "dust.png", ECSEngine::Rect{{0, 0}, 8, 8});
    // The red "!" above an employee that is chasing the player.
    ECSEngine::SpriteID markPicture = RegisterTextureOnce(engine,
        gResourcePath + "exclaim.png", ECSEngine::Rect{{0, 0}, 12, 28});

    // The HUD is fixed to the screen (worldSpace false). Layer 250 is above the whole store; the
    // slots, hearts and digits go on 251, above the panel.
    ECSEngine::EntityID hudPanel = em.CreateEntity("hud panel");
    em.AddComponent(hudPanel, ECSEngine::LocationComponent{{8, 6}});
    em.AddComponent(hudPanel, ECSEngine::SpriteComponent(
                                  panelPicture, ECSEngine::Rect{{0, 0}, 136, 100}, false, 250));
    std::vector<ECSEngine::EntityID> hudSlots;
    for (int i = 0; i < kMaxBananas; i++) {
        ECSEngine::EntityID slot = em.CreateEntity("hud slot");
        em.AddComponent(slot,
                        ECSEngine::LocationComponent{{static_cast<float>(16 + 40 * i), 60.0f}});
        em.AddComponent(slot, ECSEngine::SpriteComponent(
                                  ghostPicture, ECSEngine::Rect{{0, 0}, 32, 32}, false, 251));
        hudSlots.push_back(slot);
    }
    std::vector<ECSEngine::EntityID> hudHearts;
    for (int i = 0; i < kStartLives; i++) {
        ECSEngine::EntityID heart = em.CreateEntity("hud heart");
        em.AddComponent(heart,
                        ECSEngine::LocationComponent{{static_cast<float>(16 + 40 * i), 16.0f}});
        em.AddComponent(heart, ECSEngine::SpriteComponent(
                                   heartPicture, ECSEngine::Rect{{0, 0}, 32, 32}, false, 251));
        hudHearts.push_back(heart);
    }
    // hud-digits.png is 11 cells of 24 x 32: digits 0-9, then ':' (cell 10).
    std::vector<ECSEngine::SpriteID> digitPictures;
    for (int i = 0; i < 11; i++) {
        digitPictures.push_back(RegisterTextureOnce(engine,
            gResourcePath + "hud-digits.png", ECSEngine::Rect{{24 * i, 0}, 24, 32}));
    }
    // Top-right, 16 px from the right edge: the score as 3 digits on row 1, the time left as M:SS
    // (4 cells) on row 2.
    auto makeDigits = [&](int count, float x, float y) {
        std::vector<ECSEngine::EntityID> digits;
        for (int i = 0; i < count; i++) {
            ECSEngine::EntityID digit = em.CreateEntity("hud digit");
            em.AddComponent(digit, ECSEngine::LocationComponent{{x + 24.0f * i, y}});
            em.AddComponent(digit, ECSEngine::SpriteComponent(
                                       digitPictures[0], ECSEngine::Rect{{0, 0}, 24, 32}, false,
                                       251));
            digits.push_back(digit);
        }
        return digits;
    };
    std::vector<ECSEngine::EntityID> scoreDigits = makeDigits(3, 1024.0f - 16.0f - 72.0f, 16.0f);
    std::vector<ECSEngine::EntityID> timeDigits = makeDigits(4, 1024.0f - 16.0f - 96.0f, 60.0f);
    // Layer 20: above the furniture (10), so bananas on shelves show, and below the player (20).
    const std::uint8_t bananaLayer = 20;
    std::vector<BananaSpot> bananaSpots = LoadBananaSpots(*scene, gResourcePath, "store-bananas.map", bananaPictures, bananaLayer);
    // // foreground entity of shelves being stocked w items
    // ECSEngine::EntityID foreground = em.CreateEntity("foreground");

    // em.AddComponent(foreground, ECSEngine::LocationComponent{{0, 0}});
    // em.AddComponent(foreground, ECSEngine::SpriteComponent(
    //      foregroundPicture,
    //      ECSEngine::Rect{{0, 0}, 2048, 2016}, true, 30));

    // Order matters: keys become a velocity, the velocity moves entities, collision pushes them
    // out of anything solid, and SpriteSystem draws last.
    auto& systems = scene->GetSystemManager();

    systems.AddSystem(std::make_unique<ECSEngine::KeyboardSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<TopDownInputSystem<COMPONENTS>>());
    // Afterimages behind a dash; before MovementSystem, so the trail starts at the dash start.
    systems.AddSystem(std::make_unique<DashAfterimageSystem<COMPONENTS>>(kDashFrames));
    systems.AddSystem(std::make_unique<ECSEngine::FacingSystem<COMPONENTS>>());

    // throw bananas in the direction the player is facing
    systems.AddSystem(std::make_unique<BananaThrowSystem<COMPONENTS>>(thrownBananaPicture));

    systems.AddSystem(std::make_unique<GrabSystem<COMPONENTS>>(bananaPictures));
    systems.AddSystem(
        std::make_unique<BananaRespawnSystem<COMPONENTS>>(bananaSpots));
    // Counts closing time down; before HudSystem, so the HUD shows this frame's time.
    systems.AddSystem(std::make_unique<RunClockSystem<COMPONENTS>>());
    systems.AddSystem(
        std::make_unique<HudSystem<COMPONENTS>>(hudSlots, hudBananaPicture, ghostPicture,
                                                scoreDigits, timeDigits, digitPictures,
                                                hudHearts, heartPicture, emptyHeartPicture));
    systems.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    // Shoppers enter at the door (layer 10). No CollisionComponent: they only walk open squares.
    systems.AddSystem(std::make_unique<ShopperSpawnSystem<COMPONENTS>>(shopperLooks, 10));
    // Employees enter at the staff door (layer 10).
    systems.AddSystem(std::make_unique<EmployeeSpawnSystem<COMPONENTS>>(employeeLook, 10,
                                                                        conePicture, markPicture));
    // Picks who chases the player and routes them to it; before WalkSystem, which walks the routes.
    systems.AddSystem(std::make_unique<EmployeeChaseSystem<COMPONENTS>>(grid));
    // Counts stuns down; before WalkSystem, so a walker moves on the frame its stun ends.
    systems.AddSystem(std::make_unique<ECSEngine::StunSystem<COMPONENTS>>());
    // Sets every walker's velocity (shoppers and employees), so it runs before MovementSystem.
    systems.AddSystem(std::make_unique<WalkSystem<COMPONENTS>>(grid));
    systems.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    // Employees catch the player; after Movement and Collision, so it compares final positions.
    systems.AddSystem(std::make_unique<CatchSystem<COMPONENTS>>());
    // Moves and turns the employees' sight cones; after MovementSystem, so they keep up.
    systems.AddSystem(std::make_unique<VisionConeSystem<COMPONENTS>>());

    // update thrown bananas (spin them and remove them after their lifetime)
    systems.AddSystem(std::make_unique<BananaProjectileSystem<COMPONENTS>>(starPicture));
    // Dust at chasing employees' feet; after WalkSystem, so stunned chasers make none.
    systems.AddSystem(std::make_unique<ChaseDustSystem<COMPONENTS>>(dustPicture));
    systems.AddSystem(std::make_unique<ECSEngine::ParticleSystem<COMPONENTS>>());
    // Ends the red hit blink; after StunSystem, so it sees this frame's ended stuns.
    systems.AddSystem(std::make_unique<HitBlinkSystem<COMPONENTS>>());
    // Sends the time to the blinking shaders; before SpriteSystem draws with them.
    systems.AddSystem(std::make_unique<ShaderClockSystem<COMPONENTS>>());

    // update camera after player movement and collision
    systems.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());

    // draw world sprites, foreground overlay, then hud
    systems.AddSystem(
        std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>()
    );

    // let the game scene know which main menu to return to
    systems.AddSystem(
    std::make_unique<GamePauseSystem<COMPONENTS>>(engine, mainMenuScene));

    systems.AddSystem(
        std::make_unique<GameOverSystem<COMPONENTS>>(engine, mainMenuScene));

    return scene;
}

std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> CreateGameOverScene(
    Engine& engine,
    int finalScore,
    std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> mainMenuScene);

int main() {
    Engine engine(1024, 768, "Superstore");

    // CollisionSystem plays "land" when the player comes down onto something, and the game stops
    // with an error if no sound has that name.
    engine.GetSoundManager().RegisterSound(gResourcePath + "footstep_grass_003.ogg", "land");

    auto menuScene = CreateMainMenuScene(engine);

    // start with the main menu
    engine.AddScene(menuScene);
    engine.Run();

    return 0;
}
