#include <iostream>
#include <ctime>
#include <string>
#include <fstream>
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>

using namespace std;

const int resolutionX = 960;
const int resolutionY = 960;
const int boxPixelsX = 32;
const int boxPixelsY = 32;
const int gameRows = resolutionX / boxPixelsX;
const int gameColumns = resolutionY / boxPixelsY;

// 0 means empty. 1 and 2 mean mushroom health. 5 means poisonous mushroom.
int gameGrid[gameRows][gameColumns] = {};

const int x = 0;
const int y = 1;
const int exists = 2;
const int direction = 3;

const int mushroomFullHealth = 2;
const int poisonousMushroom = 5;
const int centipedeSegments = 12;
const int playerStartRow = gameRows - 5;
const int totalLives = 3;
const int startingCentipedeDelay = 120;
const int fastestCentipedeDelay = 35;
const int menuState = 0;
const int playingState = 1;
const int gameOverState = 2;
const int leaderboardState = 3;
const int pauseState = 4;
const int nameState = 5;
const int leaderboardSize = 5;

void resetGrid();
void setupMushrooms();
void setupCentipede(float centipede[][4]);
void resetPlayer(float player[]);
void resetBullet(float bullet[], float player[]);
void drawPlayer(sf::RenderWindow& window, float player[], sf::Sprite& playerSprite);
void movePlayer(float player[], sf::Clock& playerClock);
void fireBullet(float bullet[], float player[], sf::Sound& fireSound);
void moveBullet(float bullet[], sf::Clock& bulletClock);
void drawBullet(sf::RenderWindow& window, float bullet[], sf::Sprite& bulletSprite);
void drawMushrooms(sf::RenderWindow& window, sf::Sprite& mushroomSprite);
void moveCentipede(float centipede[][4], sf::Clock& centipedeClock, int centipedeDelay);
void drawCentipede(sf::RenderWindow& window, float centipede[][4], sf::Sprite& headSprite, sf::Sprite& bodySprite);
void checkBulletMushroomCollision(float bullet[], int& score, sf::Sound& killSound);
void checkBulletCentipedeCollision(float bullet[], float centipede[][4], int& score, sf::Sound& killSound);
void checkPlayerCentipedeCollision(float player[], float centipede[][4], int& lives, bool& gameOver);
void checkPlayerMushroomCollision(float player[], float bullet[], float centipede[][4], int& lives, bool& gameOver);
void drawPlayerLives(sf::RenderWindow& window, int lives, sf::Sprite& playerSprite);
bool allCentipedeDead(float centipede[][4]);
bool isCentipedeHead(float centipede[][4], int segmentNumber);
void startNextRound(float centipede[][4], float bullet[], float player[], int& centipedeDelay);
void resetGame(float player[], float bullet[], float centipede[][4], int& score, int& lives, bool& gameOver, int& centipedeDelay);
void updateWindowTitle(sf::RenderWindow& window, int score, int lives, int centipedeDelay, bool gameOver);
bool loadGameFont(sf::Font& font);
bool fileExists(string fileName);
void loadLeaderboard(string names[], int scores[]);
void saveLeaderboard(string names[], int scores[]);
void addScoreToLeaderboard(string playerName, int score, string names[], int scores[]);
void handleNameInput(string& playerName, unsigned int letter);
void drawText(sf::RenderWindow& window, sf::Font& font, string message, float positionX, float positionY, int size, sf::Color color);
void drawMainMenu(sf::RenderWindow& window, sf::Font& font, int highScore, int selectedOption);
void drawNameEntry(sf::RenderWindow& window, sf::Font& font, string playerName);
void drawLeaderboard(sf::RenderWindow& window, sf::Font& font, string names[], int scores[]);
void drawPauseScreen(sf::RenderWindow& window, sf::Font& font);
void drawGameOverScreen(sf::RenderWindow& window, sf::Font& font, int score, int highScore);
void setSpritePosition(sf::Sprite& sprite, float positionX, float positionY);
void setTextPosition(sf::Text& text, float positionX, float positionY);
bool leftKeyPressed();
bool rightKeyPressed();
bool upKeyPressed();
bool downKeyPressed();
bool fireKeyPressed();
bool enterKeyPressed();
bool restartKeyPressed();
bool menuKeyPressed();
bool pauseKeyPressed();

