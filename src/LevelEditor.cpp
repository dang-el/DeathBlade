#include "LevelEditor.h"
#include "Scene_Menu.h"
#include "Physics.h"
#include "Assets.h"
#include "GameEngine.h"
#include "Components.h"


#include "imgui/imgui.h"
#include "imgui/imgui-SFML.h"

#include<SFML/OpenGL.hpp>


using namespace std;
using json = nlohmann::json;

LevelEditor::LevelEditor(GameEngine* gameEngine, const string& levelPath)
	:Scene(gameEngine), levelPath(levelPath)
{
	srand(time(0));
	this->game = gameEngine;
	init(levelPath);
	this->cameraPos.x = game->getWindow().getSize().x/2;
	this->cameraPos.y = game->getWindow().getSize().y/2;
}

void LevelEditor::init(const string& levelPath)
{
    
	this->readJSONLevelFile(levelPath);

	gridText.setCharacterSize(12);
	gridText.setFont(game->getAssets().getFont("Techfont"));
	game->getWindow().setTitle(levelPath);
	//keyboard
	registerAction(sf::Keyboard::W, "UP");
    registerAction(sf::Keyboard::A, "LEFT");
    registerAction(sf::Keyboard::S, "DOWN");
	registerAction(sf::Keyboard::D, "RIGHT");
	//mouse
	registerAction(100, "LEFT_CLICK");
    registerAction(sf::Keyboard::B, "BREAK");
    registerAction(sf::Keyboard::R, "REMOVE DRAGGED");
	registerAction(sf::Keyboard::I, "INSPECT");
	//game
	registerAction(sf::Keyboard::P, "PAUSE");
	registerAction(sf::Keyboard::Escape, "QUIT");
	registerAction(sf::Keyboard::Y, "TOGGLE_FOLLOW");
	registerAction(sf::Keyboard::T, "TOGGLE_TEXTURE");
	registerAction(sf::Keyboard::C, "TOGGLE_COLLISION");
	registerAction(sf::Keyboard::G, "TOGGLE_GRID");	
	std::cout << "Registered actions:\n";
	for (auto& [key, name] : getActionMap())
	{
		std::cout << "Key " << static_cast<int>(key) << " -> " << name << std::endl;
	}

	patrolDotRenderTex.create(32, 32);
	patrolDotRenderTex.clear(sf::Color::Transparent);

	sf::CircleShape circle(16); // radius
	circle.setFillColor(sf::Color::Black);
	circle.setPosition(0, 0);

	patrolDotRenderTex.draw(circle);
	patrolDotRenderTex.display();

	patrolDotTexture = patrolDotRenderTex.getTexture();

	
	if (!bg1.loadFromFile("textures/Wasteland1.png")) {
		std::cerr << "Failed to load bg1\n";
	}
	bg2.loadFromFile("textures/Wasteland2.png");
	bg3.loadFromFile("textures/Wasteland3.png");
	bg4.loadFromFile("textures/Wasteland4.png");
	bg5.loadFromFile("textures/Wasteland5.png");

	m_parallaxLayers.push_back({ sf::Sprite(bg1), 0.05f }); 
	m_parallaxLayers.push_back({ sf::Sprite(bg2), 0.1f  }); 
	m_parallaxLayers.push_back({ sf::Sprite(bg3), 0.2f  }); 
	m_parallaxLayers.push_back({ sf::Sprite(bg4), 0.4f  }); 
	m_parallaxLayers.push_back({ sf::Sprite(bg5), 0.75f }); 
}

