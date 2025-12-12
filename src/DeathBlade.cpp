#include "DeathBlade.h"
#include "Scene_Menu.h"
#include "Physics.h"
#include "Assets.h"
#include "GameEngine.h"
#include "Components.h"
#include "json.hpp"

#include "imgui/imgui.h"
#include "imgui/imgui-SFML.h"

#include<SFML/OpenGL.hpp>


using namespace std;
using json = nlohmann::json;

DeathBlade::DeathBlade(GameEngine* gameEngine, const string& levelPath)
	:Scene(gameEngine), levelPath(levelPath)
{
	srand(time(0));
	init(levelPath);
}

void DeathBlade::init(const string& levelPath)
{
	
	this->readJSONLevelFile(levelPath);

	gridText.setCharacterSize(12);
	gridText.setFont(game->getAssets().getFont("Techfont"));
	game->getWindow().setTitle(levelPath);
	//mouse
	registerAction(sf::Mouse::Left, "LEFT_CLICK");
	//physical
    registerAction(sf::Keyboard::Q, "BLOCK");
	registerAction(sf::Keyboard::E, "ATTACK");
    //movement
	registerAction(sf::Keyboard::Space, "JUMP" );
	registerAction(sf::Keyboard::A, "LEFT");
	registerAction(sf::Keyboard::S, "DOWN");
	registerAction(sf::Keyboard::D, "RIGHT");
	//game
	registerAction(sf::Keyboard::P, "PAUSE");
	registerAction(sf::Keyboard::Escape, "QUIT");
	registerAction(sf::Keyboard::Y, "TOGGLE_FOLLOW");
	registerAction(sf::Keyboard::T, "TOGGLE_TEXTURE");
	registerAction(sf::Keyboard::C, "TOGGLE_COLLISION");
	registerAction(sf::Keyboard::G, "TOGGLE_GRID");	
	auto& music = game->getAssets().getSound("DungeonTheme1");
	music.setLoop(true);
	music.setVolume(50);
	music.play();

	if (music.getStatus() != sf::Sound::Playing) {
		std::cerr << "Sound is not playing!" << std::endl;
	}
	bg1.loadFromFile("textures/Wasteland1.png");
	bg2.loadFromFile("textures/Wasteland2.png");
	bg3.loadFromFile("textures/Wasteland3.png");
	bg4.loadFromFile("textures/Wasteland4.png");
	bg5.loadFromFile("textures/Wasteland5.png");

	m_parallaxLayers.push_back({ sf::Sprite(bg1), 0.05f }); // sky
	m_parallaxLayers.push_back({ sf::Sprite(bg2), 0.1f  }); // far mountains
	m_parallaxLayers.push_back({ sf::Sprite(bg3), 0.2f  }); // mid background
	m_parallaxLayers.push_back({ sf::Sprite(bg4), 0.4f  }); // near background
	m_parallaxLayers.push_back({ sf::Sprite(bg5), 0.75f }); // foreground
}
void DeathBlade::loadLevel(const string& filename)
{
	entityManager = EntityManager();
	readJSONLevelFile(filename);
    //ominous music
	
}
int DeathBlade::readConfig(string path){
	ifstream file(path);
	string line;
	if(!file){
		cerr << "Error opening level file!" << endl;
		onEnd();
	}
	while(getline(file, line)){
		vector<string> words; 
		// read each word from line into the vector to get the sentence
		istringstream ss(line); string word; while(ss >> word) words.push_back(word);
		if(!words.empty()){
			if(words[0] == "Tile"){
				Entity* tile = entityManager.addEntity("tile");
				tile->add<CAnimation>(game->getAssets().getAnimation(words[1]), true);
				tile->add<CTransform>(getPosition(stoi(words[2]),stoi(words[3]),stoi(words[4]),stoi(words[5])));
				tile->add<CBoundingBox>(tile->get<CAnimation>().animation.getSize());
				tile->get<CBoundingBox>().blockMove = stoi(words[6]);
				tile->get<CBoundingBox>().blockVision = stoi(words[7]);
				tile->add<CDraggable>();
				
			}
			
			
		}
		
	}
	return 0;
}
void DeathBlade::readJSONLevelFile(string fileName){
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
Vec2f DeathBlade::getPosition(int rx, int ry, int tx, int ty) const
{	
	const float TILE_SIZE = 64.0f;
	const int ROOM_WIDTH_TILES = static_cast<int>(game->getWindow().getSize().x / TILE_SIZE);
	const int ROOM_HEIGHT_TILES = static_cast<int>(game->getWindow().getSize().y / TILE_SIZE);

    float roomOriginX = rx * ROOM_WIDTH_TILES * TILE_SIZE;
    float roomOriginY = ry * ROOM_HEIGHT_TILES * TILE_SIZE;

    float posX = roomOriginX + tx * TILE_SIZE + TILE_SIZE / 2.0f;
    float posY = roomOriginY + ty * TILE_SIZE + TILE_SIZE / 2.0f;

    return Vec2f(posX, posY);
}
void DeathBlade::update()
{
	entityManager.update();

	if(!paused){
		sGravity();
		sAI();
		sMovement();
		sStatus();
		sCollision();
		sAnimation();
		
	}
	sCamera();
	sDragAndDrop();
	sGUI();
	sRender();
	currentFrame++;


}


void DeathBlade::sDoAction(const Action& action)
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
		else if(action.getName() == "JUMP" ) {
			CInput& input = player()->get<CInput>();
			if(input.canJump) {
				input.jump = true;
				input.canJump = false;
			}
		}
		else if(action.getName() == "LEFT") {
			player()->get<CInput>().left = true;
		}
		else if(action.getName() == "RIGHT") {
			player()->get<CInput>().right = true;
		}
		else if(action.getName() == "ATTACK"){
			CInput& input = player()->get<CInput>();
			if(input.canAttack){
				input.attack = true;
				input.canAttack = false;
			}
		}
		
		
	}
	else if (action.getType() == "END")
	{
		if(action.getName() == "LEFT_CLICK"){
			this->mouseDown = false;
		}
		else if(action.getName() == "JUMP" ) {
			if(player()->get<CTransform>().velocity.y < 0) player()->get<CTransform>().velocity.y = 0;
		}
		else if(action.getName() == "LEFT") {
			player()->get<CInput>().left = false;
		}
		else if(action.getName() == "RIGHT") {
			player()->get<CInput>().right = false;
		}
	}
}
void DeathBlade::spawnSword(Entity* e){
	CState& state = player()->get<CState>();
	CInput& input = player()->get<CInput>();
	CTransform& ct = player()->get<CTransform>();
	player()->add<CAnimation>(game->getAssets().getAnimation("Attack3"), false);
	state.movementBlock = true;
	input.isAttacking = true;
	input.attack = false;
	input.left = false;
	input.right = false;
	ct.velocity.x = 0;
	Entity* sword = entityManager.addEntity("sword");
	if(sword){

	}
	//if left x sclae neg
	CTransform ctr = player()->get<CTransform>();
	if(0 > ctr.scale.x ){
		sword->add<CTransform>(Vec2f(ctr.pos.x - player()->get<CBoundingBox>().size.x, ctr.pos.y));
	}
	else{
		sword->add<CTransform>(Vec2f(ctr.pos.x + player()->get<CBoundingBox>().size.x, ctr.pos.y));
	}
	sword->add<CBoundingBox>(player()->get<CBoundingBox>().size);
	sword->add<CLifespan>(10);
	

}
void DeathBlade::spawnPlayer() {
    Entity* player = entityManager.addEntity("player");

    CTransform transform(Vec2f(100.f, 200.f)); 
    transform.scale = Vec2f(2.f, 2.f);         
    player->add<CTransform>(transform);

    player->add<CAnimation>(game->getAssets().getAnimation("Idle"), true);

    Vec2f boxSize(42.f, 78.f);
    player->add<CBoundingBox>(boxSize, false, false); // move = false, vision = false

    player->add<CHealth>(6, 6); // current = 6, max = 6

    player->add<CDamage>(1); // damage = 1

    player->add<CGravity>(3.f); // gravity = 3.0

    player->add<CState>("idle");

    
	cleanStatusEffects();
}
void DeathBlade::sAI(){
	for(auto movingTile : entityManager.getEntities("tile")){
		if(!movingTile->has<CPatrol>()) continue;
		CPatrol& patrol = movingTile->get<CPatrol>();
			CTransform& transform = movingTile->get<CTransform>();

			Vec2f target = patrol.positions[patrol.currentPosition];
			Vec2f toTarget = target - transform.pos;
			
			if (toTarget.lengthSquared() < 4.0f) { 
				patrol.currentPosition = (patrol.currentPosition + 1) % patrol.positions.size();
				target = patrol.positions[patrol.currentPosition];
				toTarget = target - transform.pos;
			}

			Vec2f desiredVelocity = Physics::normalize(toTarget) * patrol.speed;
			Vec2f steering = desiredVelocity - transform.velocity;

			transform.velocity += steering * 0.1f; // steering strength factor
			if (transform.velocity.lengthSquared() > patrol.speed * patrol.speed) {
				transform.velocity = Physics::normalize(transform.velocity) * patrol.speed;
			}
			transform.prevPos = transform.pos;
			transform.pos += transform.velocity;
	}
	for (auto npc : entityManager.getEntities("NPC")) {
		
		if (npc->has<CPatrol>()) {
			CPatrol& patrol = npc->get<CPatrol>();
			CTransform& transform = npc->get<CTransform>();

			Vec2f target = patrol.positions[patrol.currentPosition];
			Vec2f toTarget = target - transform.pos;
			
			if (toTarget.lengthSquared() < 4.0f) { 
				patrol.currentPosition = (patrol.currentPosition + 1) % patrol.positions.size();
				target = patrol.positions[patrol.currentPosition];
				toTarget = target - transform.pos;
			}

			Vec2f desiredVelocity = Physics::normalize(toTarget) * patrol.speed;
			Vec2f steering = desiredVelocity - transform.velocity;

			transform.velocity += steering * 0.1f; // steering strength factor
			if (transform.velocity.lengthSquared() > patrol.speed * patrol.speed) {
				transform.velocity = Physics::normalize(transform.velocity) * patrol.speed;
			}
			transform.prevPos = transform.pos;
			transform.pos += transform.velocity;
		}
		else if (npc->has<CChasePlayer>()) {
			bool blocked = false;

			for (auto e : entityManager.getEntities()) {
				if (!e->has<CBoundingBox>() || !e->get<CBoundingBox>().blockVision) continue;

				if (Physics::EntityIntersect(player()->get<CTransform>().pos, npc->get<CTransform>().pos, e)) {
					blocked = true;
					break; // no need to check further if vision is blocked
				}
			}

			CTransform& transform = npc->get<CTransform>();
			CChasePlayer& chase = npc->get<CChasePlayer>();

			if (!blocked) {
				//get his ass
				Vec2f target = player()->get<CTransform>().pos;
				Vec2f toTarget = target - transform.pos;

				if (toTarget.lengthSquared() > 0.001f) {
					Vec2f desiredVelocity = Physics::normalize(toTarget) * chase.speed;
					transform.velocity = desiredVelocity;
					transform.prevPos = transform.pos;
					transform.pos += transform.velocity;
				}
			} else {
				Vec2f target = chase.home;
				Vec2f toTarget = target - transform.pos;

				if (toTarget.lengthSquared() > 0.001f) {
					Vec2f desiredVelocity = Physics::normalize(toTarget) * chase.speed;
					transform.velocity = desiredVelocity;
					transform.prevPos = transform.pos;
					transform.pos += transform.velocity;
				}
			}
		}



	}
}
void DeathBlade::checkNPCSwordCollisions(){
	for(auto sword : entityManager.getEntities("sword")){
		bool continuing = false;
		for(auto npc : entityManager.getEntities("NPC")){
			//if there is an overlap between the sword and the npc
			if(!npc->has<CBoundingBox>()) continue;
			Vec2f overlap = Physics::GetOverlap(sword, npc);
			if (overlap.x > 0 && overlap.y > 0) {
				//get the health of the npc 
				CHealth& ch = npc->get<CHealth>();
				CDamage d = sword->get<CDamage>();
				ch.current -= d.damage;
				if(!muteSFX){
					game->getAssets().getSound("EnemyHit").setVolume(sfxVol);
					game->getAssets().getSound("EnemyHit").play();	
				}
				
				if(ch.current <= 0) {
					npc->remove<CDamage>();
					if(npc->get<CAnimation>().animation.getName() == "IdleBombBat"){
						if(npc->has<CPatrol>()) npc->remove<CPatrol>();
						npc->add<CAnimation>(game->getAssets().getAnimation("BombBatDeath"), false);
						
					}

				}
				sword->destroy();
				continuing = true;
				break;
			}

		}		
		if(continuing) continue;
	}
	

}
void DeathBlade::playerCollideWithNPC(){
	if(player()->has<CInvincibility>()) return;
	for(auto npc : entityManager.getEntities("NPC")){
		if(!npc->has<CDamage>()) continue;
		Vec2f overlap = Physics::GetOverlap(player(), npc);
		if (overlap.x > 0 && overlap.y > 0){
			CDamage damage = npc->get<CDamage>();
			CHealth& health = player()->get<CHealth>();
			health.current -= damage.damage;
			if(health.current == 0){
				player()->destroy();
				spawnPlayer();
				return;
			}
			else{
				player()->add<CInvincibility>(30);
				return;
			}
		}

	}
}