int main()
{
	srand(time(0));

#if SFML_VERSION_MAJOR >= 3
	sf::RenderWindow window(sf::VideoMode(sf::Vector2u(resolutionX, resolutionY)), "Centipede", sf::Style::Close | sf::Style::Titlebar);
#else
	sf::RenderWindow window(sf::VideoMode(resolutionX, resolutionY), "Centipede", sf::Style::Close | sf::Style::Titlebar);
#endif

	window.setSize(sf::Vector2u(640, 640));
	window.setPosition(sf::Vector2i(100, 0));

	bool assetsReady = true;

	sf::Music bgMusic;
	if (bgMusic.openFromFile("Music/field_of_hopes.ogg") == false) {
		assetsReady = false;
	}
	bgMusic.play();
#if SFML_VERSION_MAJOR >= 3
	bgMusic.setLooping(true);
#else
	bgMusic.setLoop(true);
#endif
	bgMusic.setVolume(35);

	sf::SoundBuffer fireBuffer;
	sf::SoundBuffer killBuffer;
	sf::SoundBuffer deathBuffer;
	if (fireBuffer.loadFromFile("Sound Effects/fire1.wav") == false) {
		assetsReady = false;
	}
	if (killBuffer.loadFromFile("Sound Effects/kill.wav") == false) {
		assetsReady = false;
	}
	if (deathBuffer.loadFromFile("Sound Effects/death.wav") == false) {
		assetsReady = false;
	}
	sf::Sound fireSound(fireBuffer);
	sf::Sound killSound(killBuffer);
	sf::Sound deathSound(deathBuffer);
	fireSound.setVolume(30);
	killSound.setVolume(40);
	deathSound.setVolume(50);

	sf::Texture backgroundTexture;
	if (backgroundTexture.loadFromFile("Textures/background.png") == false) {
		assetsReady = false;
	}
	sf::Sprite backgroundSprite(backgroundTexture);
	backgroundSprite.setColor(sf::Color(255, 255, 255, 255 * 0.20));

	sf::Font gameFont;
	if (loadGameFont(gameFont) == false) {
		assetsReady = false;
	}

	float player[2] = {};
	resetPlayer(player);
	sf::Texture playerTexture;
	if (playerTexture.loadFromFile("Textures/player.png") == false) {
		assetsReady = false;
	}
	sf::Sprite playerSprite(playerTexture);
#if SFML_VERSION_MAJOR >= 3
	playerSprite.setTextureRect(sf::IntRect(sf::Vector2i(0, 0), sf::Vector2i(boxPixelsX, boxPixelsY)));
#else
	playerSprite.setTextureRect(sf::IntRect(0, 0, boxPixelsX, boxPixelsY));
#endif

	float bullet[3] = {};
	resetBullet(bullet, player);
	sf::Clock bulletClock;
	sf::Texture bulletTexture;
	if (bulletTexture.loadFromFile("Textures/bullet.png") == false) {
		assetsReady = false;
	}
	sf::Sprite bulletSprite(bulletTexture);
#if SFML_VERSION_MAJOR >= 3
	bulletSprite.setTextureRect(sf::IntRect(sf::Vector2i(0, 0), sf::Vector2i(boxPixelsX, boxPixelsY)));
#else
	bulletSprite.setTextureRect(sf::IntRect(0, 0, boxPixelsX, boxPixelsY));
#endif

	sf::Texture mushroomTexture;
	if (mushroomTexture.loadFromFile("Textures/mushroom.png") == false) {
		assetsReady = false;
	}
	sf::Sprite mushroomSprite(mushroomTexture);
#if SFML_VERSION_MAJOR >= 3
	mushroomSprite.setTextureRect(sf::IntRect(sf::Vector2i(0, 0), sf::Vector2i(boxPixelsX, boxPixelsY)));
#else
	mushroomSprite.setTextureRect(sf::IntRect(0, 0, boxPixelsX, boxPixelsY));
#endif
	setupMushrooms();

	float centipede[centipedeSegments][4] = {};
	setupCentipede(centipede);
	sf::Clock centipedeClock;
	sf::Texture headTexture;
	sf::Texture bodyTexture;
	if (headTexture.loadFromFile("Textures/c_head_left_walk.png") == false) {
		assetsReady = false;
	}
	if (bodyTexture.loadFromFile("Textures/c_body_left_walk.png") == false) {
		assetsReady = false;
	}
	sf::Sprite headSprite(headTexture);
	sf::Sprite bodySprite(bodyTexture);
#if SFML_VERSION_MAJOR >= 3
	headSprite.setTextureRect(sf::IntRect(sf::Vector2i(0, 0), sf::Vector2i(boxPixelsX, boxPixelsY)));
	bodySprite.setTextureRect(sf::IntRect(sf::Vector2i(0, 0), sf::Vector2i(boxPixelsX, boxPixelsY)));
#else
	headSprite.setTextureRect(sf::IntRect(0, 0, boxPixelsX, boxPixelsY));
	bodySprite.setTextureRect(sf::IntRect(0, 0, boxPixelsX, boxPixelsY));
#endif

	sf::Clock playerClock;
	sf::Clock inputClock;
	int score = 0;
	int lives = totalLives;
	int centipedeDelay = startingCentipedeDelay;
	string playerName = "";
	string leaderboardNames[leaderboardSize] = {};
	int leaderboardScores[leaderboardSize] = {};
	loadLeaderboard(leaderboardNames, leaderboardScores);
	int highScore = leaderboardScores[0];
	int gameState = menuState;
	int selectedMenuOption = 0;
	bool gameOver = false;

	if (assetsReady == false) {
		cout << "One or more game files could not be loaded. Check the Textures, Music, and Sound Effects folders." << endl;
		return 1;
	}

	updateWindowTitle(window, score, lives, centipedeDelay, gameOver);

	while(window.isOpen()) {

#if SFML_VERSION_MAJOR >= 3
		while (const optional event = window.pollEvent()) {
			if (event->is<sf::Event::Closed>()) {
				return 0;
			}
			if (gameState == nameState) {
				if (const sf::Event::TextEntered* textEntered = event->getIf<sf::Event::TextEntered>()) {
					handleNameInput(playerName, textEntered->unicode);
				}
			}
		}

		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Escape)) {
			if (gameState == nameState) {
				gameState = menuState;
				playerName = "";
			}
			else {
				return 0;
			}
		}