void LevelEditor::update()
{
	entityManager.update();

	if(!paused){
		
	}
	sCamera();
	sDragAndDrop();
	sGUI();
	sRender();
	currentFrame++;


}
void LevelEditor::writeOutputFile(){
	int count = 0;
	json j;
	j["entities"] = json::array();
	for (auto& e : entityManager.getEntities())
	{
		j["entities"][count] = { { "id",e->id() }, {"tag", e->tag()} };
		j["entities"][count]["components"] = json::array();
		CTransform transform = e->get<CTransform>();
		j["entities"][count]["components"].push_back({ {"type",
		"CTransform"}, {"x", transform.pos.x}, {"y", transform.pos.y}, {"scaleX",
		transform.scale.x}, {"scaleY", transform.scale.y}, {"exists", true} });
		CAnimation animation = e->get<CAnimation>();
		j["entities"][count]["components"].push_back({ {"type",
		"CAnimation"}, {"name", animation.animation.getName()}, {"exists", true} });
		
		if (e->has<CBoundingBox>())
		{
			CBoundingBox box = e->get<CBoundingBox>();
			j["entities"][count]["components"].push_back({ {"exists",
			true}, { "type", "CBoundingBox" }, {"x", box.size.x}, {"y", box.size.y},
			{"move", box.blockMove}, {"vision", box.blockVision} });
		}
		else
		{
			j["entities"][count]["components"].push_back({ {"exists",
			false}, { "type", "CBoundingBox" } });
		}
		if (e->has<CHealth>())
		{
			CHealth health = e->get<CHealth>();
			j["entities"][count]["components"].push_back({ {"exists",
			true}, {"type", "CHealth"}, {"max", health.max}, {"current", health.current} });
		}
		else
		{
			j["entities"][count]["components"].push_back({ {"exists",
			false}, { "type", "CHealth" } });
		}
		if (e->has<CDamage>())
		{
			CDamage damage = e->get<CDamage>();
			j["entities"][count]["components"].push_back({ {"exists",
			true}, {"type", "CDamage"}, {"damage", damage.damage} });
		}
		else
		{
			j["entities"][count]["components"].push_back({ {"exists",
			false}, { "type", "CDamage" } });
		}
		if (e->has<CInput>())
		{
			CInput input = e->get<CInput>();
			j["entities"][count]["components"].push_back({ {"exists",
			true}, {"type", "CInput"}, {"speed", input.speed} });
		}
		else
		{
			j["entities"][count]["components"].push_back({ {"exists",
			false}, { "type", "CInput" } });
		}
		if(e->has<CGravity>()){
			CGravity gravity = e->get<CGravity>();
			j["entities"][count]["components"].push_back({{"exists", true}, 
			{"type", "CGravity"}, {"gravity", gravity.gravity}});
		}
		else
		{
			j["entities"][count]["components"].push_back({ {"exists",
			false}, { "type", "CGravity" } });
		}
		if(e->has<CState>()){
			CState state = e->get<CState>();
			j["entities"][count]["components"].push_back({{"exists", true}, 
			{"type", "CState"}, {"state", state.state}});
		}
		else{
			j["entities"][count]["components"].push_back({ {"exists",
			false}, { "type", "CState" } });
		}
        if(e->has<CDraggable>()){
			CDraggable drag = e->get<CDraggable>();
			j["entities"][count]["components"].push_back({{"exists", true}, 
			{"type", "CDraggable"}, {"dragging", false}});
		}
		else{
			j["entities"][count]["components"].push_back({ {"exists",
			false}, { "type", "CDraggable" }, {"dragging", false} });
		}
		if(e->has<CPatrol>()){
			CPatrol patrol = e->get<CPatrol>();
			json posArray = json::array();

			for (const auto& pos : patrol.positions) {
				posArray.push_back({ {"x", pos.x}, {"y", pos.y} });
			}

			j["entities"][count]["components"].push_back({
				{"exists", true},
				{"type", "CPatrol"},
				{"positions", posArray},
				{"speed", patrol.speed}
			});
		}
		else {
			j["entities"][count]["components"].push_back({
				{"exists", false},
				{"type", "CPatrol"}
			});
		}
		if(e->has<CStatusEffect>()){
			j["entities"][count]["components"].push_back({
				{"exists", true},
				{"type", "CStatusEffect"},
				{"effect", e->get<CStatusEffect>().effect}
			});
		}
		else{
			j["entities"][count]["components"].push_back({
				{"exists", false},
				{"type", "CStatusEffect"}
			});
		}
		
		count++;
	}
	ofstream fout;
	fout.open(levelPath);
	fout << j.dump(4);
	fout.close();
	cout << "Output JSON" << endl;

}
void LevelEditor::readJSONLevelFile(string fileName){
	entityManager = EntityManager();
	ifstream fin;
	fin.open(fileName);
	json j;
	fin >> j;
	for (int i = 0; i < j["entities"].size(); i++)
	{


		Entity* e = entityManager.addEntity(j["entities"][i]["tag"]);
		string animationName = j["entities"][i]["components"][1]["name"];
		e->add<CAnimation>(game->getAssets().getAnimation(animationName),
		true);
		if(j["entities"][i]["components"][0]["exists"]){
			e->add<CTransform>(j["entities"][i]["components"][0]["x"],
			j["entities"][i]["components"][0]["y"], j["entities"][i]["components"][0]
			["scaleX"], j["entities"][i]["components"][0]["scaleY"]);
		}
		if (j["entities"][i]["components"][2]["exists"])
		{
			e->add<CBoundingBox>(Vec2f(j["entities"][i]["components"][2]
			["x"], j["entities"][i]["components"][2]["y"]), j["entities"][i]["components"]
			[2]["move"], j["entities"][i]["components"][2]["vision"]);
		}
		if (j["entities"][i]["components"][3]["exists"])
		{
			e->add<CHealth>(j["entities"][i]["components"][3]["max"],
			j["entities"][i]["components"][3]["current"]);
		}
		if (j["entities"][i]["components"][4]["exists"])
		{
			e->add<CDamage>(j["entities"][i]["components"][4]["damage"]);
		}
		if (j["entities"][i]["components"][5]["exists"])
		{
			e->add<CInput>(j["entities"][i]["components"][5]["speed"]);
		}
		if (j["entities"][i]["components"][6]["exists"])
		{
			e->add<CGravity>(j["entities"][i]["components"][6]["gravity"]);
		}
		if(j["entities"][i]["components"][7]["exists"]){
			
			e->add<CState>(j["entities"][i]["components"][7]["state"]);
		}
		if(j["entities"][i]["components"][8]["exists"]){
			
			e->add<CDraggable>(j["entities"][i]["components"][8]["dragging"]);
		}
		if(j["entities"][i]["components"][9]["exists"]){
			vector<Vec2f> positions;
			for (const auto& item : j["entities"][i]["components"][9]["positions"]) {
				Vec2f pos;
				pos.x = item.at("x").get<float>();
				pos.y = item.at("y").get<float>();
				positions.push_back(pos);
			}
			e->add<CPatrol>(positions, j["entities"][i]["components"][9]["speed"]);
		}
		if(j["entities"][i]["components"][10]["exists"]){
			e->add<CStatusEffect>(j["entities"][i]["components"][10]["effect"]);
		}



		if (e->tag() == "player") e->add<CState>();
	}
}