void DeathBlade::sStatus(){
	if(isBurning){
		if(framesBurning != 0){
			if(framesBurning % 60 == 0) damagePlayer(1);
			framesBurning --;
		}
		else{
			isBurning = false;
		}
		
	}
	for(auto e : entityManager.getEntities()){
		if(e->has<CLifespan>()){
			CLifespan& ls = e->get<CLifespan>();
			if(ls.remaining == 0) e->destroy();
			else{
				ls.remaining--;
			}
		}
		if(e->has<CInvincibility>()){
			CInvincibility& inv = e->get<CInvincibility>();
			if(inv.iframes == 0){
				e->remove<CInvincibility>();
			}
			else inv.iframes--;
		}
	}
}
void DeathBlade::sCamera()
{
	sf::View view = game->getWindow().getView();
	CTransform ct = player()->get<CTransform>();
	if (follow)
	{
    	view.setCenter(ct.pos.x, ct.pos.y);
	}
	else
	{
		const sf::Vector2u winSize = game->getWindow().getSize();
		const float roomWidth = winSize.x;
		const float roomHeight = winSize.y;

		int roomX = static_cast<int>(std::floor(ct.pos.x / roomWidth));
		int roomY = static_cast<int>(std::floor(ct.pos.y / roomHeight));

		float viewCenterX = roomX * roomWidth + roomWidth / 2.0f;
		float viewCenterY = roomY * roomHeight + roomHeight / 2.0f;

		view.setCenter(viewCenterX, viewCenterY);
	}
	game->getWindow().setView(view);
}