#else
		sf::Event e;
		while (window.pollEvent(e)) {
			if (e.type == sf::Event::Closed) {
				return 0;
			}
			if (gameState == nameState && e.type == sf::Event::TextEntered) {
				handleNameInput(playerName, e.text.unicode);
			}
		}

		if (sf::Keyboard::isKeyPressed(sf::Keyboard::Escape)) {
			if (gameState == nameState) {
				gameState = menuState;
				playerName = "";
			}
			else {
				return 0;
			}
		}
#endif

		if (gameState == menuState) {
			if (inputClock.getElapsedTime().asMilliseconds() > 180) {
				if (upKeyPressed() == true) {
					selectedMenuOption--;
					if (selectedMenuOption < 0) {
						selectedMenuOption = 2;
					}
					inputClock.restart();
				}
				else if (downKeyPressed() == true) {
					selectedMenuOption++;
					if (selectedMenuOption > 2) {
						selectedMenuOption = 0;
					}
					inputClock.restart();
				}
				else if (enterKeyPressed() == true) {
					if (selectedMenuOption == 0) {
						playerName = "";
						gameState = nameState;
					}
					else if (selectedMenuOption == 1) {
						gameState = leaderboardState;
					}
					else {
						return 0;
					}
					inputClock.restart();
				}
			}
		}
		else if (gameState == nameState) {
			if (enterKeyPressed() == true && inputClock.getElapsedTime().asMilliseconds() > 180 && playerName.length() > 0) {
				resetGame(player, bullet, centipede, score, lives, gameOver, centipedeDelay);
				gameState = playingState;
				inputClock.restart();
			}
		}
		else if (gameState == playingState && gameOver == false) {
			if (pauseKeyPressed() == true && inputClock.getElapsedTime().asMilliseconds() > 180) {
				gameState = pauseState;
				inputClock.restart();
			}
			else {
				movePlayer(player, playerClock);
				fireBullet(bullet, player, fireSound);

				if (bullet[exists] == true) {
					moveBullet(bullet, bulletClock);
					checkBulletMushroomCollision(bullet, score, killSound);
					checkBulletCentipedeCollision(bullet, centipede, score, killSound);
				}

				moveCentipede(centipede, centipedeClock, centipedeDelay);
				checkPlayerCentipedeCollision(player, centipede, lives, gameOver);
				checkPlayerMushroomCollision(player, bullet, centipede, lives, gameOver);

				if (gameOver == true) {
					deathSound.play();
					addScoreToLeaderboard(playerName, score, leaderboardNames, leaderboardScores);
					highScore = leaderboardScores[0];
					gameState = gameOverState;
				}

				if (allCentipedeDead(centipede) == true) {
					score += 100;
					startNextRound(centipede, bullet, player, centipedeDelay);
				}
			}
		}
		else if (gameState == pauseState) {
			if (pauseKeyPressed() == true && inputClock.getElapsedTime().asMilliseconds() > 180) {
				gameState = playingState;
				inputClock.restart();
			}
			else if (menuKeyPressed() == true && inputClock.getElapsedTime().asMilliseconds() > 180) {
				selectedMenuOption = 0;
				gameState = menuState;
				inputClock.restart();
			}
		}
		else if (gameState == leaderboardState) {
			if ((menuKeyPressed() == true || enterKeyPressed() == true) && inputClock.getElapsedTime().asMilliseconds() > 180) {
				gameState = menuState;
				inputClock.restart();
			}
		}
		else if (gameState == gameOverState) {
			if (restartKeyPressed() == true && inputClock.getElapsedTime().asMilliseconds() > 180) {
				resetGame(player, bullet, centipede, score, lives, gameOver, centipedeDelay);
				gameState = playingState;
				inputClock.restart();
			}
			else if (menuKeyPressed() == true && inputClock.getElapsedTime().asMilliseconds() > 180) {
				selectedMenuOption = 0;
				gameState = menuState;
				inputClock.restart();
			}
		}

		updateWindowTitle(window, score, lives, centipedeDelay, gameOver);

		window.clear();
		window.draw(backgroundSprite);
		if (gameState == menuState) {
			drawMainMenu(window, gameFont, highScore, selectedMenuOption);
		}
		else if (gameState == nameState) {
			drawNameEntry(window, gameFont, playerName);
		}
		else if (gameState == leaderboardState) {
			drawLeaderboard(window, gameFont, leaderboardNames, leaderboardScores);
		}
		else {
			drawMushrooms(window, mushroomSprite);
			drawCentipede(window, centipede, headSprite, bodySprite);
			drawPlayer(window, player, playerSprite);
			drawPlayerLives(window, lives, playerSprite);
			if (bullet[exists] == true) {
				drawBullet(window, bullet, bulletSprite);
			}
			if (gameState == gameOverState) {
				drawGameOverScreen(window, gameFont, score, highScore);
			}
			else if (gameState == pauseState) {
				drawPauseScreen(window, gameFont);
			}
		}
		window.display();
	}
}