json LevelEditor::positionsToJSON(vector<Vec2f> positions){
	json j = json::array();
    for (const auto& pos : positions) {
        j.push_back({ {"x", pos.x}, {"y", pos.y} });
    }
    return j;
}
vector<Vec2f> LevelEditor::jsonToPositions(json j){
	vector<Vec2f> positions;
    for (const auto& item : j) {
        Vec2f pos;
        pos.x = item.at("x").get<float>();
        pos.y = item.at("y").get<float>();
        positions.push_back(pos);
    }
    return positions;
}
void LevelEditor::sDoAction(const Action& action)
{
	if (action.getType() == "START")
	{
		if (action.getName() == "TOGGLE_TEXTURE") { drawTextures = !drawTextures; }
		else if (action.getName() == "TOGGLE_COLLISION") { drawCollision = !drawCollision; }
		else if (action.getName() == "TOGGLE_GRID") { drawGrid = !drawGrid; }
		else if (action.getName() == "PAUSE") { setPaused(!paused); }
		else if (action.getName() == "QUIT") { onEnd(); }
		else if(action.getName() == "LEFT_CLICK"){
			this->mouseDown = true;
			this->clickPosition = action.getPosition();
		}
        else if(action.getName() == "BREAK"){
            this->isBreaking = true;
			//check to see if the cursor is inside of an element
			sf::Vector2i mouseScreenPos = sf::Mouse::getPosition(this->game->getWindow());
			Vec2f worldMousePos = this->game->getWindow().mapPixelToCoords(mouseScreenPos);
			for(auto e : entityManager.getEntities()){
				if(Physics::IsInside(Vec2f(worldMousePos.x, worldMousePos.y), e)) {
					e->destroy();
					if (e == this->currentlyInspecting){
						this->currentlyInspecting = nullptr;	
					}
					else if (e == this->currentlyDragging){
						this->currentlyDragging == nullptr;
					}
					break; 
				}
			}
        }
        else if(action.getName() == "REMOVE DRAGGED"){
            if(this->currentlyDragging != nullptr){
                this->currentlyDragging->destroy();
				if(this->currentlyDragging == this->currentlyInspecting) this->currentlyInspecting = nullptr;
            }
        }
		else if(action.getName() == "INSPECT"){
			Vec2i mpos = sf::Mouse::getPosition(game->getWindow());
			if(this->showInspector){
				//check to see if the cursor is inside of an element
				for(auto e : entityManager.getEntities()){
					if(!e->has<CBoundingBox>()) continue;
					sf::Vector2i mouseScreenPos = sf::Mouse::getPosition(this->game->getWindow());
					Vec2f worldMousePos = this->game->getWindow().mapPixelToCoords(mouseScreenPos);
					if(Physics::IsInside(Vec2f(worldMousePos.x, worldMousePos.y), e)) { this->currentlyInspecting = e; break; }
				}
			}
		}
		else if(action.getName() == "UP") cameraPos.y -= cameraSpeed;
		else if(action.getName() == "LEFT")cameraPos.x -= cameraSpeed;
		else if(action.getName() == "DOWN") cameraPos.y += cameraSpeed;
		else if(action.getName() == "RIGHT") cameraPos.x += cameraSpeed;
	}
	else if (action.getType() == "END")
	{
		if(action.getName() == "LEFT_CLICK") this->mouseDown = false;
		else if(action.getName() == "BREAK") this->isBreaking = false;
	}
}
void LevelEditor::sCamera()
{
	sf::View view = game->getWindow().getView();
	Vec2f pos = this->cameraPos;
	if (follow)
	{
    	view.setCenter(pos);
	}
	else
	{
		const sf::Vector2u winSize = game->getWindow().getSize();
		const float roomWidth = winSize.x;
		const float roomHeight = winSize.y;

		int roomX = static_cast<int>(std::floor(pos.x / roomWidth));
		int roomY = static_cast<int>(std::floor(pos.y / roomHeight));

		float viewCenterX = roomX * roomWidth + roomWidth / 2.0f;
		float viewCenterY = roomY * roomHeight + roomHeight / 2.0f;

		view.setCenter(Vec2f(viewCenterX, viewCenterY));
	}
	game->getWindow().setView(view);
}