void DeathBlade::sAnimation()
{
	CState& cState = player()->get<CState>();
	string state = cState.state;
	EntityVec entities = entityManager.getEntities();
	for(auto e : entities){
		if(!e->has<CAnimation>()) continue;
		CAnimation& animation = e->get<CAnimation>();
		if(!animation.loop){
			if(animation.animation.hasEnded()) {
				if(e == player()){
					CInput& input = player()->get<CInput>();
						if(animation.animation.getName() == game->getAssets().getAnimation("Attack3").getName()){
							//we need to set the state to the postJumpAnimaton
							input.canAttack = true;
							input.isAttacking = false;
							cState.movementBlock = false;
						} 
					cState.pState = "undefined";
					cState.state = "idle";
					continue;
			
				}
				if(!muteSFX){
					if(e->tag() == "NPC"){
						game->getAssets().getSound("EnemyDie").setVolume(sfxVol);
						game->getAssets().getSound("EnemyDie").play();
					}
				}
				
				e->destroy(); 
				continue; 
			}
		}
		e->get<CAnimation>().animation.update();
	}

	
	auto& ct = player()->get<CTransform>();
	Vec2f facing = ct.facing;
	

    if(cState.pState != state && cState.isSwinging == false){
		if(state == "Idle"){
            player()->add<CAnimation>(game->getAssets().getAnimation("Idle"), true);
            cState.pState = state;
        }
		else if(state == "Run"){
			player()->add<CAnimation>(game->getAssets().getAnimation("Run"), true);
            cState.pState = state;
		}
		
		else if(state == "Jump"){
			player()->add<CAnimation>(game->getAssets().getAnimation("Jump"), false);
            cState.pState = state;
		}
		
    }
	
	

}
void DeathBlade::sGravity(){
	for(auto e : entityManager.getEntities()){
		if(e->has<CGravity>()){
			CTransform& ct = e->get<CTransform>();
			if(ct.velocity.y > playerConfig.MAX_FALL_SPEED) ct.velocity.y = playerConfig.MAX_FALL_SPEED;
			else ct.velocity.y += e->get<CGravity>().gravity;
		}
	}
	
}
void DeathBlade::sMovement()
{
    CTransform& ct = player()->get<CTransform>();
    CState& state = player()->get<CState>();
    CInput& input = player()->get<CInput>();

    if (!state.movementBlock) {
        bool isGrounded = ct.onGround;
        if (input.attack && !input.isAttacking) {
            spawnSword(player());
            input.isAttacking = true;
            state.state = "Attack";
            ct.velocity.x = 0;
        }
        if (!input.isAttacking) {
            if (input.left && !input.right) {
                ct.facing = Vec2f(-1, 0);
                ct.velocity.x = -playerConfig.SPEED;
                ct.scale.x = -2;
                if (isGrounded) state.state = "Run";
            }
            else if (input.right && !input.left) {
                ct.facing = Vec2f(1, 0);
                ct.velocity.x = playerConfig.SPEED;
                ct.scale.x = 2;
                if (isGrounded) state.state = "Run";
            }
            else {
                ct.velocity.x = 0;
                if (isGrounded) state.state = "Idle";
            }
        }

        if (input.jump && isGrounded) {
            ct.velocity.y = -playerConfig.JUMP_SPEED;
            state.state = "Jump";
            input.jump = false;
        }
        if (!isGrounded && ct.velocity.y > 0) {
            state.state = "Fall";
        }
    }

    ct.prevPos = ct.pos;
    ct.pos += ct.velocity;
	if (ct.pos.y > height() + player()->get<CBoundingBox>().halfSize.y) { // Adjust 1000.f to match your level's bottom boundary
		player()->destroy();
		spawnPlayer();
	}
}
void DeathBlade::movement2(){
	CTransform& ct = player()->get<CTransform>();
    CState& state = player()->get<CState>();
    CInput& input = player()->get<CInput>();
	bool isGrounded = ct.onGround;

	if (input.left && !input.right) {
		ct.facing = Vec2f(-1, 0);
		ct.velocity.x = -playerConfig.SPEED;
		ct.scale.x = -2;
		if (isGrounded) state.state = "Run";
	}
	else if (input.right && !input.left) {
		ct.facing = Vec2f(1, 0);
		ct.velocity.x = playerConfig.SPEED;
		ct.scale.x = 2;
		if (isGrounded) state.state = "Run";
	}
	else {
		ct.velocity.x = 0;
		if (isGrounded) state.state = "Idle";
	}

	// if attacking. stop horizontal and vertical movement 
	if(input.attack && !input.isAttacking){
		input.isAttacking = true;
        state.state = "Attack";
        ct.velocity.x = 0;
		spawnSword(player());
	}

	ct.prevPos = ct.pos;
    ct.pos += ct.velocity;
	if (ct.pos.y > height() + player()->get<CBoundingBox>().halfSize.y) { // Adjust 1000.f to match your level's bottom boundary
		player()->destroy();
		spawnPlayer();
	}
}