void resetGrid() {
	for (int row = 0; row < gameRows; row++) {
		for (int col = 0; col < gameColumns; col++) {
			gameGrid[row][col] = 0;
		}
	}
}

void setupMushrooms() {
	resetGrid();

	int mushroomCount = rand() % 11 + 20;
	int placed = 0;
	while (placed < mushroomCount) {
		int row = rand() % (playerStartRow - 2) + 2;
		int col = rand() % gameColumns;

		if (gameGrid[row][col] == 0) {
			gameGrid[row][col] = mushroomFullHealth;
			placed++;
		}
	}
}

void setupCentipede(float centipede[][4]) {
	int startCol = rand() % (gameColumns - centipedeSegments);

	for (int i = 0; i < centipedeSegments; i++) {
		centipede[i][x] = (startCol + i) * boxPixelsX;
		centipede[i][y] = 0;
		centipede[i][exists] = true;
		centipede[i][direction] = -1;
	}
}

void resetPlayer(float player[]) {
	player[x] = (gameColumns / 2) * boxPixelsX;
	player[y] = playerStartRow * boxPixelsY;
}

void resetBullet(float bullet[], float player[]) {
	bullet[x] = player[x];
	bullet[y] = player[y] - boxPixelsY;
	bullet[exists] = false;
}

void drawPlayer(sf::RenderWindow& window, float player[], sf::Sprite& playerSprite) {
	setSpritePosition(playerSprite, player[x], player[y]);
	playerSprite.setColor(sf::Color::White);
	window.draw(playerSprite);
}

void movePlayer(float player[], sf::Clock& playerClock) {
	if (playerClock.getElapsedTime().asMilliseconds() < 35) {
		return;
	}

	playerClock.restart();

	if (leftKeyPressed() == true) {
		player[x] -= boxPixelsX;
	}
	if (rightKeyPressed() == true) {
		player[x] += boxPixelsX;
	}
	if (upKeyPressed() == true) {
		player[y] -= boxPixelsY;
	}
	if (downKeyPressed() == true) {
		player[y] += boxPixelsY;
	}

	if (player[x] < 0) {
		player[x] = 0;
	}
	if (player[x] > resolutionX - boxPixelsX) {
		player[x] = resolutionX - boxPixelsX;
	}
	if (player[y] < playerStartRow * boxPixelsY) {
		player[y] = playerStartRow * boxPixelsY;
	}
	if (player[y] > resolutionY - boxPixelsY) {
		player[y] = resolutionY - boxPixelsY;
	}
}

void fireBullet(float bullet[], float player[], sf::Sound& fireSound) {
	if (bullet[exists] == false && fireKeyPressed() == true) {
		bullet[x] = player[x];
		bullet[y] = player[y] - boxPixelsY;
		bullet[exists] = true;
		fireSound.play();
	}
}

void moveBullet(float bullet[], sf::Clock& bulletClock) {
	if (bulletClock.getElapsedTime().asMilliseconds() < 20) {
		return;
	}

	bulletClock.restart();
	bullet[y] -= 16;
	if (bullet[y] < -boxPixelsY) {
		bullet[exists] = false;
	}
}

void drawBullet(sf::RenderWindow& window, float bullet[], sf::Sprite& bulletSprite) {
	setSpritePosition(bulletSprite, bullet[x], bullet[y]);
	window.draw(bulletSprite);
}