void LevelEditor::renderParallax()
{
    sf::View view = game->getWindow().getView();
    float windowWidth  = static_cast<float>(game->getWindow().getSize().x);
    float windowHeight = static_cast<float>(game->getWindow().getSize().y);

    for (auto& layer : m_parallaxLayers)
    {
        const sf::Texture* texPtr = layer.sprite.getTexture();
        if (!texPtr) continue;

        sf::Texture* texture = const_cast<sf::Texture*>(texPtr);

        // Make sure texture repeats (do this once, not every frame!)
        texture->setRepeated(true);

        // Make the background tall enough to cover the entire vertical screen at all times
        float scaleY = windowHeight / texture->getSize().y + 0.1f;  // +0.1f to avoid any edge gaps
        float scaleX = scaleY;  // keep aspect ratio, or adjust if you want
        layer.sprite.setScale(scaleX, scaleY);

        // Horizontal parallax only
        float parallaxOffset = player()->get<CTransform>().pos.x * layer.speed;

        int textureX = static_cast<int>(parallaxOffset) % texture->getSize().x;
        if (textureX < 0) textureX += texture->getSize().x;

        // Draw enough to cover the screen horizontally (3× width is safe)
        int drawWidth = static_cast<int>(windowWidth * 3.0f);

        layer.sprite.setTextureRect(sf::IntRect(textureX, 0, drawWidth, texture->getSize().y));

        // Center horizontally, but align to TOP of screen (not Y=0 which drifts with camera)
        layer.sprite.setPosition(view.getCenter().x - windowWidth / 2.0f, 
                                 view.getCenter().y - windowHeight / 2.0f);

        game->getWindow().draw(layer.sprite);
    }
}