void DeathBlade::sSwordFollow(){

}
void DeathBlade::sCollision() {
    CTransform& ct = player()->get<CTransform>();
    Vec2f playerPrevPos = ct.prevPos;

    EntityVec tiles = entityManager.getEntities("tile");
    Entity* onTile = nullptr;

    // --- Vertical collisions ---
    for (auto tile : tiles) {
        if (!tile->get<CBoundingBox>().blockMove) continue;
        Vec2f overlap = Physics::GetOverlap(player(), tile);
		
        if (overlap.x > 0 && overlap.y > 0) {
            Vec2f tilePos = tile->get<CTransform>().pos;
            if (overlap.y < overlap.x) {
                if (playerPrevPos.y < tilePos.y) {
                    // Came from above (landing on tile)
                    ct.pos.y -= overlap.y;
                    onTile = tile;
					if(tile->has<CStatusEffect>()){
						handleStatusEffect(tile->get<CStatusEffect>().effect);
					}
					
                } else {
                    // Hit from below
                    ct.pos.y += overlap.y;
                }
                ct.velocity.y = 0;
            }
        }
    }

    // --- Horizontal collisions ---
	CInput& input = player()->get<CInput>();
    for (auto tile : tiles) {
        if (!tile->get<CBoundingBox>().blockMove) continue;

        Vec2f overlap = Physics::GetOverlap(player(), tile);
        if (overlap.x > 0 && overlap.y > 0) {
            Vec2f tilePos = tile->get<CTransform>().pos;

            if (overlap.y > overlap.x) {
                if (playerPrevPos.x < tilePos.x) {
                    // Came from the left
                    ct.pos.x -= overlap.x;
                } else {
                    // Came from the right
                    ct.pos.x += overlap.x;
                }
                ct.velocity.x = 0;
				input.left = false;
				input.right = false;
            }
        }
    }

    if (onTile != nullptr) {
        player()->get<CInput>().canJump = true;
		ct.onGround = true;
		
    }
	else{
		ct.onGround = false;
	}
	checkNPCSwordCollisions();
	playerCollideWithNPC();
}