void drawMushrooms(sf::RenderWindow& window, sf::Sprite& mushroomSprite) {
	for (int row = 0; row < gameRows; row++) {
		for (int col = 0; col < gameColumns; col++) {
			if (gameGrid[row][col] > 0) {
				if (gameGrid[row][col] == poisonousMushroom) {
#if SFML_VERSION_MAJOR >= 3
					mushroomSprite.setTextureRect(sf::IntRect(sf::Vector2i(0, boxPixelsY), sf::Vector2i(boxPixelsX, boxPixelsY)));
#else
					mushroomSprite.setTextureRect(sf::IntRect(0, boxPixelsY, boxPixelsX, boxPixelsY));
#endif
				}
				else if (gameGrid[row][col] == 2) {
#if SFML_VERSION_MAJOR >= 3
					mushroomSprite.setTextureRect(sf::IntRect(sf::Vector2i(0, 0), sf::Vector2i(boxPixelsX, boxPixelsY)));
#else
					mushroomSprite.setTextureRect(sf::IntRect(0, 0, boxPixelsX, boxPixelsY));
#endif
				}
				else {
#if SFML_VERSION_MAJOR >= 3
					mushroomSprite.setTextureRect(sf::IntRect(sf::Vector2i(boxPixelsX, 0), sf::Vector2i(boxPixelsX, boxPixelsY)));
#else
					mushroomSprite.setTextureRect(sf::IntRect(boxPixelsX, 0, boxPixelsX, boxPixelsY));
#endif
				}
				setSpritePosition(mushroomSprite, col * boxPixelsX, row * boxPixelsY);
				window.draw(mushroomSprite);
			}
		}
	}
}

void moveCentipede(float centipede[][4], sf::Clock& centipedeClock, int centipedeDelay) {
	if (centipedeClock.getElapsedTime().asMilliseconds() < centipedeDelay) {
		return;
	}

	centipedeClock.restart();

	int i = 0;
	while (i < centipedeSegments) {
		if (centipede[i][exists] == false) {
			i++;
		}
		else {
			int start = i;
			int end = i;

			while (end + 1 < centipedeSegments && centipede[end + 1][exists] == true) {
				end++;
			}

			float oldX[centipedeSegments] = {};
			float oldY[centipedeSegments] = {};

			for (int j = start; j <= end; j++) {
				oldX[j] = centipede[j][x];
				oldY[j] = centipede[j][y];
			}

			int currentRow = centipede[start][y] / boxPixelsY;
			int currentCol = centipede[start][x] / boxPixelsX;
			int nextCol = currentCol + centipede[start][direction];
			bool mustGoDown = false;

			if (currentRow < 0) {
				currentRow = 0;
			}
			if (currentRow >= gameRows) {
				currentRow = gameRows - 1;
			}

			if (nextCol < 0 || nextCol >= gameColumns) {
				mustGoDown = true;
			}
			else if (gameGrid[currentRow][nextCol] > 0) {
				mustGoDown = true;
			}

			if (mustGoDown == true) {
				centipede[start][direction] = centipede[start][direction] * -1;
				centipede[start][y] += boxPixelsY;

				if (centipede[start][y] > resolutionY - boxPixelsY) {
					centipede[start][y] = playerStartRow * boxPixelsY;
				}
			}
			else {
				centipede[start][x] += boxPixelsX * centipede[start][direction];
			}

			for (int j = start + 1; j <= end; j++) {
				centipede[j][x] = oldX[j - 1];
				centipede[j][y] = oldY[j - 1];
				centipede[j][direction] = centipede[start][direction];
			}

			i = end + 1;
		}
	}
}

void drawCentipede(sf::RenderWindow& window, float centipede[][4], sf::Sprite& headSprite, sf::Sprite& bodySprite) {
	for (int i = 0; i < centipedeSegments; i++) {
		if (centipede[i][exists] == true) {
			if (isCentipedeHead(centipede, i) == true) {
				setSpritePosition(headSprite, centipede[i][x], centipede[i][y]);
				window.draw(headSprite);
			}
			else {
				setSpritePosition(bodySprite, centipede[i][x], centipede[i][y]);
				window.draw(bodySprite);
			}
		}
	}
}

void checkBulletMushroomCollision(float bullet[], int& score, sf::Sound& killSound) {
	if (bullet[exists] == false) {
		return;
	}

	int row = (bullet[y] + boxPixelsY / 2) / boxPixelsY;
	int col = (bullet[x] + boxPixelsX / 2) / boxPixelsX;

	if (row >= 0 && row < gameRows && col >= 0 && col < gameColumns && gameGrid[row][col] > 0) {
		if (gameGrid[row][col] == poisonousMushroom) {
			gameGrid[row][col] = 0;
		}
		else {
			gameGrid[row][col]--;
		}
		bullet[exists] = false;

		if (gameGrid[row][col] == 0) {
			score += 1;
			killSound.play();
		}
	}
}