void LevelEditor::sRender()
{

	game->getWindow().clear(sf::Color(110, 115, 120));
    
    sf::RectangleShape tick({ 1.0f, 6.0f });
    tick.setFillColor(sf::Color::Black);
    
	renderParallax();
	
	//draw all Entity textures and animations
	if (drawTextures)
	{
		for (auto e : entityManager.getEntities())
		{
			auto& transform = e->get<CTransform>();
			sf::Color c = sf::Color::White;

			if (e->has<CInvincibility>())
			{
				c = sf::Color(255, 255, 255, 128);
			}

			if (e->has<CAnimation>())
			{
				auto& animation = e->get<CAnimation>().animation;
				animation.getSprite().setRotation(transform.angle);
				animation.getSprite().setPosition(Vec2f(transform.pos.x, transform.pos.y));
				animation.getSprite().setScale(Vec2f(transform.scale.x, transform.scale.y));
				animation.getSprite().setColor(c);
				game->getWindow().draw(animation.getSprite());
			}
		}

		for (auto e : entityManager.getEntities())
		{
			auto& transform = e->get<CTransform>();

			if (e->has<CHealth>())
			{
				auto& h = e->get<CHealth>();
				Vec2f size(64, 6);
				sf::RectangleShape rect({ size.x, size.y });
				rect.setPosition(transform.pos.x - 32, transform.pos.y - 48);
				rect.setFillColor(sf::Color(96, 96, 96));
				rect.setOutlineColor(sf::Color::Black);
				rect.setOutlineThickness(2);
				game->getWindow().draw(rect);

				float ratio = (float)(h.current) / h.max;

				size.x *= ratio;
				rect.setSize({ size.x, size.y });
				rect.setFillColor(sf::Color(255, 0, 0));
				rect.setOutlineThickness(0);
				game->getWindow().draw(rect);

				for (int i = 0; i < h.max; i++)
				{
					tick.setPosition(rect.getPosition() + sf::Vector2f(i * 64 * 1 / h.max, 0));
					game->getWindow().draw(tick);
				}
			}
		}

	}

	//draw the grid so that you can easily debug
	if (drawGrid)
	{
		float leftX = game->getWindow().getView().getCenter().x - width() / 2;
		float rightX = leftX + width() + gridSize.x;
		float topY = game->getWindow().getView().getCenter().y - height() / 2;
		float bottomY = topY + height() + gridSize.y;
		float nextGridX = leftX - ((int)leftX % (int)gridSize.x);
		float nextGridY = topY - ((int)topY % (int)gridSize.y);

		for (float x = nextGridX; x < rightX; x += gridSize.x)
		{
			drawLine(Vec2f(x, topY), Vec2f(x, bottomY));
		}

		for (float y = nextGridY; y < bottomY; y += gridSize.y)
		{
			drawLine(Vec2f(leftX, y), Vec2f(rightX, y));
			for (float x = nextGridX; x < rightX; x += gridSize.x)
			{
				string xCell = to_string((int)x / (int)gridSize.x);
				string yCell = to_string((int)y / (int)gridSize.y);
				gridText.setString("(" + xCell + "," + yCell + ")");
				gridText.setPosition(x + 3, y + 2);
				game->getWindow().draw(gridText);
			}
		}

	}

	//draw all Entity collision bounding boxes with a rectangleshape
	if (drawCollision)
	{
		sf::CircleShape dot(4);
		dot.setFillColor(sf::Color::Black);
		for (auto e : entityManager.getEntities())
		{
			if (e->has<CBoundingBox>())
			{
				auto& box = e->get<CBoundingBox>();
				auto& transform = e->get<CTransform>();
				sf::RectangleShape rect;
				rect.setSize(sf::Vector2f(box.size.x - 1, box.size.y - 1));
				rect.setOrigin(sf::Vector2f(box.halfSize.x, box.halfSize.y));
				rect.setPosition(transform.pos.x, transform.pos.y);
				rect.setFillColor(sf::Color(0, 0, 0, 0));

				if (box.blockMove && box.blockVision) { rect.setOutlineColor(sf::Color::Black); }
				if (box.blockMove && !box.blockVision) { rect.setOutlineColor(sf::Color::Blue); }
				if (!box.blockMove && box.blockVision) { rect.setOutlineColor(sf::Color::Red); }
				if (!box.blockMove && !box.blockVision) { rect.setOutlineColor(sf::Color::White); }
				rect.setOutlineThickness(1);
				game->getWindow().draw(rect);
			}

			if (e->has<CPatrol>())
			{
				auto& patrol = e->get<CPatrol>().positions;
				for (size_t p = 0; p < patrol.size(); p++)
				{
					dot.setPosition(patrol[p].x, patrol[p].y);
					game->getWindow().draw(dot);
				}
			}

			if (e->has<CChasePlayer>())
			{
				sf::VertexArray lines(sf::LinesStrip, 2);
				lines[0].position.x = e->get<CTransform>().pos.x;
				lines[0].position.y = e->get<CTransform>().pos.y;
				lines[0].color = sf::Color::Black;
				lines[1].position.x = player()->get<CTransform>().pos.x;
				lines[1].position.y = player()->get<CTransform>().pos.y;
				lines[1].color = sf::Color::Black;
				game->getWindow().draw(lines);
				dot.setPosition(e->get<CChasePlayer>().home.x, e->get<CChasePlayer>().home.y);
				game->getWindow().draw(dot);
			}
			if (isDraggingDot) {
				game->getWindow().draw(draggedDotShape);
			}
		}
	}
	ImGui::SFML::Render(game->getWindow());
	game->getWindow().display();
}
void LevelEditor::onEnd(){
    writeOutputFile();
	game->changeScene("MENU", new Scene_Menu(game));
}
void LevelEditor::sDragAndDrop(){
	if (isDraggingDot) {
		sf::Vector2i mouseScreen = sf::Mouse::getPosition(game->getWindow());
		Vec2f worldMouse = game->getWindow().mapPixelToCoords(mouseScreen);

		float snappedX = std::floor(worldMouse.x / (gridSize.x / 2)) * (gridSize.x / 2);
		float snappedY = std::floor(worldMouse.y / (gridSize.y / 2)) * (gridSize.y / 2);
		draggedDotShape.setPosition(snappedX, snappedY);

		if (mouseDown) {
			// Save the point and clear
			this->currentlyInspecting->get<CPatrol>().positions.push_back(Vec2f(snappedX, snappedY));
			isDraggingDot = false;
			mouseDown = false;
		}
		return;
	}

	EntityVec entities = entityManager.getEntities();
	if (this->mouseDown || this->isBreaking) {
		

		for (auto entity : entities) {
			if (!entity->has<CBoundingBox>() || !entity->has<CDraggable>()) continue;
			sf::Vector2i mouseScreenPos = sf::Mouse::getPosition(this->game->getWindow());
			Vec2f worldMousePos = this->game->getWindow().mapPixelToCoords(mouseScreenPos);
			if (Physics::IsInside(Vec2f(worldMousePos.x, worldMousePos.y), entity)) {
				if(this->isBreaking){
					entity->destroy();
					if(entity == this->currentlyDragging){
						this->currentlyDragging = nullptr;
					}
					else if(entity == this->currentlyInspecting) {
						this->currentlyInspecting = nullptr;
					}
					break;
				}

				CDraggable& drag = entity->get<CDraggable>();
				drag.dragging = !drag.dragging;
				this->isThereDraggable = drag.dragging;
                if(!drag.dragging){
                    //if we just placed down the dragged entity
                    this->lastDropped = entity;
					this->currentlyInspecting = entity;
                    //spawn a new entity on the cursor
                    if(isTile(entity->get<CAnimation>().animation.getName())){
                        auto e = entityManager.addEntity("tile");
                        e->add<CTransform>(Vec2f(worldMousePos.x, worldMousePos.y)); // or use mouse pos
                        e->add<CBoundingBox>(entity->get<CAnimation>().animation.getSize());
                        e->add<CAnimation>(entity->get<CAnimation>().animation, true); // loop = true
                        e->add<CDraggable>(true);
                        this->currentlyDragging = e;
                    }
                    
                }
				break; // only grab one entity per click
			}
		}
		this->mouseDown = false; // prevent re-toggling until next click
	}

	for(auto entity : entities){
		if(entity->has<CDraggable>() && entity->get<CDraggable>().dragging == true){
            this->currentlyDragging = entity;
			sf::Vector2i mouseScreenPos = sf::Mouse::getPosition(game->getWindow());
			Vec2f worldMousePos = game->getWindow().mapPixelToCoords(mouseScreenPos);
			Vec2f& pos = entity->get<CTransform>().pos;
			float snappedX = std::floor(worldMousePos.x / (gridSize.x / 2)) * (gridSize.x / 2);
			float snappedY = std::floor(worldMousePos.y / (gridSize.y / 2)) * (gridSize.y / 2);
			pos.x = snappedX;
			pos.y = snappedY;
		}
	}
}
bool LevelEditor::isNPC(string name){
	
	return (name == "IdleBombBat");
}
bool LevelEditor::isPlayer(string name){
	return (name == "Idle");
}