void DeathBlade::handleStatusEffect(string effect){
	if(effect == "burning"){
		burnPlayer();
	}
}
void DeathBlade::burnPlayer(){
	if(!isBurning){
		framesBurning = 120;
		isBurning = true;
	}
}
void DeathBlade::damagePlayer(int damage){
	CHealth& health = player()->get<CHealth>();
	health.current -= damage;
	player()->add<CInvincibility>(30);
	if(health.current <= 0){
		player()->destroy();
		spawnPlayer();

	}
}
void DeathBlade::cleanStatusEffects(){
	isBurning = false;
	framesBurning = 0;
}
void DeathBlade::rayTraceLighting(){
	Vec2f playerPos = player()->get<CTransform>().pos;
	for (auto tile : entityManager.getEntities("tile")) {
		Vec2f tilePos = tile->get<CTransform>().pos;

		float dist = (tilePos - playerPos).length();
		float maxDist = 300.f;

		float brightness = 1.f - std::min(dist / maxDist, 1.f);
		brightness = brightness * brightness; // makes brightness drop off faster

		sf::Uint8 intensity = static_cast<sf::Uint8>(brightness * 255);
		sf::Color color(intensity, intensity, intensity);

		auto& animation = tile->get<CAnimation>().animation;
		animation.getSprite().setColor(color); // <-- modify sprite only
	}
}

