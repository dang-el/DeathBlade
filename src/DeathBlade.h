#pragma once
#include "Scene.h"

class DeathBlade : public Scene {
    struct PlayerConfig
	{
		float X, Y, BX, BY, SPEED = 7, HEALTH = 3, IFRAMES = 60, JUMP_SPEED = 45, MAX_FALL_SPEED = 10, GRAVITY = 3;
	};
public:
    DeathBlade(GameEngine* gameEngine, const string& levelPath);
protected:
void init(const string& levelPath);
	void update();
	Entity* player();
	void loadLevel(const string& filename);
	void sDoAction(const Action& action);
	void sAI();
	void sStatus();
	void sCamera();
	void sAnimation();
	void sMovement();

	void movement2();
	void sSwordFollow(); 
	void sCollision();
	void sGUI();
	void sRender();
	void onEnd();
	void sGravity();
	void sDragAndDrop();
	void readJSONLevelFile(string levelFile);
    Vec2f getPosition(int rx, int ry, int tx, int ty) const;
	std::tuple<int, int, int, int>getRoomAndTile(Vec2f pos) const;
	void spawnPlayer();
	void spawnSword(Entity* entity);

	int width();
	int height();
	void drawLine(Vec2f p1, Vec2f p2);
	void checkNPCSwordCollisions();
	void playerCollideWithNPC();
	void rayTraceLighting();
	void renderHUD();
	void renderParallax();
	void parallax();
	void handleStatusEffect(string effect);
	void burnPlayer();
	void damagePlayer(int damage);
	void cleanStatusEffects();
	string levelPath;
	PlayerConfig playerConfig;
	bool follow = false;
	bool drawTextures = true;
	bool drawCollision = false;
	bool drawGrid = false;
	bool isBurning = false;
	bool muteSFX = false;
	float sfxVol = 50.0f;
	int framesBurning = 0;
	const Vec2f gridSize = { 64,64 };
	sf::Text gridText;

private: 
    int readConfig(string path);
	bool isThereDraggable = false;
	bool mouseDown = false;
	Vec2i clickPosition;
	struct ParallaxLayer {
		sf::Sprite sprite;
		float speed;
	};
	std::vector<ParallaxLayer> m_parallaxLayers;
	sf::Texture bg1, bg2, bg3, bg4, bg5;
	bool mute = false;
};