// Shows the store background (floor, wall, side borders, bottom strip) and the furniture. The
// store is 2048x2016 but the window is 1024x768, so only the top-left part is visible until a
// camera is added. The camera comes later.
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

// These structs must be declared before the system headers below, which name them directly
#include "AngryComponent.h"
#include "AngrySystem.h"
#include "BananaBagComponent.h"
#include "BananaProjectileComponent.h"
#include "BananaProjectileSystem.h"
#include "BananaRespawnSystem.h"
#include "BananaThrowSystem.h"
#include "BananaTimerComponent.h"
#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "EmployeeComponent.h"
#include "ECSEngine.h"
#include "EntityManager.h"
#include "FacingComponent.h"
#include "FacingSystem.h"
#include "GrabSystem.h"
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
#include "ShopperComponent.h"
#include "ShopperSpawnSystem.h"
#include "ParticleComponent.h"
#include "ParticleSystem.h"
#include "StunComponent.h"
#include "StunSystem.h"
#include "WalkSystem.h"
#include "WalkerComponent.h"
#include "SpawnComponent.h"
#include "SpawnSystem.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SpriteSystem.h"
#include <SFML/Graphics/Image.hpp>
#include <SFML/Window/Keyboard.hpp>

// Where the PNGs and map files are, relative to the folder the program runs from (build/store).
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
        ECSEngine::StunComponent, RunComponent, ECSEngine::ParticleComponent, AngryComponent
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