void DeathBlade::parallax(){
	Vec2f center = game->getWindow().getView().getCenter();
	float windowHeight = game->getWindow().getSize().y;
	float windowWidth = game->getWindow().getSize().x;
	for (auto& layer : m_parallaxLayers){
		const sf::Texture* texture = layer.sprite.getTexture();
        if (!texture) continue;

        // Enable repeating on the texture (do this once when loading the texture!)
        // texture->setRepeated(true);  // Call this in asset loading if not already

        float parallaxFactor = layer.speed;  // e.g., 0.5 for slower background

        // Calculate offset based on camera position
        float offsetX = center.x * (1.0f - parallaxFactor);
        float offsetY = center.y * (1.0f - parallaxFactor);

        // Normalize offsets to texture size for seamless repeat
        sf::Vector2u texSize = texture->getSize();
        float normX = offsetX / texSize.x;
        float normY = offsetY / texSize.y;

        // Set large texture rect to cover the view + extra for safety
        layer.sprite.setTextureRect(sf::IntRect(
            0, 0,
            texSize.x * 3,  // Wide enough for horizontal movement
            texSize.y * 3   // Tall enough for vertical movement
        ));

        // Position sprite to align with view (top-left aligned)
        layer.sprite.setPosition(
            center.x - windowWidth / 2 - (normX - std::floor(normX)) * texSize.x,
            center.y - windowHeight / 2 - (normY - std::floor(normY)) * texSize.y
        );

        game->getWindow().draw(layer.sprite);
	}
}