void checkBulletCentipedeCollision(float bullet[], float centipede[][4], int& score, sf::Sound& killSound) {
	if (bullet[exists] == false) {
		return;
	}

	int bulletRow = (bullet[y] + boxPixelsY / 2) / boxPixelsY;
	int bulletCol = (bullet[x] + boxPixelsX / 2) / boxPixelsX;

	for (int i = 0; i < centipedeSegments; i++) {
		if (centipede[i][exists] == true) {
			int centipedeRow = centipede[i][y] / boxPixelsY;
			int centipedeCol = centipede[i][x] / boxPixelsX;

			if (bulletRow == centipedeRow && bulletCol == centipedeCol) {
				bool hitHead = isCentipedeHead(centipede, i);
				centipede[i][exists] = false;
				bullet[exists] = false;
				if (hitHead == true) {
					score += 20;
				}
				else {
					score += 10;
				}
				killSound.play();

				if (centipedeRow >= 0 && centipedeRow < gameRows && centipedeCol >= 0 && centipedeCol < gameColumns) {
					if (centipedeRow >= playerStartRow) {
						gameGrid[centipedeRow][centipedeCol] = poisonousMushroom;
					}
					else {
						gameGrid[centipedeRow][centipedeCol] = mushroomFullHealth;
					}
				}
				return;
			}
		}
	}
}

void checkPlayerCentipedeCollision(float player[], float centipede[][4], int& lives, bool& gameOver) {
	int playerRow = player[y] / boxPixelsY;
	int playerCol = player[x] / boxPixelsX;

	for (int i = 0; i < centipedeSegments; i++) {
		if (centipede[i][exists] == true) {
			int centipedeRow = centipede[i][y] / boxPixelsY;
			int centipedeCol = centipede[i][x] / boxPixelsX;

			if (playerRow == centipedeRow && playerCol == centipedeCol) {
				lives--;
				resetPlayer(player);
				setupCentipede(centipede);

				if (lives <= 0) {
					gameOver = true;
				}
				return;
			}
		}
	}
}

void checkPlayerMushroomCollision(float player[], float bullet[], float centipede[][4], int& lives, bool& gameOver) {
	int playerRow = player[y] / boxPixelsY;
	int playerCol = player[x] / boxPixelsX;

	if (playerRow >= 0 && playerRow < gameRows && playerCol >= 0 && playerCol < gameColumns) {
		if (gameGrid[playerRow][playerCol] == poisonousMushroom) {
			lives--;
			gameGrid[playerRow][playerCol] = mushroomFullHealth;
			resetPlayer(player);
			resetBullet(bullet, player);
			setupCentipede(centipede);

			if (lives <= 0) {
				gameOver = true;
			}
		}
	}
}

void drawPlayerLives(sf::RenderWindow& window, int lives, sf::Sprite& playerSprite) {
	playerSprite.setColor(sf::Color(255, 255, 255, 170));

	for (int i = 0; i < lives; i++) {
		setSpritePosition(playerSprite, i * boxPixelsX, resolutionY - boxPixelsY);
		window.draw(playerSprite);
	}

	playerSprite.setColor(sf::Color::White);
}

bool allCentipedeDead(float centipede[][4]) {
	for (int i = 0; i < centipedeSegments; i++) {
		if (centipede[i][exists] == true) {
			return false;
		}
	}

	return true;
}

bool isCentipedeHead(float centipede[][4], int segmentNumber) {
	if (centipede[segmentNumber][exists] == false) {
		return false;
	}

	if (segmentNumber == 0) {
		return true;
	}

	if (centipede[segmentNumber - 1][exists] == false) {
		return true;
	}

	return false;
}

void startNextRound(float centipede[][4], float bullet[], float player[], int& centipedeDelay) {
	setupMushrooms();
	setupCentipede(centipede);
	resetBullet(bullet, player);

	centipedeDelay -= 15;
	if (centipedeDelay < fastestCentipedeDelay) {
		centipedeDelay = fastestCentipedeDelay;
	}
}

void resetGame(float player[], float bullet[], float centipede[][4], int& score, int& lives, bool& gameOver, int& centipedeDelay) {
	score = 0;
	lives = totalLives;
	centipedeDelay = startingCentipedeDelay;
	gameOver = false;
	setupMushrooms();
	setupCentipede(centipede);
	resetPlayer(player);
	resetBullet(bullet, player);
}

void updateWindowTitle(sf::RenderWindow& window, int score, int lives, int centipedeDelay, bool gameOver) {
	if (gameOver == true) {
		window.setTitle("Centipede | Game Over | Score: " + to_string(score) + " | Press Esc");
	}
	else {
		window.setTitle("Centipede | Score: " + to_string(score) + " | Lives: " + to_string(lives) + " | Speed: " + to_string(startingCentipedeDelay - centipedeDelay + 15));
	}
}

