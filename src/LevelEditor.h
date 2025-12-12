#pragma once
#include "Scene.h"
#include "json.hpp"
using json = nlohmann::json;

class LevelEditor : public Scene {
   
public:
    LevelEditor(GameEngine* gameEngine, const string& levelPath);
protected:
void init(const string& levelPath);
	void update();
	Entity* player();
	void sDoAction(const Action& action);
    void sCamera();
	void sGUI();
	void inspectorGUI();
	void sRender();
	void onEnd();
	void sDragAndDrop();
	void writeOutputFile();
	void readJSONLevelFile(string fileName);
    bool isTile(string animName);
	bool isNPC(string);
	bool isPlayer(string);
	vector<Vec2f> jsonToPositions(json);
	json positionsToJSON(vector<Vec2f>);
	Vec2f getRoom(Vec2f pos, GameEngine* game);
	std::tuple<int, int, int, int>getRoomAndTile(Vec2f pos) const;

	int width();
	int height();
	void drawLine(Vec2f p1, Vec2f p2);
	void renderParallax();

	string levelPath;
	bool follow = true;
	bool drawTextures = true;
	bool drawCollision = false;
	bool drawGrid = false;
	
	const Vec2f gridSize = { 64,64 };
	sf::Text gridText;
private: 
    int readConfig(string path);
	bool isThereDraggable = false;
	bool mouseDown = false;
	Vec2i clickPosition;
    Entity* lastDropped = nullptr;
    bool isBreaking = false;
    Entity* currentlyDragging = nullptr;
	bool showInspector = false;
	Entity* currentlyInspecting = nullptr;
	Vec2f cameraPos; 
	float cameraSpeed = 20;
	GameEngine* game;
	struct PlayerConfig{
		
	};
	sf::RenderTexture patrolDotRenderTex;
	sf::Texture patrolDotTexture;
	bool isDraggingDot = false;
	sf::CircleShape draggedDotShape;
	struct ParallaxLayer {
		sf::Sprite sprite;
		float speed;
	};
	std::vector<ParallaxLayer> m_parallaxLayers;
	sf::Texture bg1, bg2, bg3, bg4, bg5;
	
};