void LevelEditor::sGUI()
{
	//Not required but may help with debugging
	ImGui::Begin("Scene Properties");

	if (ImGui::BeginTabBar("MyTabBar"))
	{
		if (ImGui::BeginTabItem("Debug"))
		{
			ImGui::Checkbox("Draw Grid", &drawGrid);
			ImGui::Checkbox("Draw Textures", &drawTextures);
			ImGui::Checkbox("Draw Debug", &drawCollision);
			ImGui::Checkbox("Follow Cam", &follow);
			ImGui::Checkbox("Inspector Mode", &this->showInspector);
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Assets"))
		{
			if (ImGui::CollapsingHeader("Animations", ImGuiTreeNodeFlags_None))
			{
				ImGui::Indent();
				int count = 0;
				for (auto it = game->getAssets().getAnimationMap().begin(); it != game->getAssets().getAnimationMap().end(); ++it)
				{
					count++;
					const std::string& animName = it->first; // <-- animation name
					const Animation& anim = it->second;
					sf::Sprite sprite = ((Animation)it->second).getSprite();
					GLuint textureID = sprite.getTexture()->getNativeHandle();
					ImTextureID imguiTextureID = (void*)(intptr_t)textureID;

					if(ImGui::ImageButton(imguiTextureID, ImVec2(64.0, 64.0), ImVec2(0, 0), ImVec2(1.0 / ((Animation)it->second).getFrameCount(), 1.0))){

						sf::Vector2i mouseScreenPos = sf::Mouse::getPosition(this->game->getWindow());
						Vec2f worldMousePos = this->game->getWindow().mapPixelToCoords(mouseScreenPos);

						Entity* e = nullptr; if(isTile(animName)) e = entityManager.addEntity("tile");	
						else if (isNPC(animName)) e = entityManager.addEntity("NPC");
						else if(isPlayer(animName)) e = entityManager.addEntity("player");
						if(e){
							e->add<CTransform>(Vec2f(worldMousePos.x, worldMousePos.y));
							e->add<CBoundingBox>(anim.getSize());
							e->add<CAnimation>(anim, true); // loop = true
							e->add<CDraggable>(true);

						}
						
					}
					if ((count % 6) != 0 ){ ImGui::SameLine(); }
				}
				ImGui::Unindent();
			}
			ImGui::EndTabItem();
		}

		if (ImGui::BeginTabItem("Entity Manager"))
		{
			ImGui::Text("Do this too");

			ImGui::EndTabItem();
		}

		ImGui::EndTabBar();
	}
	if(this->showInspector){
		inspectorGUI();
	}
	else this->currentlyInspecting = nullptr;
	ImGui::End();
}
void LevelEditor::inspectorGUI() {
    static bool shouldAddCollision = false;
    static bool shouldRemoveCollision = false;

    ImGui::Begin("Inspector");

    if (this->currentlyInspecting != nullptr) {
        Entity* e = this->currentlyInspecting;

        // Display Animation Sprite
        CAnimation cAnimation = e->get<CAnimation>();
        Animation animation = cAnimation.animation;
        sf::Sprite sprite = animation.getSprite();
        GLuint textureID = sprite.getTexture()->getNativeHandle();
        ImTextureID imguiTextureID = (void*)(intptr_t)textureID;
        ImGui::ImageButton(imguiTextureID, ImVec2(64.0f, 64.0f), ImVec2(0, 0), ImVec2(1.0f / animation.getFrameCount(), 1.0f));

        // Transform Component
        if (e->has<CTransform>()) {
            ImGui::Text("Transform");
            CTransform& ct = e->get<CTransform>();
            float pos[2] = { ct.pos.x, ct.pos.y };
            float velo[2] = { ct.velocity.x, ct.velocity.y };
            float scale[2] = { ct.scale.x, ct.scale.y };

            ImGui::InputFloat2("Position", pos);
            ImGui::InputFloat2("Velocity", velo);
            ImGui::InputFloat2("Scale", scale);

            ct.pos = Vec2f(pos[0], pos[1]);
            ct.velocity = Vec2f(velo[0], velo[1]);
            ct.scale = Vec2f(scale[0], scale[1]);
        }
		if(e->has<CBoundingBox>()){
			if(ImGui::Button("-##bb", ImVec2(30, 30))){
				e->remove<CBoundingBox>();
			}
			ImGui::SameLine();
			ImGui::Text("Bounding Box");
			CBoundingBox& bb = e->get<CBoundingBox>();
			ImGui::Checkbox("Block Movement", &bb.blockMove);
			ImGui::SameLine();
			ImGui::Checkbox("Block Vision", &bb.blockVision);
			float floats[2] = { bb.size.x, bb.size.y };
			ImGui::SliderFloat2("Box Size", floats, 0, 100);
			bb.size = Vec2f(floats[0], floats[1]);
			bb.halfSize = bb.size / 2.0f;
		}
		else {
			if(ImGui::Button("+##bb", ImVec2(30, 30))){
				e->add<CBoundingBox>();
			}
			ImGui::SameLine();
			ImGui::Text("Bounding Box");
		}
		
		if(e->has<CCollision>()){
			if(ImGui::Button("-##cc", ImVec2(30, 30))){
				e->remove<CCollision>();
			}
			ImGui::SameLine();
			ImGui::Text("Collision");
		}
		else {
			if(ImGui::Button("+##cc", ImVec2(30, 30))){
				e->add<CCollision>();
			}
			ImGui::SameLine();
			ImGui::Text("Collision");
		}
		//health
		if(e->has<CHealth>()){
			if(ImGui::Button("-##ch", ImVec2(30, 30))){
				e->remove<CHealth>();
			}
			ImGui::SameLine();
			ImGui::Text("Health");
			ImGui::InputInt("Current Health", &e->get<CHealth>().current);
			ImGui::InputInt("Max Health", &e->get<CHealth>().max);
		}
		else {
			if(ImGui::Button("+##ch", ImVec2(30, 30))){
				e->add<CHealth>();
			}
			ImGui::SameLine();
			ImGui::Text("Health");
		}
		//damage
		if(e->has<CDamage>()){
			if(ImGui::Button("-##cd", ImVec2(30, 30))){
				e->remove<CDamage>();
			}
			ImGui::SameLine();
			ImGui::Text("Damage");
			ImGui::InputInt("Damage", &e->get<CDamage>().damage);
		}
		else {
			if(ImGui::Button("+##cd", ImVec2(30, 30))){
				e->add<CDamage>();
			}
			ImGui::SameLine();
			ImGui::Text("Damage");
		}
		//ai
		if(e->has<CPatrol>()){
			if(ImGui::Button("-##patrol", ImVec2(30, 30))){
				e->remove<CPatrol>();
			}
			ImGui::SameLine();
			ImGui::Text("Patrol");

			GLuint texID = patrolDotTexture.getNativeHandle();
			ImTextureID imguiTexID = reinterpret_cast<void*>(static_cast<intptr_t>(texID));
			if (ImGui::ImageButton(imguiTexID, ImVec2(32, 32))) {
				// Handle click (like "start dragging" a patrol point)
				isDraggingDot = true;
				draggedDotShape.setRadius(5); // or whatever size
				draggedDotShape.setFillColor(sf::Color::Black);
				draggedDotShape.setOrigin(5, 5); // center origin

			}
			ImGui::SameLine();
			ImGui::SliderFloat("Patrol Speed:", &this->currentlyInspecting->get<CPatrol>().speed, 0.0f, 20.0f);
		}
		else {
			if(ImGui::Button("+##patrol", ImVec2(30, 30))){
				e->add<CPatrol>();
			}
			ImGui::SameLine();
			ImGui::Text("Patrol");
		}	

		if(e->has<CStatusEffect>()){
			if(ImGui::Button("-##statusEffect", ImVec2(30, 30))){
				e->remove<CStatusEffect>();
			}
			ImGui::SameLine();
			ImGui::Text("Status Effect");
			std::string str = e->get<CStatusEffect>().effect;
			char buffer[128];
			std::strncpy(buffer, str.c_str(), sizeof(buffer));
			buffer[sizeof(buffer) - 1] = '\0'; // null-terminate just in case

			if (ImGui::InputText("Status Effect", buffer, IM_ARRAYSIZE(buffer))) {
				// This block runs only if the text was changed
				e->get<CStatusEffect>().effect = buffer;	
			}
			
		}
		else {
			if(ImGui::Button("+##statusEffect", ImVec2(30, 30))){
				e->add<CStatusEffect>();
			}
			ImGui::SameLine();
			ImGui::Text("Status Effect");
		}	
		
			
		


        

        // TODO: Add other component UIs here, using the same deferred pattern if you modify them

    } else {
        ImGui::Text("No Entity Selected for Inspect");
    }

    ImGui::End();

}

void LevelEditor::drawLine(Vec2f p1, Vec2f p2)
{
	sf::Vertex line[] =
	{
		sf::Vertex(sf::Vector2f(p1.x,p1.y)),
		sf::Vertex(sf::Vector2f(p2.x,p2.y))
	};

	game->getWindow().draw(line, 2, sf::Lines);
}
Entity* LevelEditor::player()
{
	auto& players = entityManager.getEntities("player");

	return players[0];
}
int LevelEditor::width()
{
	return game->getWindow().getSize().x;
}

int LevelEditor::height()
{
	return game->getWindow().getSize().y;
}
bool LevelEditor::isTile(string animName){
    return 
        animName == "BrickWall" ||
        animName == "WoodenFloorVert" || 
        animName == "WoodenFloorHoriz" ||
		animName == "Lava"
    ;
}
Vec2f LevelEditor::getRoom(Vec2f pos, GameEngine* game) {
    int windowWidth = game->getWindow().getSize().x;
    int windowHeight = game->getWindow().getSize().y;

    int roomX = static_cast<int>(std::floor(pos.x / windowWidth));
    int roomY = static_cast<int>(std::floor(pos.y / windowHeight));

    return Vec2f(roomX, roomY);
}