// Reads the dictionary at the start of a level file: "dictionary 1", then one line per letter:
// letter, PNG name, x, y, width, height. The rectangle is the piece of the PNG that the letter
// shows. Each piece is registered with the SpriteManager, which copies it into the shared sprite
// sheet. Reading stops after the word endWord, which starts the next part of the file. Returns the
// sprite for each letter.
std::unordered_map<std::string, ECSEngine::SpriteID> LoadDictionary(Engine& engine,
                                                                    std::ifstream& in,
                                                                    const std::string& path,
                                                                    const std::string& endWord) {
    std::string word;
    int dictionaryType;
    in >> word >> dictionaryType;  // "dictionary 1"; the number is not used yet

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

// Reads the map file path + file and adds one entity to the scene for every letter in its grid.
// A map file has three parts:
//   1. A dictionary that ends with the word "map" (see LoadDictionary).
//   2. "map origin X Y tile W H size COLS ROWS": where the grid's top-left corner is in the
//      world, how big each cell is, and how many cells across and down.
//   3. ROWS lines of COLS letters. '.' means an empty cell.
// layer is the draw order of every tile from this file: lower layers are drawn first (underneath).
// solid gives every tile a static collision box the size of the tile, so nothing walks through it.
void LoadMap(Engine& engine, ECSEngine::SceneView<COMPONENTS>& scene, const std::string& path,
             const std::string& file, std::uint8_t layer, bool solid) {
    std::ifstream in(path + file);
    if (!in) {
        std::cerr << "cannot open " << path + file << "\n";
        return;
    }

    // Part 1: the dictionary.
    auto sprites = LoadDictionary(engine, in, path, "map");

    // Part 2: the grid size. The words "origin", "tile" and "size" are read into word and ignored.
    std::string word;
    float ox, oy, tw, th;
    int gw, gh;
    in >> word >> ox >> oy >> word >> tw >> th >> word >> gw >> gh;

    // Part 3: the grid itself, one row of letters at a time.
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
            // at() throws if the letter was never in the dictionary, instead of silently drawing
            // sprite 0.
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

// Reads the piece file path + file and adds one entity per line, for things that don't sit on a
// grid, like furniture. The file has a dictionary that ends with the word "pieces" (see
// LoadDictionary), then how many pieces there are, then one line per piece: letter, x, y. (x, y)
// is the piece's top-left corner in the world, and it is drawn at the size it was cut from its PNG.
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

        // at() throws if the letter was never in the dictionary, as in LoadMap. The sprite
        // remembers the size of its piece, so the file doesn't have to repeat it on every line.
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
// For now every square starts open; marking the squares under static collision boxes comes next.
NavGrid BuildNavGrid(ECSEngine::SceneView<COMPONENTS>& scene) {
    NavGrid grid;
    grid.blocked.assign(grid.cols * grid.rows, false);

    auto& em = scene.GetEntityManager();
    for (auto& e : em) {
        auto id = e.GetID();
        // Only static boxes (walls, shelves) block squares; moving things like the player don't.
        if (!em.IsValid(id) || !em.HasComponent<ECSEngine::LocationComponent>(id) ||
            !em.HasComponent<ECSEngine::CollisionComponent>(id) ||
            !em.GetComponent<ECSEngine::CollisionComponent>(id).staticEntity) {
            continue;
        }
        // The box's edges in world pixels. right and bottom are the last pixels inside the box.
        const auto& loc = em.GetComponent<ECSEngine::LocationComponent>(id).loc;
        const auto& box = em.GetComponent<ECSEngine::CollisionComponent>(id).collisionBox;
        float left = loc.x + box.topLeft.x;
        float top = loc.y + box.topLeft.y;
        float right = left + box.width - 1;
        float bottom = top + box.height - 1;

        // Which columns and rows those edges are on. std::floor, not a cast, so a pixel left of
        // the floor (-0.5 squares) becomes column -1 instead of column 0.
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

    // List the open squares once, so shoppers can pick a random goal from them.
    for (int i = 0; i < grid.cols * grid.rows; i++) {
        if (!grid.blocked[i]) {
            grid.open.push_back(i);
        }
    }
    std::cout << grid.open.size() << " open squares\n";

    // Print the grid once so it can be checked against the store: # blocked, . open.
    for (int row = 0; row < grid.rows; row++) {
        for (int col = 0; col < grid.cols; col++) {
            std::cout << (grid.blocked[row * grid.cols + col] ? '#' : '.');
        }
        std::cout << '\n';
    }

    return grid;
}

// How many spots start with a banana besides spots 1 and 4, which always do.
const std::size_t kRandomStartBananas = 5;


// banana sprite types
enum class BananaType {
    SHELF,
    LAYING_FREEZER,
    BASKET,
    STANDING_FREEZER
};

// Reads the banana spots from path + file: how many spots there are, then one "x y" line per spot,
// in spot order (the first line is spot 1). (x, y) is the top-left corner of a banana on that spot.
// Every spot is an entity that always exists. A spot with a SpriteComponent holds a banana; a spot
// without one is empty. Spots 1 and 4 start with a banana, plus kRandomStartBananas random others.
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

        // Each picture is cut 1 px bigger on every side than its banana, so the outline shader has
        // see-through pixels to draw on; the -1 offset below keeps the banana itself on (x, y).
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

    // Shuffle the other spots into a random order and fill the first few.
    std::mt19937 generator(std::random_device{}());
    std::shuffle(others.begin(), others.end(), generator);

    for (std::size_t i = 0; i < kRandomStartBananas && i < others.size(); i++) {
        const BananaSpot& spot = spots[others[i]];
        em.AddComponent(spot.id, spot.banana);
    }

    return spots;
}


// Speed of the player walking in the store, in pixels per second. A guess to be tuned.
const float kWalkSpeed = 300;

// Walks every entity that has an InputComponent and a MovementComponent with the four arrow keys.
// Unlike the platformer's InputSystem there is no gravity, jumping or dashing: Up and Down move
// the entity just like Left and Right. It sets the velocity; MovementSystem then moves the entity.
// KeyboardSystem must run before it, because it fills in the InputComponent's keydown.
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

            const auto& keys = em.template GetComponent<ECSEngine::InputComponent>(id).keydown;
            auto& velocity = em.template GetComponent<ECSEngine::MovementComponent>(id).velocity;

            // Start from standing still, then add the speed of each held key, so Left and Right
            // held together cancel out. shortcut: a diagonal is about 1.4x faster than straight,
            // fix it by dividing by the vector length once it matters.
            velocity = {0, 0};
            // WASD is the design's control scheme; the arrow keys also work.
            if (keys[ECSEngine::Key::D] || keys[ECSEngine::Key::Right]) velocity.x += kWalkSpeed;
            if (keys[ECSEngine::Key::A] || keys[ECSEngine::Key::Left]) velocity.x -= kWalkSpeed;
            // screen y points down
            if (keys[ECSEngine::Key::S] || keys[ECSEngine::Key::Down]) velocity.y += kWalkSpeed;
            if (keys[ECSEngine::Key::W] || keys[ECSEngine::Key::Up]) velocity.y -= kWalkSpeed;

            // Turn to face the way it walks (numbers as in FacingComponent). With no key held
            // none of the ifs match, so it keeps looking the way it last walked.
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


std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> CreateGameScene(
    Engine& engine,
    std::shared_ptr<ECSEngine::SceneView<COMPONENTS>> mainMenuScene) {
    auto scene = engine.MakeScene();
    auto& em = scene->GetEntityManager();

    // the outside scenery is drawn behind the store
    ECSEngine::SpriteID windowPicture =
        RegisterTextureOnce(engine, 
            gResourcePath + "Window.png",
            ECSEngine::Rect{{0, 0}, 2048, 256});

    ECSEngine::EntityID windowBackground =
        em.CreateEntity("window background");

    em.AddComponent(windowBackground, ECSEngine::LocationComponent{{0, 0}});

    ECSEngine::SpriteComponent windowSprite(
        windowPicture,
        ECSEngine::Rect{{0, 0}, 2048, 256},
        true,
        0);

    windowSprite.parallaxFactor = 0.2f;

    em.AddComponent(windowBackground, windowSprite);

    scene->GetShaderManager().RegisterShader(gResourcePath + "angry.frag", "angry");
    scene->GetShaderManager().RegisterShader(gResourcePath + "outline.frag", "outline");
    // The outline shader looks one atlas pixel away. The atlas never changes size, so set it once.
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

    // Furniture goes on layer 10: above the background (0) and below the player (20), so for now
    // the player is always drawn on top of it.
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
    // facing down), drawn at its own 80 x 112 so the pixels stay sharp. It starts just inside
    // the entrance door, in its left half so the whole player is visible without a camera.
    // Location is the top-left corner, in world pixels. Layer 20 puts it above the background
    // (layer 0). MovementComponent holds its velocity and InputComponent makes it listen to the
    // keyboard.
    ECSEngine::EntityID player = em.CreateEntity("player");
    em.AddComponent(player, ECSEngine::LocationComponent{{940, 256}});
    em.AddComponent(player, ECSEngine::MovementComponent{{0, 0}});
    // The monkey's 3 walking pictures for each of the 8 directions (see FacingComponent for the
    // order). Spots 0-3 start at column 1 of the sheet (x = 0), spots 4-7 at column 4 (x = 240);
    // the 3 pictures sit side by side, 80 apart. Each spot moves one 112-tall row down, starting
    // again at the top after 4.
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
    em.AddComponent(player, ECSEngine::InputComponent(player));
    // The player's box covers only the monkey's feet (the bottom 28 px of the 80 x 112 picture,
    // centred), because in a top-down view the head may overlap the shelf behind. 44 wide fits
    // the 64-wide aisles with room to spare. It isn't static, so it can be pushed.
    ECSEngine::CollisionComponent playerBox;
    playerBox.collisionBox = ECSEngine::Rect{{-22, 24}, 44, 28};
    em.AddComponent(player, playerBox);
    em.AddComponent(player, BananaBagComponent{});  // starts empty
    em.AddComponent(player, RunComponent{});        // score 0, 5:00 left

    // The 4 people looks: red, yellow and purple hair (shoppers) and blue hair (employees), whose
    // blocks start at these x values in characters.png. They are cut once here so the sprite
    // sheet is finished before the game starts. Each look holds 3 walking pictures, 80 apart, for
    // each of its 4 rows (down, left, right, up), which are FacingComponent's spots 0-3. People
    // have no diagonal pictures and never walk diagonally, so spots 4-7 just reuse left (up-left,
    // down-left) and right.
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
        personLooks[look].pictures[4] = personLooks[look].pictures[1];  // up-left: left
        personLooks[look].pictures[5] = personLooks[look].pictures[2];  // up-right: right
        personLooks[look].pictures[6] = personLooks[look].pictures[1];  // down-left: left
        personLooks[look].pictures[7] = personLooks[look].pictures[2];  // down-right: right
    }
    std::array<ECSEngine::FacingComponent, 3> shopperLooks{personLooks[0], personLooks[1],
                                                           personLooks[2]};
    const ECSEngine::FacingComponent& employeeLook = personLooks[3];

    // The 4 employees, already in the store, one per quarter: top-left, top-right, bottom-left,
    // bottom-right, as (column, row) squares. Their feet go in the middle of the square, so the
    // location (the middle of the picture) is kFeetBelow higher. Like shoppers they have no
    // CollisionComponent and wander random routes; their facing starts down, standing.
    const int employeeSquares[4][2] = {{5, 6}, {24, 9}, {8, 20}, {24, 22}};
    for (const auto& square : employeeSquares) {
        int position = square[1] * grid.cols + square[0];
        ECSEngine::EntityID employee = em.CreateEntity("employee");
        em.AddComponent(employee, ECSEngine::LocationComponent{
                                      {grid.MiddleX(position), grid.MiddleY(position) - kFeetBelow}});
        em.AddComponent(employee, ECSEngine::MovementComponent{{0, 0}});
        em.AddComponent(employee, ECSEngine::SpriteComponent(employeeLook.pictures[0][1],
                                                             ECSEngine::Rect{{-40, -56}, 80, 112},
                                                             true, 10));
        em.AddComponent(employee, employeeLook);
        WalkerComponent walker;
        walker.speed = kEmployeeSpeed;
        em.AddComponent(employee, walker);
        em.AddComponent(employee, EmployeeComponent{});
    }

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


    // HUD pictures: an empty banana slot (a faint grey banana, same size as banana.png) and the
    // dark box drawn behind the HUD, sized for 3 slots.
    ECSEngine::SpriteID ghostPicture = RegisterTextureOnce(engine, 
        gResourcePath + "banana-ghost.png", ECSEngine::Rect{{0, 0}, 48, 48});
    ECSEngine::SpriteID panelPicture = RegisterTextureOnce(engine, 
        gResourcePath + "hud-panel.png", ECSEngine::Rect{{0, 0}, 136, 100});
    // banana.png again, under its own ID: GrabSystem treats any bananaPictures ID as a
    // banana to grab, so the HUD's full slots must use a different ID. The HUD needs no outline,
    // so it takes only the 48 x 48 banana inside the border.
    ECSEngine::SpriteID hudBananaPicture = RegisterTextureOnce(engine, 
        gResourcePath + "banana.png", ECSEngine::Rect{{2, 2}, 48, 48});
    ECSEngine::SpriteID thrownBananaPicture = RegisterTextureOnce(engine, 
        gResourcePath + "banana.png", ECSEngine::Rect{{2, 2}, 48, 48});
    // A full heart (a life left) and an empty heart (a life lost), 32 x 32 each, for the HUD.
    ECSEngine::SpriteID heartPicture = RegisterTextureOnce(engine,
        gResourcePath + "heart.png", ECSEngine::Rect{{0, 0}, 32, 32});
    ECSEngine::SpriteID emptyHeartPicture = RegisterTextureOnce(engine,
        gResourcePath + "heart-empty.png", ECSEngine::Rect{{0, 0}, 32, 32});
    // The star particle that bursts out of a shopper hit by a banana.
    ECSEngine::SpriteID starPicture = RegisterTextureOnce(engine,
        gResourcePath + "star.png", ECSEngine::Rect{{0, 0}, 16, 16});

    // The HUD panel: stuck to the screen (worldSpace false) with its top-left corner at window
    // pixel (8, 6). Layer 250 draws it above the whole store; the banana slots go on 251, above it.
    ECSEngine::EntityID hudPanel = em.CreateEntity("hud panel");
    em.AddComponent(hudPanel, ECSEngine::LocationComponent{{8, 6}});
    em.AddComponent(hudPanel, ECSEngine::SpriteComponent(
                                  panelPicture, ECSEngine::Rect{{0, 0}, 136, 100}, false, 250));
    // One slot per banana the player can carry, all starting empty (ghost). The HudSystem will
    // swap each slot's picture, so the slot IDs are kept in hudSlots.
    std::vector<ECSEngine::EntityID> hudSlots;
    for (int i = 0; i < kMaxBananas; i++) {
        ECSEngine::EntityID slot = em.CreateEntity("hud slot");
        em.AddComponent(slot,
                        ECSEngine::LocationComponent{{static_cast<float>(16 + 40 * i), 60.0f}});
        em.AddComponent(slot, ECSEngine::SpriteComponent(
                                  ghostPicture, ECSEngine::Rect{{0, 0}, 32, 32}, false, 251));
        hudSlots.push_back(slot);
    }
    // One heart per life on the panel's top row (y = 16), 40 px apart like the banana slots, all
    // starting full. The HudSystem swaps each to empty as lives are lost, so the IDs are kept.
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
    // (4 cells) on row 2. The HudSystem swaps their pictures every frame.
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

    // Order matters: the keys are read, turned into a velocity, the boxes are remembered, the
    // velocity moves the player, the player is pushed out of anything it moved into, and last
    // SpriteSystem draws everything. No camera yet: the window shows the world from (0, 0) to
    // (1024, 768).
    auto& systems = scene->GetSystemManager();

    systems.AddSystem(std::make_unique<ECSEngine::KeyboardSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<TopDownInputSystem<COMPONENTS>>());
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
    // Shoppers come in at the door (layer 10, like the player). They get no CollisionComponent:
    // they only walk routes over open squares, so they never need pushing out of a shelf.
    systems.AddSystem(std::make_unique<ShopperSpawnSystem<COMPONENTS>>(shopperLooks, 10));
    // Counts stuns down; before WalkSystem, so a walker moves on the frame its stun ends.
    systems.AddSystem(std::make_unique<ECSEngine::StunSystem<COMPONENTS>>());
    // Sets every walker's velocity (shoppers and employees), so it runs before MovementSystem.
    systems.AddSystem(std::make_unique<WalkSystem<COMPONENTS>>(grid));
    systems.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    systems.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());

    // update thrown bananas (spin them and remove them after their lifetime)
    systems.AddSystem(std::make_unique<BananaProjectileSystem<COMPONENTS>>(starPicture));
    // Removes particles whose time is up.
    systems.AddSystem(std::make_unique<ECSEngine::ParticleSystem<COMPONENTS>>());
    // Counts angry shoppers down and takes the red off when the 5 s are up.
    systems.AddSystem(std::make_unique<AngrySystem<COMPONENTS>>());

    // update camera after player movement and collision
    systems.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());

    // draw world sprites, foreground overlay, then hud
    systems.AddSystem(
        std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>()
    );

    // let the game scene know which main menu to return to
    systems.AddSystem(
        std::make_unique<GamePauseSystem<COMPONENTS>>(engine, mainMenuScene));

    return scene;
}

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