bool loadGameFont(sf::Font& font) {
#if SFML_VERSION_MAJOR >= 3
	if (fileExists("Fonts/arial.ttf") == true && font.openFromFile("Fonts/arial.ttf") == true) {
		return true;
	}
	if (fileExists("/System/Library/Fonts/SFNS.ttf") == true && font.openFromFile("/System/Library/Fonts/SFNS.ttf") == true) {
		return true;
	}
	if (fileExists("/System/Library/Fonts/SFNSMono.ttf") == true && font.openFromFile("/System/Library/Fonts/SFNSMono.ttf") == true) {
		return true;
	}
	if (fileExists("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf") == true && font.openFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf") == true) {
		return true;
	}
#else
	if (fileExists("Fonts/arial.ttf") == true && font.loadFromFile("Fonts/arial.ttf") == true) {
		return true;
	}
	if (fileExists("/System/Library/Fonts/SFNS.ttf") == true && font.loadFromFile("/System/Library/Fonts/SFNS.ttf") == true) {
		return true;
	}
	if (fileExists("/System/Library/Fonts/SFNSMono.ttf") == true && font.loadFromFile("/System/Library/Fonts/SFNSMono.ttf") == true) {
		return true;
	}
	if (fileExists("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf") == true && font.loadFromFile("/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf") == true) {
		return true;
	}
#endif
	return false;
}

bool fileExists(string fileName) {
	ifstream file(fileName.c_str());

	if (file.is_open() == true) {
		file.close();
		return true;
	}

	return false;
}

void loadLeaderboard(string names[], int scores[]) {
	for (int i = 0; i < leaderboardSize; i++) {
		names[i] = "---";
		scores[i] = 0;
	}

	ifstream leaderboardFile("leaderboard.txt");

	if (leaderboardFile.is_open() == true) {
		for (int i = 0; i < leaderboardSize; i++) {
			if (leaderboardFile >> scores[i] >> names[i]) {
				if (scores[i] < 0) {
					scores[i] = 0;
				}
			}
		}
		leaderboardFile.close();
	}
}

void saveLeaderboard(string names[], int scores[]) {
	ofstream leaderboardFile("leaderboard.txt");

	if (leaderboardFile.is_open() == true) {
		for (int i = 0; i < leaderboardSize; i++) {
			leaderboardFile << scores[i] << " " << names[i] << endl;
		}
		leaderboardFile.close();
	}
}

void addScoreToLeaderboard(string playerName, int score, string names[], int scores[]) {
	if (playerName.length() == 0) {
		playerName = "Player";
	}

	for (int i = 0; i < leaderboardSize; i++) {
		if (score > scores[i]) {
			for (int j = leaderboardSize - 1; j > i; j--) {
				scores[j] = scores[j - 1];
				names[j] = names[j - 1];
			}

			scores[i] = score;
			names[i] = playerName;
			saveLeaderboard(names, scores);
			return;
		}
	}
}

void handleNameInput(string& playerName, unsigned int letter) {
	if (letter == 8) {
		if (playerName.length() > 0) {
			playerName.erase(playerName.length() - 1, 1);
		}
		return;
	}

	if (playerName.length() >= 12) {
		return;
	}

	if (letter >= 'a' && letter <= 'z') {
		playerName += char(letter);
	}
	else if (letter >= 'A' && letter <= 'Z') {
		playerName += char(letter);
	}
	else if (letter >= '0' && letter <= '9') {
		playerName += char(letter);
	}
	else if (letter == '_') {
		playerName += char(letter);
	}
}

void drawText(sf::RenderWindow& window, sf::Font& font, string message, float positionX, float positionY, int size, sf::Color color) {
#if SFML_VERSION_MAJOR >= 3
	sf::Text text(font, message, size);
#else
	sf::Text text;
	text.setFont(font);
	text.setString(message);
	text.setCharacterSize(size);
#endif
	text.setFillColor(color);
	setTextPosition(text, positionX, positionY);
	window.draw(text);
}

void drawMainMenu(sf::RenderWindow& window, sf::Font& font, int highScore, int selectedOption) {
	sf::Color selectedColor = sf::Color(255, 230, 120);
	sf::Color normalColor = sf::Color::White;

	drawText(window, font, "CENTIPEDE", 305, 170, 58, sf::Color(140, 255, 120));
	drawText(window, font, "High Score: " + to_string(highScore), 350, 270, 28, sf::Color(210, 210, 210));

	if (selectedOption == 0) {
		drawText(window, font, "> START", 375, 390, 38, selectedColor);
	}
	else {
		drawText(window, font, "  START", 375, 390, 38, normalColor);
	}

	if (selectedOption == 1) {
		drawText(window, font, "> LEADERBOARD", 300, 455, 38, selectedColor);
	}
	else {
		drawText(window, font, "  LEADERBOARD", 300, 455, 38, normalColor);
	}

	if (selectedOption == 2) {
		drawText(window, font, "> EXIT", 385, 520, 38, selectedColor);
	}
	else {
		drawText(window, font, "  EXIT", 385, 520, 38, normalColor);
	}

	drawText(window, font, "Use Up/Down And Enter", 325, 655, 24, sf::Color(190, 190, 190));
	drawText(window, font, "Pause During Game: P", 335, 695, 24, sf::Color(190, 190, 190));
}