void DeathBlade::renderParallax()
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
void DeathBlade::sRender()
{
	game->getWindow().clear(sf::Color(110, 115, 120));
	sf::RectangleShape tick({ 1.0f, 6.0f });
	tick.setFillColor(sf::Color::Black);

	//draw all Entity textures and animations
	if (drawTextures)
	{
		rayTraceLighting();
		
		renderParallax();
		for (auto e : entityManager.getEntities())
		{
			if (e == player()) continue;
			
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
				animation.getSprite().setPosition(transform.pos.x, transform.pos.y);
				animation.getSprite().setScale(transform.scale.x, transform.scale.y);
				animation.getSprite().setColor(c);
				game->getWindow().draw(animation.getSprite());
			}
		}
		if (drawTextures && player()->has<CTransform>() && player()->has<CAnimation>())
		{
			auto& transform = player()->get<CTransform>();
			auto& animation = player()->get<CAnimation>().animation;
			sf::Color c = sf::Color::White;

			if (player()->has<CInvincibility>())
			{
				c = sf::Color(255, 255, 255, 128);
			}

			animation.getSprite().setRotation(transform.angle);
			animation.getSprite().setPosition(transform.pos.x, transform.pos.y);
			animation.getSprite().setScale(transform.scale.x, transform.scale.y);
			animation.getSprite().setColor(c);
			game->getWindow().draw(animation.getSprite());
		}

		for (auto e : entityManager.getEntities())
		{
			auto& transform = e->get<CTransform>();

			if (e->has<CHealth>() && e != player())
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
		}
	}
	game->getWindow().setView(game->getWindow().getDefaultView());
	renderHUD();
	ImGui::SFML::Render(game->getWindow());
	game->getWindow().display();
}
void DeathBlade::renderHUD(){
	float healthBarWidth = 200.f;
	float healthBarHeight = 20.f;
	float margin = 10.f;

	auto& h = player()->get<CHealth>();

	// Background
	sf::RectangleShape bg(sf::Vector2f(healthBarWidth, healthBarHeight));
	bg.setFillColor(sf::Color(50, 50, 50));
	bg.setPosition(margin, margin);
	game->getWindow().draw(bg);

	float ratio = static_cast<float>(h.current) / h.max;
	sf::RectangleShape fg(sf::Vector2f(healthBarWidth * ratio, healthBarHeight));
	fg.setFillColor(sf::Color::Red);
	fg.setPosition(margin, margin);
	game->getWindow().draw(fg);

	// Optional black outline
	sf::RectangleShape outline(sf::Vector2f(healthBarWidth, healthBarHeight));
	outline.setFillColor(sf::Color::Transparent);
	outline.setOutlineColor(sf::Color::Black);
	outline.setOutlineThickness(2);
	outline.setPosition(margin, margin);
	game->getWindow().draw(outline);

	if (isBurning) {
        sf::Text statusText;
        statusText.setFont(game->getAssets().getFont("Techfont")); 
        statusText.setString("Burning");
        statusText.setCharacterSize(18);
        statusText.setFillColor(sf::Color::Red);
        statusText.setPosition(margin, margin + healthBarHeight + 5);
        game->getWindow().draw(statusText);
    }
}
void DeathBlade::onEnd(){
	game->getAssets().getSound("DungeonTheme1").stop();
	game->changeScene("MENU", new Scene_Menu(game));
}
void DeathBlade::sDragAndDrop(){
	EntityVec entities = entityManager.getEntities();
	if (this->mouseDown) {
		for (auto entity : entities) {
			if (!entity->has<CBoundingBox>() || !entity->has<CDraggable>()) continue;

			if (Physics::IsInside(Vec2f(this->clickPosition.x, this->clickPosition.y), entity)) {
				CDraggable& drag = entity->get<CDraggable>();
				drag.dragging = !drag.dragging;
				this->isThereDraggable = drag.dragging;
				break; // only grab one entity per click
			}
		}
		this->mouseDown = false; // prevent re-toggling until next click
	}

	for(auto entity : entities){
		if(entity->has<CDraggable>() && entity->get<CDraggable>().dragging == true){
			sf::Vector2i mousePos = sf::Mouse::getPosition(game->getWindow());
			Vec2f& pos = entity->get<CTransform>().pos;
			float snappedX = std::floor(mousePos.x / (gridSize.x / 2)) * (gridSize.x /2);
    		float snappedY = std::floor(mousePos.y / (gridSize.y /2)) * (gridSize.y/2);
			pos.x = snappedX; pos.y = snappedY;
		}
	}
}
void DeathBlade::sGUI()
{
	//Not required but may help with debugging
	ImGui::Begin("Scene Properties");

	if (ImGui::BeginTabBar("MyTabBar"))
	{
		if(ImGui::BeginTabItem("Game Options")){
			if(game->getAssets().getSound("DungeonTheme1").getVolume() != 0){
				mute = false;
			}
			ImGui::Text("Sound");
			float vol = game->getAssets().getSound("DungeonTheme1").getVolume();
			ImGui::SliderFloat("Master Volume:", &vol, 0.0f, 100.0f);
			game->getAssets().getSound("DungeonTheme1").setVolume(vol);
			
			ImGui::Checkbox("Mute", &mute);
			if(mute){
				game->getAssets().getSound("DungeonTheme1").setVolume(0);
			}

			ImGui::SliderFloat("SFX Volume:", &sfxVol, 0.0f, 100.0f);
			ImGui::Checkbox("Mute SFX", &muteSFX);

			

			ImGui::EndTabItem();
		}
		if (ImGui::BeginTabItem("Debug"))
		{
			ImGui::Checkbox("Draw Grid", &drawGrid);
			ImGui::Checkbox("Draw Textures", &drawTextures);
			ImGui::Checkbox("Draw Debug", &drawCollision);
			ImGui::Checkbox("Follow Cam", &follow);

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
						// On click: create a new entity with this animation
						if(animName == "BrickWall"){
							auto entity = entityManager.addEntity("tile");
							sf::Vector2i mousePos = sf::Mouse::getPosition(game->getWindow());
							entity->add<CTransform>(Vec2f(mousePos.x, mousePos.y)); // or use mouse pos
							entity->add<CAnimation>(anim, true); // loop = true
							entity->add<CBoundingBox>(anim.getSize());
							entity->get<CBoundingBox>().blockMove = true;
							entity->get<CBoundingBox>().blockVision = true;
							entity->add<CDraggable>().dragging = true;
						}
						else if(animName == "WoodenFloorVert"){
							auto entity = entityManager.addEntity("tile");
							sf::Vector2i mousePos = sf::Mouse::getPosition(game->getWindow());
							entity->add<CTransform>(Vec2f(mousePos.x, mousePos.y)); // or use mouse pos
							entity->add<CAnimation>(anim, true); // loop = true
							entity->add<CBoundingBox>(anim.getSize());
							entity->get<CBoundingBox>().blockMove = false;
							entity->get<CBoundingBox>().blockVision = true;
							entity->add<CDraggable>().dragging = true;
						}
						else if(animName == "WoodenFloorHoriz"){
							auto entity = entityManager.addEntity("tile");
							sf::Vector2i mousePos = sf::Mouse::getPosition(game->getWindow());
							entity->add<CTransform>(Vec2f(mousePos.x, mousePos.y)); // or use mouse pos
							entity->add<CAnimation>(anim, true); // loop = true
							entity->add<CBoundingBox>(anim.getSize());
							entity->get<CBoundingBox>().blockMove = false;
							entity->get<CBoundingBox>().blockVision = true;
							entity->add<CDraggable>().dragging = true;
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
	ImGui::End();
}
void DeathBlade::drawLine(Vec2f p1, Vec2f p2)
{
	sf::Vertex line[] =
	{
		sf::Vertex(sf::Vector2f(p1.x,p1.y)),
		sf::Vertex(sf::Vector2f(p2.x,p2.y))
	};

	game->getWindow().draw(line, 2, sf::Lines);
}
Entity* DeathBlade::player()
{
	auto& players = entityManager.getEntities("player");

	return players[0];
}
int DeathBlade::width()
{
	return game->getWindow().getSize().x;
}

int DeathBlade::height()
{
	return game->getWindow().getSize().y;
}