void drawNameEntry(sf::RenderWindow& window, sf::Font& font, string playerName) {
	drawText(window, font, "ENTER NAME", 295, 240, 54, sf::Color(140, 255, 120));

	if (playerName.length() == 0) {
		drawText(window, font, "_", 455, 365, 42, sf::Color(255, 230, 120));
	}
	else {
		drawText(window, font, playerName + "_", 340, 365, 42, sf::Color(255, 230, 120));
	}

	drawText(window, font, "Letters, Numbers, Underscore", 285, 500, 26, sf::Color(210, 210, 210));
	drawText(window, font, "Enter To Start", 365, 550, 28, sf::Color::White);
	drawText(window, font, "Esc To Go Back", 380, 595, 24, sf::Color(190, 190, 190));
}

void drawLeaderboard(sf::RenderWindow& window, sf::Font& font, string names[], int scores[]) {
	drawText(window, font, "LEADERBOARD", 280, 135, 54, sf::Color(140, 255, 120));

	for (int i = 0; i < leaderboardSize; i++) {
		drawText(window, font, to_string(i + 1) + ".", 245, 260 + i * 60, 30, sf::Color(255, 230, 120));
		drawText(window, font, names[i], 315, 260 + i * 60, 30, sf::Color::White);
		drawText(window, font, to_string(scores[i]), 600, 260 + i * 60, 30, sf::Color(255, 230, 120));
	}

	drawText(window, font, "Press Enter Or M To Go Back", 285, 670, 26, sf::Color(210, 210, 210));
}

void drawPauseScreen(sf::RenderWindow& window, sf::Font& font) {
	sf::RectangleShape overlay;
	overlay.setSize(sf::Vector2f(resolutionX, resolutionY));
	overlay.setFillColor(sf::Color(0, 0, 0, 150));
	window.draw(overlay);

	drawText(window, font, "PAUSED", 370, 320, 56, sf::Color(255, 230, 120));
	drawText(window, font, "Press P To Resume", 340, 435, 30, sf::Color::White);
	drawText(window, font, "Press M For Main Menu", 315, 485, 28, sf::Color(210, 210, 210));
}

void drawGameOverScreen(sf::RenderWindow& window, sf::Font& font, int score, int highScore) {
	sf::RectangleShape overlay;
	overlay.setSize(sf::Vector2f(resolutionX, resolutionY));
	overlay.setFillColor(sf::Color(0, 0, 0, 175));
	window.draw(overlay);

	drawText(window, font, "GAME OVER", 300, 255, 58, sf::Color(255, 80, 80));
	drawText(window, font, "Score: " + to_string(score), 385, 370, 32, sf::Color::White);
	drawText(window, font, "High Score: " + to_string(highScore), 345, 420, 32, sf::Color(140, 255, 120));
	drawText(window, font, "Press R To Restart", 335, 525, 28, sf::Color(255, 230, 120));
	drawText(window, font, "Press M For Menu", 355, 570, 26, sf::Color(210, 210, 210));
}

void setSpritePosition(sf::Sprite& sprite, float positionX, float positionY) {
#if SFML_VERSION_MAJOR >= 3
	sprite.setPosition(sf::Vector2f(positionX, positionY));
#else
	sprite.setPosition(positionX, positionY);
#endif
}

void setTextPosition(sf::Text& text, float positionX, float positionY) {
#if SFML_VERSION_MAJOR >= 3
	text.setPosition(sf::Vector2f(positionX, positionY));
#else
	text.setPosition(positionX, positionY);
#endif
}

bool leftKeyPressed() {
#if SFML_VERSION_MAJOR >= 3
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A);
#else
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::A);
#endif
}

bool rightKeyPressed() {
#if SFML_VERSION_MAJOR >= 3
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D);
#else
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Right) || sf::Keyboard::isKeyPressed(sf::Keyboard::D);
#endif
}

bool upKeyPressed() {
#if SFML_VERSION_MAJOR >= 3
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W);
#else
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Up) || sf::Keyboard::isKeyPressed(sf::Keyboard::W);
#endif
}

bool downKeyPressed() {
#if SFML_VERSION_MAJOR >= 3
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S);
#else
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Down) || sf::Keyboard::isKeyPressed(sf::Keyboard::S);
#endif
}

bool fireKeyPressed() {
#if SFML_VERSION_MAJOR >= 3
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space);
#else
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Space);
#endif
}

bool enterKeyPressed() {
#if SFML_VERSION_MAJOR >= 3
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Enter);
#else
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Return);
#endif
}

bool restartKeyPressed() {
#if SFML_VERSION_MAJOR >= 3
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::R);
#else
	return sf::Keyboard::isKeyPressed(sf::Keyboard::R);
#endif
}

bool menuKeyPressed() {
#if SFML_VERSION_MAJOR >= 3
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::M);
#else
	return sf::Keyboard::isKeyPressed(sf::Keyboard::M);
#endif
}

bool pauseKeyPressed() {
#if SFML_VERSION_MAJOR >= 3
	return sf::Keyboard::isKeyPressed(sf::Keyboard::Key::P);
#else
	return sf::Keyboard::isKeyPressed(sf::Keyboard::P);
#endif
}
